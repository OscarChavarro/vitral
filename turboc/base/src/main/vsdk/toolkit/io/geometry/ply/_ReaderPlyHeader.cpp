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

static BOOLEAN fail(String* problem, const String& text)
{
    if ( problem != 0 ) {
        *problem = text;
    }
    return FALSE;
}

static BOOLEAN plyFormat(const String& name, int* format, String* problem)
{
    if ( name.equals("ascii") ) {
        *format = _ReaderPlyHeader::ASCII;
    }
    else if ( name.equals("binary_little_endian") ) {
        *format = _ReaderPlyHeader::BINARY_LITTLE_ENDIAN;
    }
    else if ( name.equals("binary_big_endian") ) {
        *format = _ReaderPlyHeader::BINARY_BIG_ENDIAN;
    }
    else {
        return fail(problem, String("unsupported PLY format: ") + name);
    }
    return TRUE;
}

static BOOLEAN requireTokens(const ArrayList<String>& tokens, int count,
                             const String& line, String* problem)
{
    if ( tokens.size() < count ) {
        return fail(problem, String("PLY header line \"") + line + "\" is malformed");
    }
    return TRUE;
}

// `property type name` or `property list countType type name`.
static BOOLEAN plyProperty(const ArrayList<String>& tokens, const String& line,
                           _ReaderPlyProperty* property, String* problem)
{
    if ( tokens.size() >= 2 && tokens.get(1).equals("list") ) {
        if ( !requireTokens(tokens, 5, line, problem) ) {
            return FALSE;
        }
        *property = _ReaderPlyProperty(tokens.get(4), tokens.get(2), tokens.get(3));
        return TRUE;
    }
    if ( !requireTokens(tokens, 3, line, problem) ) {
        return FALSE;
    }
    *property = _ReaderPlyProperty(tokens.get(2), tokens.get(1));
    return TRUE;
}

BOOLEAN _ReaderPlyHeader::read(InputStream& input, _ReaderPlyHeader* header, String* problem)
{
    String line;
    if ( !readLine(input, &line) || !line.trim().equals("ply") ) {
        return fail(problem, "input is not a PLY stream");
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
            if ( !requireTokens(tokens, 2, line, problem) ||
                 !plyFormat(tokens.get(1).toLowerCase(), &header->format, problem) ) {
                return FALSE;
            }
        }
        else if ( keyword.equals("element") ) {
            int count = 0;
            if ( !requireTokens(tokens, 3, line, problem) ||
                 !parseInt(tokens.get(2), &count, problem) ) {
                return FALSE;
            }
            header->elements.add(_ReaderPlyElement(tokens.get(1), count));
        }
        else if ( keyword.equals("property") && !header->elements.isEmpty() ) {
            _ReaderPlyProperty property;
            if ( !plyProperty(tokens, line, &property, problem) ) {
                return FALSE;
            }
            header->elements.get(header->elements.size() - 1).getProperties().add(property);
        }
        // comment, obj_info and properties before any element are ignored
    }
    return fail(problem, "PLY header ends before end_header");
}

BOOLEAN _ReaderPlyHeader::readLine(InputStream& input, String* line)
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
    *line = out.toString();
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

static BOOLEAN notANumber(const String& text, String* problem)
{
    return fail(problem, String("For input string: \"") + text + "\"");
}

BOOLEAN _ReaderPlyHeader::parseInt(const String& text, int* value, String* problem)
{
    const char* start = text.c_str();
    char* end = 0;
    errno = 0;
    long number = strtol(start, &end, 10);
    if ( end == start || *end != '\0' || errno != 0 ||
         number < INT_MIN || number > INT_MAX ) {
        return notANumber(text, problem);
    }
    *value = (int)number;
    return TRUE;
}

BOOLEAN _ReaderPlyHeader::parseDouble(const String& text, double* value, String* problem)
{
    const char* start = text.c_str();
    char* end = 0;
    double number = strtod(start, &end);
    if ( end == start || *end != '\0' ) {
        return notANumber(text, problem);
    }
    *value = number;
    return TRUE;
}
