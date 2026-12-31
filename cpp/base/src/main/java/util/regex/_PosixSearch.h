#ifndef __JAVA_POSIX_SEARCH__
#define __JAVA_POSIX_SEARCH__

#include "java/util/ArrayList.h"
#include "java/util/regex/_Anchor.h"
#include "java/util/regex/_PosixExpression.h"
#include "java/util/regex/_PosixPath.h"
#include "java/util/regex/_PosixStateLog.h"

namespace java {
namespace util {
namespace regex {

/**
The search of a `_PosixExpression` in a text (internal to it). It has the lists
that the search uses, so an expression does not change and several threads can
use it.
*/
class _PosixSearch final {
  private:
    /// BORROW: expression of the caller of the constructor; it outlives this search; never
    /// deleted here.
    const _PosixExpression *expressionRef;
    /// BORROW: characters of the caller of the constructor; they outlive this search; never
    /// deleted here.
    const char *textRef;
    int length;
    int searchStart;
    /// The states of the current position and of the next one that are not
    /// visited yet
    java::ArrayList<int> pending[2];
    /// For each state, the last step of the search that visited it
    java::ArrayList<unsigned long> visits;
    unsigned long step;

    unsigned char getCharacter(int position) const { return (unsigned char)textRef[position]; }
    bool isWordAt(int position) const;
    bool satisfies(_Anchor anchor, int position) const;

    /**
    @return true if the automaton goes on from a state without taking characters
    */
    bool canLeave(const _PosixState &state, int position) const;

    /**
    Advances all the states of the automaton together, up to `limit`.
    @return the end of the longest match from `begin`, or -1 without a match
    */
    /// BORROW: `logRef`: receives the states of each position, from `begin`; it can be null; valid
    /// during the call; never deleted here.
    int findEnd(int begin, int limit, _PosixStateLog *logRef);

    /**
    The groups of the match from `begin` to `end`.
    */
    void findGroups(int begin, int end, java::ArrayList<_PosixMatch> &places);

    /**
    Leaves in the log only the states in a path to the end of the match.
    */
    void keepUsefulStates(int begin, int end, _PosixStateLog &log);

    /**
    The path, from its end, from a state to one that takes a character or is the
    end. It is for the empty repetitions of several alternatives, where the
    preferred states go round for ever.
    @param position the one of the log
    */
    void findExit(int from, int position, const _PosixStateLog &log, java::ArrayList<int> &exit) const;

    /**
    @return true if a path can come to a state with the position and the groups
    that another one had there, when the paths of the states before it are
    different
    */
    bool canPathsMeet(int index) const;

    /**
    The end and the groups of the longest match from `begin`: the first path to
    that end, of all of them.
    @return -1 without a match
    */
    int tryPaths(int begin, java::ArrayList<_PosixMatch> &places) const;

    /**
    Takes from the text what a state asks for.
    @return false when the text does not have it
    */
    bool advance(const _PosixState &state, _PosixPath &path) const;

  public:
    /**
    @param from the first place where a match can start; the anchors see the
    characters before it
    */
    /// BORROW: `expressionRef`, `textRef`: they must outlive this search; never deleted here.
    _PosixSearch(const _PosixExpression *expressionRef, const char *textRef, int length, int from);

    /**
    Looks for the first match.
    @param groups receives the whole match and the groups; it does not change
    without a match
    */
    bool find(java::ArrayList<_PosixMatch> &groups);
};

}
}
}

#endif
