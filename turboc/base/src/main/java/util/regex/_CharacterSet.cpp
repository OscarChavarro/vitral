#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/regex/_CharacterSet.h"

_CharacterSet::_CharacterSet()
{
    memset(bits, 0, sizeof(bits));
}

void
_CharacterSet::add(unsigned char character)
{
    bits[character >> 3] = (unsigned char)(bits[character >> 3] | (1 << (character & 7)));
}

void
_CharacterSet::addAll(const _CharacterSet &other)
{
    for ( int i = 0; i < (int)sizeof(bits); i++ ) {
        bits[i] = (unsigned char)(bits[i] | other.bits[i]);
    }
}

void
_CharacterSet::addRange(unsigned char first, unsigned char last)
{
    for ( int character = first; character <= last; character++ ) {
        add((unsigned char)character);
    }
}

void
_CharacterSet::addWordCharacters()
{
    addRange('0', '9');
    addRange('A', 'Z');
    addRange('a', 'z');
    add('_');
}

void
_CharacterSet::addSpaces()
{
    add(' ');
    addRange('\t', '\r');
}

void
_CharacterSet::complement()
{
    for ( int i = 0; i < (int)sizeof(bits); i++ ) {
        bits[i] = (unsigned char)(bits[i] ^ 0xFF);
    }
}

BOOLEAN
_CharacterSet::equals(const _CharacterSet &other) const
{
    return memcmp(bits, other.bits, sizeof(bits)) == 0;
}

BOOLEAN
_CharacterSet::isWordCharacter(unsigned char character)
{
    return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
        (character >= '0' && character <= '9') || character == '_';
}
