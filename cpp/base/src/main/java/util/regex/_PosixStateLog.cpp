#include "java/util/ArrayList.txx"
#include "java/util/regex/_PosixStateLog.h"

namespace java {
namespace util {
namespace regex {

_PosixStateLog::_PosixStateLog(int numberOfStates, int numberOfPositions) :
    wordsPerPosition((numberOfStates - 1) / BITS_PER_WORD + 1), positionsPerBlock(1), blocks()
{
    if ( wordsPerPosition < WORDS_PER_BLOCK ) {
        positionsPerBlock = WORDS_PER_BLOCK / wordsPerPosition;
    }
    int pending = numberOfPositions;
    while ( pending > 0 ) {
        const int positions = pending < positionsPerBlock ? pending : positionsPerBlock;
        const int size = positions * wordsPerPosition;
        /// OWN: passes to `blocks`.
        unsigned int *block = new unsigned int[size];
        for ( int i = 0; i < size; i++ ) {
            block[i] = 0;
        }
        blocks.add(block);
        pending -= positions;
    }
}

_PosixStateLog::~_PosixStateLog()
{
    for ( long i = 0; i < blocks.size(); i++ ) {
        delete[] blocks.get(i);
    }
}

bool
_PosixStateLog::add(int position, int state)
{
    unsigned int &word = wordsOf(position)[state / BITS_PER_WORD];
    const unsigned int bit = 1U << (state % BITS_PER_WORD);
    const bool isNew = (word & bit) == 0;
    word |= bit;
    return isNew;
}

void
_PosixStateLog::clear(int position)
{
    /// BORROW: part of a block; never deleted here.
    unsigned int *wordsRef = wordsOf(position);
    for ( int i = 0; i < wordsPerPosition; i++ ) {
        wordsRef[i] = 0;
    }
}

}
}
}
