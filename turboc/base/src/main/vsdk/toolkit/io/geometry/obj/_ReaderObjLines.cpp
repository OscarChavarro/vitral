#include <errno.h>
#include <limits.h>
#include <stdlib.h>

#include "java/util/ArrayList.txx"
#include "java/util/StringTokenizer.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjLines.h"

ArrayList<String> _ReaderObjLines::tokens(const String& line)
{
    ArrayList<String> tokens;
    StringTokenizer tokenizer(line);
    while ( tokenizer.hasMoreTokens() ) {
        tokens.add(tokenizer.nextToken());
    }
    return tokens;
}

BOOLEAN _ReaderObjLines::token(const ArrayList<String>& tokens, int at, const String& line,
                               String* valueRef, String* problemRef)
{
    if ( at >= tokens.size() ) {
        return malformed(line, problemRef);
    }
    *valueRef = tokens.get(at);
    return TRUE;
}

BOOLEAN _ReaderObjLines::malformed(const String& line, String* problemRef)
{
    if ( problemRef != 0 ) {
        *problemRef = String("OBJ line \"") + line + "\" is malformed";
    }
    return FALSE;
}

BOOLEAN _ReaderObjLines::parseDouble(const String& text, double* valueRef)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* startRef = text.c_str();
    /// BORROW: position after the number in the parsed text; valid in this function; never deleted
    /// here.
    char* endRef = 0;
    double number = strtod(startRef, &endRef);
    if ( endRef == startRef ) {
        return FALSE;
    }
    // Java accepts a float or double suffix
    if ( *endRef == 'd' || *endRef == 'D' || *endRef == 'f' || *endRef == 'F' ) {
        endRef++;
    }
    if ( *endRef != '\0' ) {
        return FALSE;
    }
    *valueRef = number;
    return TRUE;
}

BOOLEAN _ReaderObjLines::parseInt(const String& text, int* valueRef)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* startRef = text.c_str();
    /// BORROW: position after the number in the parsed text; valid in this function; never deleted
    /// here.
    char* endRef = 0;
    errno = 0;
    long number = strtol(startRef, &endRef, 10);
    if ( endRef == startRef || *endRef != '\0' || errno != 0 || number < INT_MIN ||
         number > INT_MAX ) {
        return FALSE;
    }
    *valueRef = (int)number;
    return TRUE;
}
