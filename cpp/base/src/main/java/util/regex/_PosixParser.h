#ifndef __JAVA_POSIX_PARSER__
#define __JAVA_POSIX_PARSER__

#include "java/util/ArrayList.h"
#include "java/util/regex/_Anchor.h"
#include "java/util/regex/_CharacterSet.h"
#include "java/util/regex/_PosixParserLevel.h"
#include "java/util/regex/_PosixToken.h"
#include "java/util/regex/_PosixTree.h"

namespace java {
namespace util {
namespace regex {

/**
Reads a POSIX extended regular expression (internal to `_PosixExpression`), with
the syntax that the C library of GNU gives to `REG_EXTENDED`: also `\\w`, `\\s`,
`\\b`, `\\<`, `\\>` and the back references. The problems are its messages.

The groups that are open are in a list, so the depth of an expression does not
take room of the stack of the program.
*/
class _PosixParser final {
  private:
    /// BORROW: characters of the caller of the constructor; they outlive this parser; never
    /// deleted here.
    const char *regexRef;
    int length;
    int position;
    _PosixToken token;
    _PosixTree tree;
    java::ArrayList<_PosixParserLevel> levels;
    /// The groups from 1 to 9 that were closed, one bit for each one
    int completedGroups;
    /// BORROW: string constant, or null without a problem; never deleted here.
    const char *problemRef;

    void fetchToken();
    _PosixParserLevel &currentLevel() { return levels.get(levels.size() - 1); }

    /**
    True at the end of an alternative. Out of the groups, `)` is a normal
    character.
    */
    bool isAtEnd() const;
    int concatenate(int left, int right);
    void addPiece(int piece);
    void closeAlternative();
    void openGroup();
    void closeGroup();
    void parsePiece();
    void parseCharacter(const _CharacterSet &set);
    void parseBracket();
    void parseAnchor(_Anchor anchor);
    void parseEither(_Anchor first, _Anchor second);

    /**
    The repetitions after a piece, whose last token is the current one.
    */
    void parseRepetitions(int piece);

    /**
    `{n}`, `{n,}`, `{,m}` or `{n,m}`: its two numbers.
    @param maximum receives -1 when there is not one
    */
    void parseInterval(long &minimum, long &maximum);

    /**
    @return the number up to a comma or the end of the interval, or -1 without
    digits
    */
    long fetchNumber();

    /**
    @param maximum -1 when there is not one
    @return the node of the repetitions, `_PosixNode::NONE` for `e{0}`
    */
    int repeat(int element, long minimum, long maximum);
    int duplicate(int node);

  public:
    /**
    @param length number of characters of the expression
    */
    /// BORROW: `regexRef`: it must outlive this parser; never deleted here.
    _PosixParser(const char *regexRef, int length);

    /**
    @return the message of the problem, or null when the expression is right
    */
    /// BORROW (return): string constant; never deleted by the caller.
    const char *parse();
    _PosixTree &getTree() { return tree; }
};

}
}
}

#endif
