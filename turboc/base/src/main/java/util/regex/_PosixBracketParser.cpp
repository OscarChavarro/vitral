#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/regex/_PosixBracketParser.h"

/// BORROW: string constant; never deleted.
static const char *const WRONG_EXPRESSION = "Invalid regular expression";
/// BORROW: string constant; never deleted.
static const char *const WRONG_COLLATION = "Invalid collation character";
/// BORROW: string constant; never deleted.
static const char *const WRONG_CLASS = "Invalid character class name";
/// BORROW: string constant; never deleted.
static const char *const UNMATCHED_BRACKET = "Unmatched [, [^, [:, [., or [=";
/// BORROW: string constant; never deleted.
static const char *const WRONG_RANGE = "Invalid range end";

_PosixBracketParser::_PosixBracketParser(const char *regexRef, int length, int position) :
    regexRef(regexRef), length(length), position(position), set()
{
}

_PosixBracketParser::Token
_PosixBracketParser::peek() const
{
    if ( position >= length ) {
        return End;
    }
    switch ( getCharacter(position) ) {
      case '[':
        if ( position + 1 < length ) {
            const unsigned char next = getCharacter(position + 1);
            if ( next == '.' || next == '=' || next == ':' ) {
                return OpenSymbol;
            }
        }
        return Character;
      case ']':
        return Close;
      case '-':
        return Range;
      default:
        return Character;
    }
}

const char *
_PosixBracketParser::parse()
{
    const BOOLEAN isComplement = position < length && getCharacter(position) == '^';
    if ( isComplement ) {
        position++;
    }
    /// BORROW: string constant; never deleted here.
    const char *problemRef = parseMembers();
    if ( problemRef == NULL && isComplement ) {
        set.complement();
    }
    return problemRef;
}

const char *
_PosixBracketParser::parseMembers()
{
    Token token = peek();
    if ( token == End ) {
        return WRONG_EXPRESSION;
    }
    if ( token == Close ) {
        // The first one is a normal character
        token = Character;
    }
    BOOLEAN isFirst = TRUE;
    while ( token != Close ) {
        if ( token == End ) {
            return UNMATCHED_BRACKET;
        }
        _PosixBracketElement start;
        /// BORROW: string constant; never deleted here.
        const char *problemRef = readElement(token, isFirst, start);
        if ( problemRef != NULL ) {
            return problemRef;
        }
        isFirst = FALSE;
        token = peek();
        if ( start.isRangeLimit() && token == End ) {
            return UNMATCHED_BRACKET;
        }
        if ( !start.isRangeLimit() || token != Range ) {
            problemRef = addElement(start);
        }
        else {
            position++;
            const Token next = peek();
            if ( next == End ) {
                return UNMATCHED_BRACKET;
            }
            if ( next == Close ) {
                // The last hyphen is a normal character
                position--;
                token = Character;
                problemRef = addElement(start);
            }
            else {
                _PosixBracketElement end;
                problemRef = readElement(next, TRUE, end);
                if ( problemRef == NULL ) {
                    token = peek();
                    problemRef = addRange(start, end);
                }
            }
        }
        if ( problemRef != NULL ) {
            return problemRef;
        }
    }
    position++;
    return NULL;
}

const char *
_PosixBracketParser::readElement(Token token, BOOLEAN acceptsHyphen, _PosixBracketElement &element)
{
    if ( token == OpenSymbol ) {
        return readSymbol(element);
    }
    element.clear(_PosixBracketElement::Character);
    element.add(getCharacter(position));
    position++;
    if ( token == Range && !acceptsHyphen && peek() != Close ) {
        return WRONG_RANGE;
    }
    return NULL;
}

/**
The name up to its delimiter and `]`.
*/
const char *
_PosixBracketParser::readSymbol(_PosixBracketElement &element)
{
    const unsigned char delimiter = getCharacter(position + 1);
    position += 2;
    if ( delimiter == '.' ) {
        element.clear(_PosixBracketElement::CollatingSymbol);
    }
    else if ( delimiter == '=' ) {
        element.clear(_PosixBracketElement::EquivalenceClass);
    }
    else {
        element.clear(_PosixBracketElement::CharacterClass);
    }
    while ( position + 1 < length && element.getLength() < _PosixBracketElement::MAXIMUM_LENGTH ) {
        const unsigned char character = getCharacter(position);
        position++;
        if ( character == delimiter && getCharacter(position) == ']' ) {
            position++;
            return NULL;
        }
        element.add(character);
    }
    return UNMATCHED_BRACKET;
}

const char *
_PosixBracketParser::addElement(const _PosixBracketElement &element)
{
    if ( element.getType() == _PosixBracketElement::CharacterClass ) {
        return addCharacterClass(element);
    }
    if ( element.getLength() != 1 ) {
        return WRONG_COLLATION;
    }
    set.add(element.getCharacter(0));
    return NULL;
}

const char *
_PosixBracketParser::addRange(const _PosixBracketElement &start, const _PosixBracketElement &end)
{
    // A class is an error before the ones of the names
    if ( !end.isRangeLimit() ) {
        return WRONG_RANGE;
    }
    if ( start.getLength() != 1 || end.getLength() != 1 ) {
        return WRONG_COLLATION;
    }
    if ( start.getCharacter(0) > end.getCharacter(0) ) {
        return WRONG_RANGE;
    }
    set.addRange(start.getCharacter(0), end.getCharacter(0));
    return NULL;
}

/**
The classes of the locale `C`.
*/
const char *
_PosixBracketParser::addCharacterClass(const _PosixBracketElement &element)
{
    if ( element.isNamed("alnum") ) {
        set.addRange('0', '9');
        set.addRange('A', 'Z');
        set.addRange('a', 'z');
    }
    else if ( element.isNamed("alpha") ) {
        set.addRange('A', 'Z');
        set.addRange('a', 'z');
    }
    else if ( element.isNamed("blank") ) {
        set.add(' ');
        set.add('\t');
    }
    else if ( element.isNamed("cntrl") ) {
        set.addRange(0, 0x1F);
        set.add(0x7F);
    }
    else if ( element.isNamed("digit") ) {
        set.addRange('0', '9');
    }
    else if ( element.isNamed("graph") ) {
        set.addRange('!', '~');
    }
    else if ( element.isNamed("lower") ) {
        set.addRange('a', 'z');
    }
    else if ( element.isNamed("print") ) {
        set.addRange(' ', '~');
    }
    else if ( element.isNamed("punct") ) {
        set.addRange('!', '/');
        set.addRange(':', '@');
        set.addRange('[', '`');
        set.addRange('{', '~');
    }
    else if ( element.isNamed("space") ) {
        set.addSpaces();
    }
    else if ( element.isNamed("upper") ) {
        set.addRange('A', 'Z');
    }
    else if ( element.isNamed("xdigit") ) {
        set.addRange('0', '9');
        set.addRange('A', 'F');
        set.addRange('a', 'f');
    }
    else {
        return WRONG_CLASS;
    }
    return NULL;
}
