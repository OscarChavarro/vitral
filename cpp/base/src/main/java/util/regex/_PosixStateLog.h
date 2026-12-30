#ifndef __JAVA_POSIX_STATE_LOG__
#define __JAVA_POSIX_STATE_LOG__

#include "java/util/ArrayList.h"

namespace java {
namespace util {
namespace regex {

/**
The states where the automaton of an expression is at each position of a match:
one bit for each state. The bits are in blocks, so that a long match does not
need all its memory in one piece.
*/
class _PosixStateLog final {
  private:
    enum { BITS_PER_WORD = 8 * (int)sizeof(unsigned int), WORDS_PER_BLOCK = 4096 };

    int wordsPerPosition;
    int positionsPerBlock;
    /// OWN: deleted in `_PosixStateLog::~_PosixStateLog`.
    java::ArrayList<unsigned int *> blocks;

    /// BORROW (return): part of a block; valid while this log lives; never deleted by the caller.
    unsigned int *
    wordsOf(int position) const
    {
        return blocks.get(position / positionsPerBlock) +
            (long)(position % positionsPerBlock) * wordsPerPosition;
    }

  public:
    /**
    A log without any state.
    */
    _PosixStateLog(int numberOfStates, int numberOfPositions);
    ~_PosixStateLog();
    _PosixStateLog(const _PosixStateLog &) = delete;
    _PosixStateLog &operator=(const _PosixStateLog &) = delete;

    bool
    contains(int position, int state) const
    {
        return ((wordsOf(position)[state / BITS_PER_WORD] >> (state % BITS_PER_WORD)) & 1U) != 0;
    }

    /**
    @return true when it was not there
    */
    bool add(int position, int state);

    /**
    Takes out the states of a position.
    */
    void clear(int position);
};

}
}
}

#endif
