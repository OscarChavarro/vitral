#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/regex/_PosixBracketParser.h"
#include "java/util/regex/_PosixParser.h"

/// BORROW: string constant; never deleted.
static const char *const TRAILING_BACKSLASH = "Trailing backslash";
/// BORROW: string constant; never deleted.
static const char *const WRONG_REFERENCE = "Invalid back reference";
/// BORROW: string constant; never deleted.
static const char *const UNMATCHED_PARENTHESIS = "Unmatched ( or \\(";
/// BORROW: string constant; never deleted.
static const char *const UNMATCHED_BRACE = "Unmatched \\{";
/// BORROW: string constant; never deleted.
static const char *const WRONG_INTERVAL = "Invalid content of \\{\\}";
/// BORROW: string constant; never deleted.
static const char *const TOO_MUCH_MEMORY = "Memory exhausted";
/// BORROW: string constant; never deleted.
static const char *const WRONG_REPETITION = "Invalid preceding regular expression";
/// BORROW: string constant; never deleted.
static const char *const TOO_BIG = "Regular expression too big";

/// The largest number of an interval
static const long MAXIMUM_REPETITIONS = 0x7FFF;
static const int MAXIMUM_DEPTH = 1000;
static const int MAXIMUM_REFERENCE = 9;

_PosixParser::_PosixParser(const char *regexRef, int length) :
    regexRef(regexRef), length(length), position(0), token(), tree(), levels(), completedGroups(0),
    problemRef(NULL)
{
}

const char *
_PosixParser::parse()
{
    fetchToken();
    levels.add(_PosixParserLevel(0, 0));
    while ( problemRef == NULL ) {
        if ( !isAtEnd() ) {
            if ( token.getType() == _PosixToken::OpenGroup ) {
                openGroup();
            }
            else {
                parsePiece();
            }
            if ( problemRef == NULL && tree.hasTooManyNodes() ) {
                problemRef = TOO_MUCH_MEMORY;
            }
            continue;
        }
        closeAlternative();
        if ( token.getType() == _PosixToken::Alternative ) {
            fetchToken();
            // An alternative does not see the groups of the other ones
            _PosixParserLevel &level = currentLevel();
            level.startAlternative(completedGroups);
            completedGroups = level.getGroupsBefore();
        }
        else if ( levels.size() == 1 ) {
            const int end = tree.add(_PosixNodeType::End, 0, _PosixNode::NONE, _PosixNode::NONE);
            tree.setRoot(concatenate(currentLevel().getAlternatives(), end));
            break;
        }
        else if ( token.getType() == _PosixToken::CloseGroup ) {
            closeGroup();
        }
        else {
            problemRef = UNMATCHED_PARENTHESIS;
        }
    }
    return problemRef;
}

void
_PosixParser::fetchToken()
{
    if ( position >= length ) {
        token = _PosixToken(_PosixToken::End);
        return;
    }
    const unsigned char character = (unsigned char)regexRef[position++];
    if ( character != '\\' ) {
        token = _PosixToken::of(character);
    }
    else if ( position < length ) {
        token = _PosixToken::ofEscaped((unsigned char)regexRef[position++]);
    }
    else {
        token = _PosixToken(_PosixToken::Backslash);
    }
}

BOOLEAN
_PosixParser::isAtEnd() const
{
    return token.getType() == _PosixToken::Alternative || token.getType() == _PosixToken::End ||
        (token.getType() == _PosixToken::CloseGroup && levels.size() > 1);
}

int
_PosixParser::concatenate(int left, int right)
{
    if ( left == _PosixNode::NONE ) {
        return right;
    }
    if ( right == _PosixNode::NONE ) {
        return left;
    }
    return tree.add(_PosixNodeType::Concatenation, 0, left, right);
}

void
_PosixParser::addPiece(int piece)
{
    currentLevel().setBranch(concatenate(currentLevel().getBranch(), piece));
}

void
_PosixParser::closeAlternative()
{
    _PosixParserLevel &level = currentLevel();
    if ( level.isInFirstAlternative() ) {
        level.setAlternatives(level.getBranch());
    }
    else {
        level.setAlternatives(
            tree.add(_PosixNodeType::Alternative, 0, level.getAlternatives(), level.getBranch()));
    }
    completedGroups |= level.getGroupsOfAlternatives();
}

