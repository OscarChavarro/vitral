#include "java/util/regex/_PosixBracketParser.h"

namespace java {
namespace util {
namespace regex {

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
        return Token::End;
    }
    switch ( getCharacter(position) ) {
      case '[':
        if ( position + 1 < length ) {
            const unsigned char next = getCharacter(position + 1);
            if ( next == '.' || next == '=' || next == ':' ) {
                return Token::OpenSymbol;
            }
        }
        return Token::Character;
      case ']':
        return Token::Close;
      case '-':
        return Token::Range;
      default:
        return Token::Character;
    }
}

const char *
_PosixBracketParser::parse()
{
    const bool isComplement = position < length && getCharacter(position) == '^';
    if ( isComplement ) {
        position++;
    }
    /// BORROW: string constant; never deleted here.
    const char *problemRef = parseMembers();
    if ( problemRef == nullptr && isComplement ) {
        set.complement();
    }
    return problemRef;
}

const char *
_PosixBracketParser::parseMembers()
{
    Token token = peek();
    if ( token == Token::End ) {
        return WRONG_EXPRESSION;
    }
    if ( token == Token::Close ) {
        // The first one is a normal character
        token = Token::Character;
    }
    bool isFirst = true;
    while ( token != Token::Close ) {
        if ( token == Token::End ) {
            return UNMATCHED_BRACKET;
        }
        _PosixBracketElement start;
        /// BORROW: string constant; never deleted here.
        const char *problemRef = readElement(token, isFirst, start);
        if ( problemRef != nullptr ) {
            return problemRef;
        }
        isFirst = false;
        token = peek();
        if ( start.isRangeLimit() && token == Token::End ) {
            return UNMATCHED_BRACKET;
        }
        if ( !start.isRangeLimit() || token != Token::Range ) {
            problemRef = addElement(start);
        }
        else {
            position++;
            const Token next = peek();
            if ( next == Token::End ) {
                return UNMATCHED_BRACKET;
            }
            if ( next == Token::Close ) {
                // The last hyphen is a normal character
                position--;
                token = Token::Character;
                problemRef = addElement(start);
            }
            else {
                _PosixBracketElement end;
                problemRef = readElement(next, true, end);
                if ( problemRef == nullptr ) {
                    token = peek();
                    problemRef = addRange(start, end);
                }
            }
        }
        if ( problemRef != nullptr ) {
            return problemRef;
        }
    }
    position++;
    return nullptr;
}

const char *
_PosixBracketParser::readElement(Token token, bool acceptsHyphen, _PosixBracketElement &element)
{
    if ( token == Token::OpenSymbol ) {
        return readSymbol(element);
    }
    element.clear(_PosixBracketElement::Type::Character);
    element.add(getCharacter(position));
    position++;
    if ( token == Token::Range && !acceptsHyphen && peek() != Token::Close ) {
        return WRONG_RANGE;
    }
    return nullptr;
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
        element.clear(_PosixBracketElement::Type::CollatingSymbol);
    }
    else if ( delimiter == '=' ) {
        element.clear(_PosixBracketElement::Type::EquivalenceClass);
    }
    else {
        element.clear(_PosixBracketElement::Type::CharacterClass);
    }
    while ( position + 1 < length && element.getLength() < _PosixBracketElement::MAXIMUM_LENGTH ) {
        const unsigned char character = getCharacter(position);
        position++;
        if ( character == delimiter && getCharacter(position) == ']' ) {
            position++;
            return nullptr;
        }
        element.add(character);
    }
    return UNMATCHED_BRACKET;
}

const char *
_PosixBracketParser::addElement(const _PosixBracketElement &element)
{
    if ( element.getType() == _PosixBracketElement::Type::CharacterClass ) {
        return addCharacterClass(element);
    }
    if ( element.getLength() != 1 ) {
        return WRONG_COLLATION;
    }
    set.add(element.getCharacter(0));
    return nullptr;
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
    return nullptr;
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
    return nullptr;
}

}
}
}
