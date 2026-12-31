#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Character.h"

BOOLEAN
Character::isDigit(int value) {
    return value >= '0' && value <= '9';
}

BOOLEAN
Character::isSpace(int value) {
    return value == ' ' || value == '\t' || value == '\n' || value == '\f' || value == '\r';
}

BOOLEAN
Character::isLetter(int value) {
    return (value >= 'A' && value <= 'Z')
           || (value >= 'a' && value <= 'z')
           || value == 0xAA || value == 0xB5 || value == 0xBA
           || (value >= 0xC0 && value <= 0xFF && value != 0xD7 && value != 0xF7);
}

