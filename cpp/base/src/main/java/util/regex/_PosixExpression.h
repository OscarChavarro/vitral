#ifndef __JAVA_POSIX_EXPRESSION__
#define __JAVA_POSIX_EXPRESSION__

#include "java/util/ArrayList.h"
#include "java/util/regex/_CharacterSet.h"
#include "java/util/regex/_PosixMatch.h"
#include "java/util/regex/_PosixState.h"
#include "java/util/regex/_PosixTree.h"

namespace java {
namespace util {
namespace regex {

/**
A compiled POSIX extended regular expression, with the syntax, the messages and
the matches of `regcomp` and `regexec` of the C library of GNU in the locale
`C`, where a character is a byte.

The expression is an automaton. A match is the leftmost one, and the longest one
of these: all the states of the automaton advance together over the text. Then,
the places of the groups are the ones of the preferred path to that end, as
this library chooses it: the first alternative, and one more repetition before
none. That library does not end with some empty repetitions, as the ones of
`(a*()|b*)+`; here they do. Only an expression with back references tries the
paths one by one (see `_PosixSearch`).
*/
class _PosixExpression final {
  private:
    java::ArrayList<_PosixState> states;
    java::ArrayList<_CharacterSet> sets;
    int start;
    int numberOfGroups;
    bool backReferences;
    bool emptyMatches;
    /// The characters where a match can start, when it can not be empty
    _CharacterSet firstCharacters;
    /// The states that go to each one, one list after the other
    java::ArrayList<int> sources;
    /// The index in `sources` of the first one of each state, and the size
    java::ArrayList<int> firstSources;

    void makeStates(const _PosixTree &tree);
    void findSources();
    void findFirstCharacters();

  public:
    _PosixExpression();

    /**
    @param length number of characters of the expression
    @return the message of the problem, as `regerror` gives it, or null when the
    expression is right
    */
    /// BORROW: `regexRef`: valid during the call; never deleted here.
    /// BORROW (return): string constant; never deleted by the caller.
    const char *compile(const char *regexRef, int length);

    /**
    @return the groups that the expression has, without the whole match
    */
    int getNumberOfGroups() const { return numberOfGroups; }

    /**
    Looks for the first match.
    @param length number of characters of the text
    @param from the first place where a match can start; the anchors see the
    characters before it
    @param groups receives the whole match and the groups; it does not change
    without a match
    */
    /// BORROW: `textRef`: valid during the call; never deleted here.
    bool execute(const char *textRef, int length, int from, java::ArrayList<_PosixMatch> &groups) const;

    // The automaton, for `_PosixSearch`
    int getNumberOfStates() const { return (int)states.size(); }
    const _PosixState &getState(int index) const { return states.get(index); }
    int getStart() const { return start; }
    bool hasBackReferences() const { return backReferences; }

    /**
    @param state one of a character
    */
    bool
    accepts(const _PosixState &state, unsigned char character) const
    {
        return sets.get(state.getValue()).contains(character);
    }

    /**
    @return true if a match can take no characters
    */
    bool canBeEmpty() const { return emptyMatches; }

    /**
    @return false when no match starts with the character, if it can not be empty
    */
    bool canStartWith(unsigned char character) const { return firstCharacters.contains(character); }

    /**
    @return the number of states that go to one of them
    */
    int
    getNumberOfSources(int state) const
    {
        return firstSources.get((long)state + 1) - firstSources.get(state);
    }
    int getSource(int state, int index) const { return sources.get((long)firstSources.get(state) + index); }
};

}
}
}

#endif
