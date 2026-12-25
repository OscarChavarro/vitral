#include <cstring>

#include "java/lang/Character.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTokenValidator.h"

bool
_MgfTokenValidator::isAsciiCode(int value) {
    return value >= 0 && value <= 127;
}

bool
_MgfTokenValidator::isAsciiGraph(int value) {
    return value >= 33 && value <= 126;
}

/**
Skip integer in string
*/
const char *
_MgfTokenValidator::skipInt(const char *textRef)
{
    int index = 0;
    while ( java::Character::isSpace(textRef[index]) ) {
        index++;
    }
    if ( textRef[index] == '-' || textRef[index] == '+' ) {
        index++;
    }
    if ( !java::Character::isDigit(textRef[index]) ) {
        return nullptr;
    }
    do {
        index++;
    } while (java::Character::isDigit(textRef[index]) );
    return &textRef[index];
}

/**
Skip double in string
*/
const char *
_MgfTokenValidator::skipFloat(const char *textRef)
{
    int startIndex = 0;
    while ( java::Character::isSpace(textRef[startIndex]) ) {
        startIndex++;
    }
    if ( textRef[startIndex] == '-' || textRef[startIndex] == '+' ) {
        startIndex++;
    }
    int currentIndex = startIndex;
    while ( java::Character::isDigit(textRef[currentIndex]) ) {
        currentIndex++;
    }
    if ( textRef[currentIndex] == '.' ) {
        currentIndex++;
        startIndex++;
        while ( java::Character::isDigit(textRef[currentIndex]) ) {
            currentIndex++;
        }
    }
    if ( currentIndex == startIndex ) {
        return nullptr;
    }
    if ( textRef[currentIndex] == 'e' || textRef[currentIndex] == 'E' ) {
        return skipInt(&textRef[currentIndex + 1]);
    }
    return &textRef[currentIndex];
}

/**
Check integer format
*/
bool
_MgfTokenValidator::isInt(const char *textRef)
{
    /// BORROW: result of `_MgfTokenValidator::skipInt`; valid in this function; never deleted here.
    const char *cpRef = skipInt(textRef);
    return cpRef != nullptr && *cpRef == '\0';
}

/**
Check integer format with delimiter set
*/
bool
_MgfTokenValidator::isIntDelimited(const char *textRef, const char *delimitersRef)
{
    /// BORROW: result of `_MgfTokenValidator::skipInt`; valid in this function; never deleted here.
    const char *cpRef = skipInt(textRef);
    return cpRef != nullptr && strchr(delimitersRef, *cpRef) != nullptr;
}

/**
Check double format
*/
bool
_MgfTokenValidator::isFloat(const char *textRef)
{
    /// BORROW: result of `_MgfTokenValidator::skipFloat`; valid in this function; never deleted
    /// here.
    const char *cpRef = skipFloat(textRef);
    return cpRef != nullptr && *cpRef == '\0';
}

/**
Check integer format with delimiter set
*/
bool
_MgfTokenValidator::isFloatDelimited(const char *textRef, const char *delimitersRef)
{
    /// BORROW: result of `_MgfTokenValidator::skipFloat`; valid in this function; never deleted
    /// here.
    const char *cpRef = skipFloat(textRef);
    return cpRef != nullptr && strchr(delimitersRef, *cpRef) != nullptr;
}

/**
Check for legal identifier name
*/
bool
_MgfTokenValidator::isName(const char *textRef)
{
    int index = 0;
    while ( textRef[index] == '_' ) {
        // skip leading underscores
        index++;
    }
    if ( !_MgfTokenValidator::isAsciiCode(textRef[index]) || !java::Character::isLetter(textRef[index]) ) {
        // start with a letter
        return false;
    }
    int tokenIndex = index + 1;
    while ( _MgfTokenValidator::isAsciiCode(textRef[tokenIndex]) && _MgfTokenValidator::isAsciiGraph(textRef[tokenIndex]) ) {
        // all visible characters
        tokenIndex++;
    }
    return textRef[tokenIndex] == '\0'; // ending in nul
}

bool
_MgfTokenValidator::isFloat(const java::String &text) {
    return isFloat(text.c_str());
}

bool
_MgfTokenValidator::isInt(const java::String &text) {
    return isInt(text.c_str());
}

bool
_MgfTokenValidator::isName(const java::String &text) {
    return isName(text.c_str());
}
