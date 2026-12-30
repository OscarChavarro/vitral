#ifndef __JAVA_POSIX_BRACKET_ELEMENT__
#define __JAVA_POSIX_BRACKET_ELEMENT__

#include <cstddef>
#include <cstring>

namespace java {
namespace util {
namespace regex {

/**
An element of a bracket expression: a character, or a name between delimiters.
*/
class _PosixBracketElement final {
  public:
    enum class Type {
        Character,
        /// `[.x.]`
        CollatingSymbol,
        /// `[=x=]`
        EquivalenceClass,
        /// `[:x:]`
        CharacterClass
    };
    enum { MAXIMUM_LENGTH = 32 };

  private:
    Type type;
    int length;
    unsigned char name[MAXIMUM_LENGTH];

  public:
    _PosixBracketElement() : type(Type::Character), length(0) {}

    void
    clear(Type newType)
    {
        type = newType;
        length = 0;
    }

    /**
    @return false when the name is full
    */
    bool
    add(unsigned char character)
    {
        if ( length >= MAXIMUM_LENGTH ) {
            return false;
        }
        name[length++] = character;
        return true;
    }

    Type getType() const { return type; }
    int getLength() const { return length; }
    unsigned char getCharacter(int index) const { return name[index]; }

    /// BORROW: `textRef`: valid during the call; never deleted here.
    bool
    isNamed(const char *textRef) const
    {
        return std::strlen(textRef) == (std::size_t)length && std::memcmp(name, textRef, (std::size_t)length) == 0;
    }

    /**
    @return true for what can be a limit of a range
    */
    bool isRangeLimit() const { return type == Type::Character || type == Type::CollatingSymbol; }
};

}
}
}

#endif