void
_PosixParser::openGroup()
{
    const int group = tree.addGroup();
    fetchToken();
    if ( token.getType() != _PosixToken::CloseGroup && levels.size() > MAXIMUM_DEPTH ) {
        problemRef = TOO_MUCH_MEMORY;
        return;
    }
    levels.add(_PosixParserLevel(group, completedGroups));
}

void
_PosixParser::closeGroup()
{
    const _PosixParserLevel level = levels.removeAt(levels.size() - 1);
    if ( level.getGroup() <= MAXIMUM_REFERENCE ) {
        completedGroups |= 1 << level.getGroup();
    }
    parseRepetitions(
        tree.add(_PosixNodeType::Group, level.getGroup(), level.getAlternatives(), _PosixNode::NONE));
}

/**
A character, a set or an anchor, with its repetitions.
*/
void
_PosixParser::parsePiece()
{
    _CharacterSet set;
    switch ( token.getType() ) {
      case _PosixToken::Character:
        set.add((unsigned char)token.getValue());
        parseCharacter(set);
        break;
      case _PosixToken::CloseGroup:
        set.add(')');
        parseCharacter(set);
        break;
      case _PosixToken::CloseInterval:
        set.add('}');
        parseCharacter(set);
        break;
      case _PosixToken::Word:
      case _PosixToken::NotWord:
        set.addWordCharacters();
        if ( token.getType() == _PosixToken::NotWord ) {
            set.complement();
        }
        parseCharacter(set);
        break;
      case _PosixToken::Space:
      case _PosixToken::NotSpace:
        set.addSpaces();
        if ( token.getType() == _PosixToken::NotSpace ) {
            set.complement();
        }
        parseCharacter(set);
        break;
      case _PosixToken::Period:
        set.complement();
        parseCharacter(set);
        break;
      case _PosixToken::OpenBracket:
        parseBracket();
        break;
      case _PosixToken::BackReference:
        if ( ((completedGroups >> token.getValue()) & 1) == 0 ) {
            problemRef = WRONG_REFERENCE;
            break;
        }
        tree.setBackReferences(TRUE);
        parseRepetitions(
            tree.add(_PosixNodeType::BackReference, token.getValue(), _PosixNode::NONE, _PosixNode::NONE));
        break;
      case _PosixToken::Anchor:
        parseAnchor((_Anchor::Value)token.getValue());
        break;
      case _PosixToken::WordBorder:
        parseEither(_Anchor::WordFirst, _Anchor::WordLast);
        break;
      case _PosixToken::NotWordBorder:
        parseEither(_Anchor::InsideWord, _Anchor::InsideNotWord);
        break;
      case _PosixToken::Backslash:
        problemRef = TRAILING_BACKSLASH;
        break;
      default:
        problemRef = WRONG_REPETITION;
        break;
    }
}

void
_PosixParser::parseCharacter(const _CharacterSet &set)
{
    parseRepetitions(tree.addCharacter(set));
}

void
_PosixParser::parseBracket()
{
    _PosixBracketParser parser(regexRef, length, position);
    problemRef = parser.parse();
    if ( problemRef == NULL ) {
        position = parser.getPosition();
        parseCharacter(parser.getSet());
    }
}

/**
An anchor can not have repetitions.
*/
void
_PosixParser::parseAnchor(_Anchor::Value anchor)
{
    const int piece = tree.add(_PosixNodeType::Anchor, (int)anchor, _PosixNode::NONE, _PosixNode::NONE);
    fetchToken();
    addPiece(piece);
}

void
_PosixParser::parseEither(_Anchor::Value first, _Anchor::Value second)
{
    const int left = tree.add(_PosixNodeType::Anchor, (int)first, _PosixNode::NONE, _PosixNode::NONE);
    const int right = tree.add(_PosixNodeType::Anchor, (int)second, _PosixNode::NONE, _PosixNode::NONE);
    fetchToken();
    addPiece(tree.add(_PosixNodeType::Alternative, 0, left, right));
}

