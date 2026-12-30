#ifndef __JAVA_CHARACTER_SET__
#define __JAVA_CHARACTER_SET__

#include "vsdk/toolkit/common/VSDK.h"

/**
A set of characters, one bit for each one.
*/
class _CharacterSet {
  private:
    unsigned char bits[32];

  public:
    /// Without characters
    _CharacterSet();

    void add(unsigned char character);
    void addAll(const _CharacterSet &other);
    void addRange(unsigned char first, unsigned char last);

    /**
    Adds the characters of the words for `\\w`.
    */
    void addWordCharacters();

    /**
    Adds the characters of `[:space:]`.
    */
    void addSpaces();

    /**
    Changes it into the set of the characters that it does not have.
    */
    void complement();
    BOOLEAN contains(unsigned char character) const { return ((bits[character >> 3] >> (character & 7)) & 1) != 0; }
    BOOLEAN equals(const _CharacterSet &other) const;

    /**
    @return true for the characters of the words for `\\b`, `\\<` and `\\w`
    */
    static BOOLEAN isWordCharacter(unsigned char character);
};

/** Equality of two values (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const _CharacterSet &a, const _CharacterSet &b)
{
    return a.equals(b);
}

#endif
