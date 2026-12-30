#ifndef __JAVA_POSIX_BRACKET_ELEMENT__
#define __JAVA_POSIX_BRACKET_ELEMENT__

#include <stddef.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"

/**
An element of a bracket expression: a character, or a name between delimiters.
*/
class _PosixBracketElement {
  public:
    enum Type {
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
    _PosixBracketElement() : type(Character), length(0) {}

    void
    clear(Type newType)
    {
        type = newType;
        length = 0;
    }

    /**
    @return false when the name is full
    */
    BOOLEAN
    add(unsigned char character)
    {
        if ( length >= MAXIMUM_LENGTH ) {
            return FALSE;
        }
        name[length++] = character;
        return TRUE;
    }

    Type getType() const { return type; }
    int getLength() const { return length; }
    unsigned char getCharacter(int index) const { return name[index]; }

    /// BORROW: `textRef`: valid during the call; never deleted here.
    BOOLEAN
    isNamed(const char *textRef) const
    {
        return strlen(textRef) == (size_t)length && memcmp(name, textRef, (size_t)length) == 0;
    }

    /**
    @return true for what can be a limit of a range
    */
    BOOLEAN isRangeLimit() const { return type == Character || type == CollatingSymbol; }
};

#endif
