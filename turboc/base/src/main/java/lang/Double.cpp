#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Integer.h"
#include "java/lang/Long.h"
#include "java/lang/NumberFormatException.h"
#include "java/lang/_FloatingDecimal.h"
#include "vsdk/toolkit/common/Cpp98Support.h"


static BOOLEAN isSpace(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f';
}

/**
Parses an optional sign followed by decimal digits (already validated), as
`strtoll` (missing in old C libraries, i.e. libc 5), accumulating a negative
value as Java's `Long.parseLong` does, so `Long.MIN_VALUE` is covered.
@return false on overflow of `long long`
*/
/// BORROW: `textRef`, `outValueRef`: valid during the call; never deleted here.
static BOOLEAN parseDecimalLongLong(const char* textRef, long long* outValueRef)
{
    BOOLEAN negative = FALSE;
    if ( *textRef == '+' || *textRef == '-' ) {
        negative = *textRef == '-';
        textRef++;
    }
    long long limit = negative ? Long::MIN_VALUE : -Long::MAX_VALUE;
    long long multiplyLimit = limit / 10;
    long long value = 0;
    for ( ; *textRef != '\0'; textRef++ ) {
        int digit = *textRef - '0';
        if ( value < multiplyLimit ) {
            return FALSE;
        }
        value *= 10;
        if ( value < limit + digit ) {
            return FALSE;
        }
        value -= digit;
    }
    *outValueRef = negative ? value : -value;
    return TRUE;
}

BOOLEAN Double::parseDouble(const String& text, double* outValueRef)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* startRef = text.c_str();
    while ( isSpace(*startRef) ) {
        startRef++;
    }
    if ( *startRef == '\0' ) {
        return FALSE;
    }
    /// BORROW: place inside the parsed text; valid in this function; never deleted here.
    char* endRef = NULL;
    double value = strtod(startRef, &endRef);
    if ( endRef == startRef ) {
        return FALSE;
    }
    // Java accepts an optional float/double suffix
    if ( *endRef == 'd' || *endRef == 'D' || *endRef == 'f' || *endRef == 'F' ) {
        endRef++;
    }
    while ( isSpace(*endRef) ) {
        endRef++;
    }
    if ( *endRef != '\0' ) {
        return FALSE;
    }
    *outValueRef = value;
    return TRUE;
}

double Double::parseDouble(const String& text)
{
    double value = 0.0;
    if ( parseDouble(text, &value) ) {
        return value;
    }
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* startRef = text.c_str();
    while ( isSpace(*startRef) ) {
        startRef++;
    }
    if ( *startRef == '\0' ) {
        String message = text;
        if ( text.isEmpty() ) {
            message = "empty String";
        }
        throw NumberFormatException(message);
    }
    throw NumberFormatException(
        String("For input string: \"") + text + "\"");
}

String Double::toString(double value)
{
    return _FloatingDecimal::toString(value, _FloatingDecimal::DOUBLE_PRECISION,
        _FloatingDecimal::DOUBLE_MIN_EXPONENT);
}

/**
@return true if the text is an optional sign followed by one or more
decimal digits
*/
/// BORROW: `textRef`: valid during the call; never deleted here.
static BOOLEAN isDecimalInteger(const char* textRef)
{
    if ( *textRef == '+' || *textRef == '-' ) {
        textRef++;
    }
    if ( *textRef == '\0' ) {
        return FALSE;
    }
    for ( ; *textRef != '\0'; textRef++ ) {
        if ( *textRef < '0' || *textRef > '9' ) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN Integer::parseInt(const String& text, int* outValueRef)
{
    long long value = 0;
    if ( !isDecimalInteger(text.c_str()) ||
         !parseDecimalLongLong(text.c_str(), &value) ||
         value < MIN_VALUE || value > MAX_VALUE ) {
        return FALSE;
    }
    *outValueRef = (int)value;
    return TRUE;
}

int Integer::parseInt(const String& text)
{
    int value = 0;
    if ( !parseInt(text, &value) ) {
        throw NumberFormatException(
            String("For input string: \"") + text + "\"");
    }
    return value;
}

BOOLEAN Long::parseLong(const String& text, long long* outValueRef)
{
    long long value = 0;
    if ( !isDecimalInteger(text.c_str()) ||
         !parseDecimalLongLong(text.c_str(), &value) ) {
        return FALSE;
    }
    *outValueRef = value;
    return TRUE;
}

long long Long::parseLong(const String& text)
{
    long long value = 0;
    if ( !parseLong(text, &value) ) {
        throw NumberFormatException(
            String("For input string: \"") + text + "\"");
    }
    return value;
}


int Double::compare(double d1, double d2)
{
    if ( d1 < d2 ) {
        return -1;
    }
    if ( d1 > d2 ) {
        return 1;
    }

    // Values are equal or some of them is NaN: compare as Java
    // `doubleToLongBits`, where NaN is canonical and sorts last, and -0.0
    // sorts before 0.0
    BOOLEAN nan1 = Cpp98Support::isNaN(d1);
    BOOLEAN nan2 = Cpp98Support::isNaN(d2);
    if ( nan1 || nan2 ) {
        return nan1 == nan2 ? 0 : (nan1 ? 1 : -1);
    }
    BOOLEAN negative1 = Cpp98Support::signBit(d1);
    BOOLEAN negative2 = Cpp98Support::signBit(d2);
    if ( negative1 == negative2 ) {
        return 0;
    }
    return negative1 ? -1 : 1;
}

const double Double::MIN_VALUE = 4.9406564584124654e-324;
const double Double::MAX_VALUE = 1.7976931348623157e+308;
const double Double::MIN_NORMAL = 2.2250738585072014e-308;
const double Double::POSITIVE_INFINITY = HUGE_VAL;
const double Double::NEGATIVE_INFINITY = -HUGE_VAL;
const double Double::NaN = Cpp98Support::nan();


BOOLEAN Double::isNaN(double value)
{
    return value != value;
}

BOOLEAN Double::isFinite(double value)
{
    return value >= -MAX_VALUE && value <= MAX_VALUE;
}

#ifdef VSDK_HAS_LONG_LONG
long long Double::doubleToRawLongBits(double value)
{
    long long bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

long long Double::doubleToLongBits(double value)
{
    return isNaN(value) ? VSDK_LL(0x7ff8000000000000) : doubleToRawLongBits(value);
}

double Double::longBitsToDouble(long long bits)
{
    double value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}
#endif