void
_PosixParser::parseRepetitions(int piece)
{
    fetchToken();
    while ( TRUE ) {
        long minimum = 0;
        long maximum = -1;
        if ( token.getType() == _PosixToken::Plus ) {
            minimum = 1;
        }
        else if ( token.getType() == _PosixToken::Question ) {
            maximum = 1;
        }
        else if ( token.getType() == _PosixToken::OpenInterval ) {
            parseInterval(minimum, maximum);
        }
        else if ( token.getType() != _PosixToken::Asterisk ) {
            addPiece(piece);
            return;
        }
        if ( problemRef != NULL ) {
            return;
        }
        fetchToken();
        if ( piece != _PosixNode::NONE ) {
            piece = repeat(piece, minimum, maximum);
            if ( problemRef != NULL ) {
                return;
            }
        }
    }
}

void
_PosixParser::parseInterval(long &minimum, long &maximum)
{
    minimum = fetchNumber();
    if ( problemRef != NULL ) {
        return;
    }
    if ( minimum < 0 ) {
        if ( !token.isCharacter(',') ) {
            problemRef = WRONG_INTERVAL;
            return;
        }
        minimum = 0;
    }
    if ( token.getType() == _PosixToken::CloseInterval ) {
        maximum = minimum;
    }
    else {
        maximum = fetchNumber();
        if ( problemRef != NULL ) {
            return;
        }
    }
    if ( token.getType() != _PosixToken::CloseInterval || (maximum >= 0 && minimum > maximum) ) {
        problemRef = WRONG_INTERVAL;
    }
    else if ( minimum > MAXIMUM_REPETITIONS || maximum > MAXIMUM_REPETITIONS ) {
        problemRef = TOO_BIG;
    }
}

long
_PosixParser::fetchNumber()
{
    long number = -1;
    BOOLEAN isWrong = FALSE;
    while ( TRUE ) {
        fetchToken();
        if ( token.getType() == _PosixToken::End ) {
            problemRef = UNMATCHED_BRACE;
            return number;
        }
        if ( token.getType() == _PosixToken::CloseInterval || token.isCharacter(',') ) {
            break;
        }
        if ( token.getType() == _PosixToken::Character && token.getValue() >= '0' &&
             token.getValue() <= '9' ) {
            number = (number < 0 ? 0 : number) * 10 + (token.getValue() - '0');
            if ( number > MAXIMUM_REPETITIONS ) {
                number = MAXIMUM_REPETITIONS + 1;
            }
        }
        else {
            isWrong = TRUE;
        }
    }
    if ( isWrong ) {
        problemRef = WRONG_INTERVAL;
    }
    return number;
}

int
_PosixParser::duplicate(int node)
{
    const int copy = tree.duplicate(node);
    if ( copy == _PosixNode::NONE ) {
        problemRef = TOO_MUCH_MEMORY;
    }
    return copy;
}

/**
`e{n,m}` is `e...e(e(e...)?)?`, and `e{n,}` is `e...ee*`.
*/
int
_PosixParser::repeat(int element, long minimum, long maximum)
{
    if ( maximum == 0 ) {
        return _PosixNode::NONE;
    }
    int before = _PosixNode::NONE;
    long i;
    if ( minimum > 0 ) {
        before = element;
        for ( i = 1; i < minimum; i++ ) {
            element = duplicate(element);
            if ( problemRef != NULL ) {
                return _PosixNode::NONE;
            }
            before = tree.add(_PosixNodeType::Concatenation, 0, before, element);
        }
        if ( maximum == minimum ) {
            return before;
        }
        element = duplicate(element);
        if ( problemRef != NULL ) {
            return _PosixNode::NONE;
        }
    }
    tree.markOptional(element);
    if ( maximum < 0 ) {
        return concatenate(before, tree.add(_PosixNodeType::Asterisk, 0, element, _PosixNode::NONE));
    }
    int rest = tree.add(_PosixNodeType::Alternative, 0, element, _PosixNode::NONE);
    for ( i = minimum + 1; i < maximum; i++ ) {
        element = duplicate(element);
        if ( problemRef != NULL ) {
            return _PosixNode::NONE;
        }
        rest = tree.add(_PosixNodeType::Concatenation, 0, rest, element);
        rest = tree.add(_PosixNodeType::Alternative, 0, rest, _PosixNode::NONE);
    }
    return concatenate(before, rest);
}
