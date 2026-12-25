#include <errno.h>
#include <limits.h>
#include <stdlib.h>

#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "java/util/StringTokenizer.h"
#include "vsdk/toolkit/io/geometry/ply/_ReaderPlyHeader.h"

_ReaderPlyProperty::_ReaderPlyProperty() : name(), list(FALSE), countType(), type()
{
}

_ReaderPlyProperty::_ReaderPlyProperty(const String& name, const String& type)
    : name(name), list(FALSE), countType(), type(type)
{
}

_ReaderPlyProperty::_ReaderPlyProperty(const String& name, const String& countType,
                                       const String& type)
    : name(name), list(TRUE), countType(countType), type(type)
{
}

BOOLEAN _ReaderPlyProperty::isFaceIndexList() const
{
    return list && (name.equals("vertex_indices") || name.equals("vertex_index"));
}

_ReaderPlyElement::_ReaderPlyElement() : name(), count(0), properties()
{
}

_ReaderPlyElement::_ReaderPlyElement(const String& name, int count)
    : name(name), count(count), properties()
{
}

_ReaderPlyHeader::_ReaderPlyHeader() : format(ASCII), elements()
{
}

/// BORROW: `problemRef`: valid during the call; never deleted here.
static BOOLEAN fail(String* problemRef, const String& text)
{
    if ( problemRef != 0 ) {
        *problemRef = text;
    }
    return FALSE;
}

/// BORROW: `formatRef`, `problemRef`: valid during the call; never deleted here.
static BOOLEAN plyFormat(const String& name, int* formatRef, String* problemRef)
{
    if ( name.equals("ascii") ) {
        *formatRef = _ReaderPlyHeader::ASCII;
    }
    else if ( name.equals("binary_little_endian") ) {
        *formatRef = _ReaderPlyHeader::BINARY_LITTLE_ENDIAN;
    }
    else if ( name.equals("binary_big_endian") ) {
        *formatRef = _ReaderPlyHeader::BINARY_BIG_ENDIAN;
    }
    else {
        return fail(problemRef, String("unsupported PLY format: ") + name);
    }
    return TRUE;
}

/// BORROW: `problemRef`: valid during the call; never deleted here.
static BOOLEAN requireTokens(const ArrayList<String>& tokens, int count,
                             const String& line, String* problemRef)
{
    if ( tokens.size() < count ) {
        return fail(problemRef, String("PLY header line \"") + line + "\" is malformed");
    }
    return TRUE;
}

// `property type name` or `property list countType type name`.
/// BORROW: `propertyRef`, `problemRef`: valid during the call; never deleted here.
static BOOLEAN plyProperty(const ArrayList<String>& tokens, const String& line,
                           _ReaderPlyProperty* propertyRef, String* problemRef)
{
    if ( tokens.size() >= 2 && tokens.get(1).equals("list") ) {
        if ( !requireTokens(tokens, 5, line, problemRef) ) {
            return FALSE;
        }
        *propertyRef = _ReaderPlyProperty(tokens.get(4), tokens.get(2), tokens.get(3));
        return TRUE;
    }
    if ( !requireTokens(tokens, 3, line, problemRef) ) {
        return FALSE;
    }
    *propertyRef = _ReaderPlyProperty(tokens.get(2), tokens.get(1));
    return TRUE;
}

BOOLEAN _ReaderPlyHeader::read(InputStream& input, _ReaderPlyHeader* headerRef, String* problemRef)
{
    String line;
    if ( !readLine(input, &line) || !line.trim().equals("ply") ) {
        return fail(problemRef, "input is not a PLY stream");
    }

    while ( readLine(input, &line) ) {
        ArrayList<String> tokens = splitWhitespace(line);
        if ( tokens.isEmpty() ) {
            continue;
        }
        String keyword = tokens.get(0).toLowerCase();
        if ( keyword.equals("end_header") ) {
            return TRUE;
        }
        else if ( keyword.equals("format") ) {
            if ( !requireTokens(tokens, 2, line, problemRef) ||
                 !plyFormat(tokens.get(1).toLowerCase(), &headerRef->format, problemRef) ) {
                return FALSE;
            }
        }
        else if ( keyword.equals("element") ) {
            int count = 0;
            if ( !requireTokens(tokens, 3, line, problemRef) ||
                 !parseInt(tokens.get(2), &count, problemRef) ) {
                return FALSE;
            }
            headerRef->elements.add(_ReaderPlyElement(tokens.get(1), count));
        }
        else if ( keyword.equals("property") && !headerRef->elements.isEmpty() ) {
            _ReaderPlyProperty property;
            if ( !plyProperty(tokens, line, &property, problemRef) ) {
                return FALSE;
            }
            headerRef->elements.get(headerRef->elements.size() - 1).getProperties().add(property);
        }
        // comment, obj_info and properties before any element are ignored
    }
    return fail(problemRef, "PLY header ends before end_header");
}

BOOLEAN _ReaderPlyHeader::readLine(InputStream& input, String* lineRef)
{
    int value = input.read();
    if ( value < 0 ) {
        return FALSE;
    }
    StringBuilder out;
    for ( ; value >= 0 && value != '\n'; value = input.read() ) {
        if ( value != '\r' ) {
            out.append((char)value);
        }
    }
    *lineRef = out.toString();
    return TRUE;
}

ArrayList<String> _ReaderPlyHeader::splitWhitespace(const String& line)
{
    ArrayList<String> tokens;
    StringTokenizer tokenizer(line);
    while ( tokenizer.hasMoreTokens() ) {
        tokens.add(tokenizer.nextToken());
    }
    return tokens;
}

/// BORROW: `problemRef`: valid during the call; never deleted here.
static BOOLEAN notANumber(const String& text, String* problemRef)
{
    return fail(problemRef, String("For input string: \"") + text + "\"");
}

BOOLEAN _ReaderPlyHeader::parseInt(const String& text, int* valueRef, String* problemRef)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* startRef = text.c_str();
    /// BORROW: position after the number in the parsed text; valid in this function; never deleted
    /// here.
    char* endRef = 0;
    errno = 0;
    long number = strtol(startRef, &endRef, 10);
    if ( endRef == startRef || *endRef != '\0' || errno != 0 ||
         number < INT_MIN || number > INT_MAX ) {
        return notANumber(text, problemRef);
    }
    *valueRef = (int)number;
    return TRUE;
}

BOOLEAN _ReaderPlyHeader::parseDouble(const String& text, double* valueRef, String* problemRef)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* startRef = text.c_str();
    /// BORROW: position after the number in the parsed text; valid in this function; never deleted
    /// here.
    char* endRef = 0;
    double number = strtod(startRef, &endRef);
    if ( endRef == startRef || *endRef != '\0' ) {
        return notANumber(text, problemRef);
    }
    *valueRef = number;
    return TRUE;
}
