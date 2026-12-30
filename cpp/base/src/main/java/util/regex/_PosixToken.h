#ifndef __JAVA_POSIX_TOKEN__
#define __JAVA_POSIX_TOKEN__

namespace java {
namespace util {
namespace regex {

/**
A piece of an expression, out of the brackets.
*/
class _PosixToken final {
  public:
    enum class Type {
        Character,
        /// `\\w`
        Word,
        /// `\\W`
        NotWord,
        /// `\\s`
        Space,
        /// `\\S`
        NotSpace,
        Anchor,
        /// `\\b`
        WordBorder,
        /// `\\B`
        NotWordBorder,
        BackReference,
        Period,
        Alternative,
        Asterisk,
        Plus,
        Question,
        OpenInterval,
        CloseInterval,
        OpenGroup,
        CloseGroup,
        OpenBracket,
        /// A backslash at the end
        Backslash,
        End
    };

  private:
    Type type;
    int value;

  public:
    _PosixToken() : type(Type::End), value(0) {}
    explicit _PosixToken(Type type, int value = 0) : type(type), value(value) {}

    Type getType() const { return type; }

    /**
    @return the character of a `Character`, the `_Anchor` of an `Anchor`, or the
    number of the group of a `BackReference`
    */
    int getValue() const { return value; }
    bool isCharacter(char character) const { return type == Type::Character && value == (unsigned char)character; }

    /**
    @param character one that is not after a backslash
    */
    static _PosixToken of(unsigned char character);

    /**
    @param character the one after a backslash
    */
    static _PosixToken ofEscaped(unsigned char character);
};

}
}
}

#endif
