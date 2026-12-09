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
                               String* value, String* problem)
{
    if ( at >= tokens.size() ) {
        return malformed(line, problem);
    }
    *value = tokens.get(at);
    return TRUE;
}

BOOLEAN _ReaderObjLines::malformed(const String& line, String* problem)
{
    if ( problem != 0 ) {
        *problem = String("OBJ line \"") + line + "\" is malformed";
    }
    return FALSE;
}

BOOLEAN _ReaderObjLines::parseDouble(const String& text, double* value)
{
    const char* start = text.c_str();
    char* end = 0;
    double number = strtod(start, &end);
    if ( end == start ) {
        return FALSE;
    }
    // Java accepts a float or double suffix
    if ( *end == 'd' || *end == 'D' || *end == 'f' || *end == 'F' ) {
        end++;
    }
    if ( *end != '\0' ) {
        return FALSE;
    }
    *value = number;
    return TRUE;
}

BOOLEAN _ReaderObjLines::parseInt(const String& text, int* value)
{
    const char* start = text.c_str();
    char* end = 0;
    errno = 0;
    long number = strtol(start, &end, 10);
    if ( end == start || *end != '\0' || errno != 0 || number < INT_MIN ||
         number > INT_MAX ) {
        return FALSE;
    }
    *value = (int)number;
    return TRUE;
}
