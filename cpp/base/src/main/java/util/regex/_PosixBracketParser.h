#ifndef __JAVA_POSIX_BRACKET_PARSER__
#define __JAVA_POSIX_BRACKET_PARSER__

#include "java/util/regex/_CharacterSet.h"
#include "java/util/regex/_PosixBracketElement.h"

namespace java {
namespace util {
namespace regex {

/**
Reads a bracket expression of a POSIX regular expression (internal to
`_PosixParser`). The problems are the messages of `regerror`, or null without
one.
*/
class _PosixBracketParser final {
  private:
    /// A piece of a bracket expression
    enum class Token {
        Character,
        /// `[.`, `[=` or `[:`
        OpenSymbol,
        Range,
        Close,
        End
    };

    /// BORROW: characters of the caller of the constructor; they outlive this parser; never
    /// deleted here.
    const char *regexRef;
    int length;
    int position;
    _CharacterSet set;

    unsigned char getCharacter(int index) const { return (unsigned char)regexRef[index]; }

    /**
    @return the next piece; it is not taken
    */
    Token peek() const;

    /**
    Takes an element, whose first piece is `token`.
    @param acceptsHyphen false to accept a hyphen only at the end
    */
    /// BORROW (return): string constant; never deleted by the caller.
    const char *readElement(Token token, bool acceptsHyphen, _PosixBracketElement &element);

    /// BORROW (return): string constant; never deleted by the caller.
    const char *readSymbol(_PosixBracketElement &element);

    /// BORROW (return): string constant; never deleted by the caller.
    const char *addElement(const _PosixBracketElement &element);

    /// BORROW (return): string constant; never deleted by the caller.
    const char *addRange(const _PosixBracketElement &start, const _PosixBracketElement &end);

    /// BORROW (return): string constant; never deleted by the caller.
    const char *addCharacterClass(const _PosixBracketElement &element);

    /// BORROW (return): string constant; never deleted by the caller.
    const char *parseMembers();

  public:
    /**
    @param length number of characters of the regular expression
    @param position place after the bracket that opens the bracket expression
    */
    /// BORROW: `regexRef`: it must outlive this parser; never deleted here.
    _PosixBracketParser(const char *regexRef, int length, int position);

    /**
    Takes the bracket expression, with its end.
    @return the problem
    */
    /// BORROW (return): string constant; never deleted by the caller.
    const char *parse();

    /**
    @return the place after the last character that was taken
    */
    int getPosition() const { return position; }
    const _CharacterSet &getSet() const { return set; }
};

}
}
}

#endif
