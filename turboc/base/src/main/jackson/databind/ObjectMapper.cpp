#include <stdlib.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/StringBuilder.h"
#include "jackson/databind/ObjectMapper.h"

/**
Recursive descent reader of a JSON value (RFC 8259).

It does not throw (Turbo C++ 3.0 has no exceptions): its first problem is
kept, and the rest of the text is skipped, so that every loop ends and the
value read is discarded.

turboc port note: the members are defined out of the class body, as Turbo
C++ 3.0 copies the JsonNode returned by an inline member bitwise, without
its copy constructor; and the nodes are returned through named locals, as
it loses or destroys twice the returned temporaries. The positions are
long, as a 16 bit int overflows past 32767 characters (english.json is
longer).
*/
class JsonParser {
public:
    /// BORROW: `textRef`: text of the caller; must outlive this parser; never deleted here.
    JsonParser(const char* textRef, long length);

    JsonNode parse();
    const String& getProblem() const;

private:
    /// BORROW: text of the caller; must outlive this parser; never deleted here.
    const char* textRef;
    long length_;
    long position_;
    String problem_;

    BOOLEAN failed() const;
    /// BORROW: `problemRef`: valid during the call; never deleted here.
    void fail(const char* problemRef);
    void skipBlanks();
    BOOLEAN consume(char expected);
    BOOLEAN expect(char expected);
    /// BORROW: `wordRef`: valid during the call; never deleted here.
    BOOLEAN consumeWord(const char* wordRef);
    BOOLEAN isDigit(long position) const;
    static void appendUtf8(StringBuilder& out, unsigned long code);
    unsigned long readHex4();
    String parseString();
    JsonNode parseNumber();
    JsonNode parseValue();
};

JsonParser::JsonParser(const char* textRef, long length) :
    textRef(textRef), length_(length), position_(0), problem_("")
{
}

/**
@return the first value of the text, or the missing node if it is blank
or it is not JSON (then `getProblem` tells why)
*/
JsonNode
JsonParser::parse()
{
    skipBlanks();
    if ( position_ >= length_ ) {
        JsonNode missing = JsonNode::missingNode();
        return missing;
    }
    JsonNode value = parseValue();
    if ( failed() ) {
        JsonNode missing = JsonNode::missingNode();
        return missing;
    }
    return value;
}

/**
@return the first problem found, "<problem> at offset <n>", or an empty
text if the text was read
*/
const String&
JsonParser::getProblem() const
{
    return problem_;
}

BOOLEAN
JsonParser::failed() const
{
    return !problem_.isEmpty();
}

void
JsonParser::fail(const char* problemRef)
{
    if ( failed() ) {
        return;
    }
    StringBuilder message;
    message.append(problemRef).append(" at offset ").append(position_);
    problem_ = message.toString();
    position_ = length_;
}

void
JsonParser::skipBlanks()
{
    while ( position_ < length_ &&
            (textRef[position_] == ' ' || textRef[position_] == '\t' ||
             textRef[position_] == '\n' || textRef[position_] == '\r') ) {
        position_++;
    }
}

BOOLEAN
JsonParser::consume(char expected)
{
    skipBlanks();
    if ( position_ < length_ && textRef[position_] == expected ) {
        position_++;
        return TRUE;
    }
    return FALSE;
}

BOOLEAN
JsonParser::expect(char expected)
{
    if ( !consume(expected) ) {
        StringBuilder problem;
        problem.append("expected '").append(expected).append("'");
        fail(problem.toString().c_str());
        return FALSE;
    }
    return TRUE;
}

BOOLEAN
JsonParser::consumeWord(const char* wordRef)
{
    long length = (long)strlen(wordRef);
    if ( position_ + length <= length_ &&
         strncmp(textRef + position_, wordRef, (size_t)length) == 0 ) {
        position_ += length;
        return TRUE;
    }
    return FALSE;
}

BOOLEAN
JsonParser::isDigit(long position) const
{
    return position < length_ &&
        textRef[position] >= '0' && textRef[position] <= '9';
}

void
JsonParser::appendUtf8(StringBuilder& out, unsigned long code)
{
    if ( code < 0x80UL ) {
        out.append((char)code);
    }
    else if ( code < 0x800UL ) {
        out.append((char)(0xC0UL | (code >> 6)));
        out.append((char)(0x80UL | (code & 0x3FUL)));
    }
    else if ( code < 0x10000UL ) {
        out.append((char)(0xE0UL | (code >> 12)));
        out.append((char)(0x80UL | ((code >> 6) & 0x3FUL)));
        out.append((char)(0x80UL | (code & 0x3FUL)));
    }
    else {
        out.append((char)(0xF0UL | (code >> 18)));
        out.append((char)(0x80UL | ((code >> 12) & 0x3FUL)));
        out.append((char)(0x80UL | ((code >> 6) & 0x3FUL)));
        out.append((char)(0x80UL | (code & 0x3FUL)));
    }
}

unsigned long
JsonParser::readHex4()
{
    unsigned long code = 0;
    for ( int i = 0; i < 4; i++ ) {
        if ( position_ >= length_ ) {
            fail("truncated unicode escape");
            return 0;
        }
        char c = textRef[position_++];
        int digit = 0;
        if ( c >= '0' && c <= '9' ) {
            digit = c - '0';
        }
        else if ( c >= 'a' && c <= 'f' ) {
            digit = c - 'a' + 10;
        }
        else if ( c >= 'A' && c <= 'F' ) {
            digit = c - 'A' + 10;
        }
        else {
            fail("bad unicode escape");
            return 0;
        }
        code = code * 16UL + (unsigned long)digit;
    }
    return code;
}

