#include <cstdio>
#include <cstdlib>

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/json/JsonWriter.h"

using jackson::databind::JsonNode;

java::String
JsonWriter::toString(const JsonNode &node)
{
    java::StringBuilder out;
    appendNode(out, node);
    return out.toString();
}

void
JsonWriter::appendNode(java::StringBuilder &out, const JsonNode &node)
{
    switch ( node.type() ) {
      case JsonNode::BOOLEAN:
        out.append(node.asBoolean());
        break;
      case JsonNode::NUMBER:
        if ( node.isIntegralNumber() ) {
            out.append(node.asText());
        }
        else {
            appendDouble(out, node.asDouble());
        }
        break;
      case JsonNode::STRING:
        appendString(out, node.asText());
        break;
      case JsonNode::ARRAY:
        out.append('[');
        for ( long i = 0; i < node.size(); i++ ) {
            if ( i > 0 ) {
                out.append(',');
            }
            appendNode(out, node.path(i));
        }
        out.append(']');
        break;
      case JsonNode::OBJECT: {
        out.append('{');
        java::Iterator<java::String> names = node.fieldNames();
        bool isFirst = true;
        while ( names.hasNext() ) {
            const java::String name = names.next();
            if ( !isFirst ) {
                out.append(',');
            }
            isFirst = false;
            appendString(out, name);
            out.append(':');
            appendNode(out, node.path(name));
        }
        out.append('}');
        break;
      }
      default:
        out.append("null");
        break;
    }
}

void
JsonWriter::appendDouble(java::StringBuilder &out, double value)
{
    if ( !java::Double::isFinite(value) ) {
        out.append("null");
        return;
    }
    char digits[64];
    for ( int precision = 1; precision <= 17; precision++ ) {
        std::snprintf(digits, sizeof(digits), "%.*g", precision, value);
        if ( std::strtod(digits, nullptr) == value ) {
            break;
        }
    }
    bool hasPoint = false;
    for ( int i = 0; digits[i] != '\0'; i++ ) {
        const char c = digits[i];
        if ( (c >= '0' && c <= '9') || c == '-' || c == '+' ) {
            out.append(c);
        }
        else if ( c == 'e' ) {
            out.append(c);
            hasPoint = true;
        }
        else if ( !hasPoint ) {
            // The decimal separator of the locale
            out.append('.');
            hasPoint = true;
        }
    }
    if ( !hasPoint ) {
        // So it is read again as a double
        out.append(".0");
    }
}

void
JsonWriter::appendString(java::StringBuilder &out, const java::String &text)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *textRef = text.c_str();
    const int length = text.length();
    out.append('"');
    int i = 0;
    while ( i < length ) {
        const unsigned char c = static_cast<unsigned char>(textRef[i]);
        if ( c >= 0x80 ) {
            const int count = utf8Length(textRef + i, length - i);
            if ( count == 0 ) {
                out.append("\xEF\xBF\xBD");
                i++;
            }
            else {
                out.append(textRef, i, count);
                i += count;
            }
            continue;
        }
        switch ( c ) {
          case '"': out.append("\\\""); break;
          case '\\': out.append("\\\\"); break;
          case '\b': out.append("\\b"); break;
          case '\f': out.append("\\f"); break;
          case '\n': out.append("\\n"); break;
          case '\r': out.append("\\r"); break;
          case '\t': out.append("\\t"); break;
          default:
            if ( c < 0x20 || c == 0x7F ) {
                char escape[8];
                std::snprintf(escape, sizeof(escape), "\\u%04x", static_cast<unsigned int>(c));
                out.append(escape);
            }
            else {
                out.append(static_cast<char>(c));
            }
            break;
        }
        i++;
    }
    out.append('"');
}

/**
@return the bytes of the character at the start of the text, or 0 if they are
not UTF-8 (RFC 3629: no overlong forms, no surrogates, up to U+10FFFF)
*/
int
JsonWriter::utf8Length(const char *textRef, int available)
{
    const unsigned char first = static_cast<unsigned char>(textRef[0]);
    int count;
    unsigned int minimumSecond = 0x80;
    unsigned int maximumSecond = 0xBF;
    if ( first < 0x80 ) {
        return 1;
    }
    else if ( first >= 0xC2 && first <= 0xDF ) {
        count = 2;
    }
    else if ( first >= 0xE0 && first <= 0xEF ) {
        count = 3;
        if ( first == 0xE0 ) {
            minimumSecond = 0xA0;
        }
        if ( first == 0xED ) {
            maximumSecond = 0x9F;
        }
    }
    else if ( first >= 0xF0 && first <= 0xF4 ) {
        count = 4;
        if ( first == 0xF0 ) {
            minimumSecond = 0x90;
        }
        if ( first == 0xF4 ) {
            maximumSecond = 0x8F;
        }
    }
    else {
        return 0;
    }
    if ( count > available ) {
        return 0;
    }
    for ( int i = 1; i < count; i++ ) {
        const unsigned int next = static_cast<unsigned char>(textRef[i]);
        if ( next < minimumSecond || next > maximumSecond ) {
            return 0;
        }
        minimumSecond = 0x80;
        maximumSecond = 0xBF;
    }
    return count;
}

bool
JsonWriter::isUtf8Text(const char *textRef, int length)
{
    int i = 0;
    while ( i < length ) {
        const int count = textRef[i] == '\0' ? 0 : utf8Length(textRef + i, length - i);
        if ( count == 0 ) {
            return false;
        }
        i += count;
    }
    return true;
}
