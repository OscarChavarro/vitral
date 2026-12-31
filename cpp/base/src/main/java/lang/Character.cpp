#include "java/lang/Character.h"
#include "java/lang/_CharacterData.h"
namespace java {

bool
Character::isDigit(int value) {
    if ( value < 128 ) {
        return value >= '0' && value <= '9';
    }
    return _CharacterData::isDigit(value);
}

bool
Character::isSpace(int value) {
    return value == ' ' || value == '\t' || value == '\n' || value == '\f' || value == '\r';
}

bool
Character::isLetter(int value) {
    if ( value < 128 ) {
        return (value >= 'A' && value <= 'Z')
               || (value >= 'a' && value <= 'z');
    }
    return _CharacterData::isLetter(value);
}

}