String
JsonParser::parseString()
{
    StringBuilder out;
    if ( !expect('"') ) {
        return out.toString();
    }
    while ( TRUE ) {
        if ( position_ >= length_ ) {
            fail("unterminated string");
            return out.toString();
        }
        char c = textRef[position_++];
        if ( c == '"' ) {
            return out.toString();
        }
        if ( (unsigned char)c < 0x20 ) {
            fail("control character in a string");
            return out.toString();
        }
        if ( c != '\\' ) {
            out.append(c);
            continue;
        }
        if ( position_ >= length_ ) {
            fail("unterminated string");
            return out.toString();
        }
        char escape = textRef[position_++];
        switch ( escape ) {
          case '"': out.append('"'); break;
          case '\\': out.append('\\'); break;
          case '/': out.append('/'); break;
          case 'b': out.append('\b'); break;
          case 'f': out.append('\f'); break;
          case 'n': out.append('\n'); break;
          case 'r': out.append('\r'); break;
          case 't': out.append('\t'); break;
          case 'u': {
            unsigned long code = readHex4();
            // Surrogate pair
            if ( code >= 0xD800UL && code <= 0xDBFFUL && consumeWord("\\u") ) {
                unsigned long low = readHex4();
                code = 0x10000UL + ((code - 0xD800UL) << 10) + (low - 0xDC00UL);
            }
            appendUtf8(out, code);
            break;
          }
          default:
            fail("bad escape");
            return out.toString();
        }
    }
    return out.toString();
}

/**
A number: an optional minus, an integer part without leading zeros, and
optional decimal part and exponent.
*/
JsonNode
JsonParser::parseNumber()
{
    long start = position_;
    if ( position_ < length_ && textRef[position_] == '-' ) {
        position_++;
    }
    if ( !isDigit(position_) ) {
        fail("unexpected character");
        JsonNode missing = JsonNode::missingNode();
        return missing;
    }
    if ( textRef[position_] == '0' && isDigit(position_ + 1) ) {
        fail("leading zero in a number");
        JsonNode missing = JsonNode::missingNode();
        return missing;
    }
    while ( isDigit(position_) ) {
        position_++;
    }
    BOOLEAN integral = TRUE;
    if ( position_ < length_ && textRef[position_] == '.' ) {
        integral = FALSE;
        position_++;
        if ( !isDigit(position_) ) {
            fail("missing digits after the decimal point");
            JsonNode missing = JsonNode::missingNode();
            return missing;
        }
        while ( isDigit(position_) ) {
            position_++;
        }
    }
    if ( position_ < length_ &&
         (textRef[position_] == 'e' || textRef[position_] == 'E') ) {
        integral = FALSE;
        position_++;
        if ( position_ < length_ &&
             (textRef[position_] == '+' || textRef[position_] == '-') ) {
            position_++;
        }
        if ( !isDigit(position_) ) {
            fail("missing digits in the exponent");
            JsonNode missing = JsonNode::missingNode();
            return missing;
        }
        while ( isDigit(position_) ) {
            position_++;
        }
    }
    if ( integral ) {
        JsonNode number = JsonNode::newIntegralNumber(
            strtol(textRef + start, NULL, 10));
        return number;
    }
    JsonNode number = JsonNode::newNumber(strtod(textRef + start, NULL));
    return number;
}

JsonNode
JsonParser::parseValue()
{
    skipBlanks();
    if ( position_ >= length_ ) {
        fail("unexpected end");
        JsonNode missing = JsonNode::missingNode();
        return missing;
    }
    char c = textRef[position_];
    if ( c == '{' ) {
        position_++;
        JsonNode object = JsonNode::newObject();
        if ( consume('}') ) {
            return object;
        }
        do {
            skipBlanks();
            String name = parseString();
            expect(':');
            JsonNode value = parseValue();
            object.put(name, value);
        } while ( consume(',') );
        expect('}');
        return object;
    }
    if ( c == '[' ) {
        position_++;
        JsonNode array = JsonNode::newArray();
        if ( consume(']') ) {
            return array;
        }
        do {
            JsonNode value = parseValue();
            array.add(value);
        } while ( consume(',') );
        expect(']');
        return array;
    }
    if ( c == '"' ) {
        String text = parseString();
        JsonNode node = JsonNode::newString(text);
        return node;
    }
    if ( consumeWord("true") ) {
        JsonNode node = JsonNode::newBoolean(TRUE);
        return node;
    }
    if ( consumeWord("false") ) {
        JsonNode node = JsonNode::newBoolean(FALSE);
        return node;
    }
    if ( consumeWord("null") ) {
        JsonNode node = JsonNode::newNull();
        return node;
    }
    JsonNode number = parseNumber();
    return number;
}

/**
@return the length of the text, counted as a long (`String::length` is a 16
bit int in real mode)
*/
/// BORROW: `textRef`: valid during the call; never deleted here.
static long
textLength(const char* textRef)
{
    long length = 0;
    while ( textRef[length] != '\0' ) {
        length++;
    }
    return length;
}

ObjectMapper::ObjectMapper() : readProblem_("")
{
}

JsonNode
ObjectMapper::readTree(const String& content)
{
    JsonParser parser(content.c_str(), textLength(content.c_str()));
    JsonNode root = parser.parse();
    readProblem_ = parser.getProblem();
    return root;
}

JsonNode
ObjectMapper::readTree(InputStream* sourceRef)
{
    StringBuilder content;
    unsigned char buffer[512];
    int count;
    while ( (count = sourceRef->read(buffer, 0, (int)sizeof(buffer))) > 0 ) {
        content.append((const char*)buffer, 0, count);
    }
    JsonNode root = readTree(content.toString());
    return root;
}

const String&
ObjectMapper::getReadProblem() const
{
    return readProblem_;
}
