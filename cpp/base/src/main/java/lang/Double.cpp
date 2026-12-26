#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "java/lang/Double.h"
#include "java/lang/Integer.h"
#include "java/lang/Long.h"
#include "java/lang/NumberFormatException.h"
#include "java/lang/_FloatingDecimal.h"

namespace java {

namespace {
bool isSpace(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f';
}
}

double Double::parseDouble(const java::String& text)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* startRef = text.c_str();
    while ( isSpace(*startRef) ) {
        startRef++;
    }
    if ( *startRef == '\0' ) {
        throw NumberFormatException(
            text.isEmpty() ? java::String("empty String") : text);
    }
    /// BORROW: place inside the parsed text; valid in this function; never deleted here.
    char* endRef = nullptr;
    double value = std::strtod(startRef, &endRef);
    if ( endRef == startRef ) {
        throw NumberFormatException(
            java::String("For input string: \"") + text + "\"");
    }
    // Java accepts an optional float/double suffix
    if ( *endRef == 'd' || *endRef == 'D' || *endRef == 'f' || *endRef == 'F' ) {
        endRef++;
    }
    while ( isSpace(*endRef) ) {
        endRef++;
    }
    if ( *endRef != '\0' ) {
        throw NumberFormatException(
            java::String("For input string: \"") + text + "\"");
    }
    return value;
}

java::String Double::toString(double value)
{
    return _FloatingDecimal::toString(value, _FloatingDecimal::DOUBLE_PRECISION,
        _FloatingDecimal::DOUBLE_MIN_EXPONENT);
}

int Integer::parseInt(const java::String& text)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* startRef = text.c_str();
    if ( *startRef == '\0' ) {
        throw NumberFormatException(
            java::String("For input string: \"") + text + "\"");
    }
    /// BORROW: `startRef`; valid in this function; never deleted here.
    const char* pRef = startRef;
    if ( *pRef == '+' || *pRef == '-' ) {
        pRef++;
    }
    if ( *pRef == '\0' ) {
        throw NumberFormatException(
            java::String("For input string: \"") + text + "\"");
    }
    /// BORROW: `pRef`; valid in this function; never deleted here.
    for ( const char* qRef = pRef; *qRef != '\0'; qRef++ ) {
        if ( *qRef < '0' || *qRef > '9' ) {
            throw NumberFormatException(
                java::String("For input string: \"") + text + "\"");
        }
    }
    errno = 0;
    long long value = std::strtoll(startRef, nullptr, 10);
    if ( errno != 0 || value < MIN_VALUE || value > MAX_VALUE ) {
        throw NumberFormatException(
            java::String("For input string: \"") + text + "\"");
    }
    return (int)value;
}

long long Long::parseLong(const java::String& text)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* startRef = text.c_str();
    /// BORROW: `startRef`; valid in this function; never deleted here.
    const char* pRef = startRef;
    if ( *pRef == '+' || *pRef == '-' ) {
        pRef++;
    }
    if ( *pRef == '\0' ) {
        throw NumberFormatException(
            java::String("For input string: \"") + text + "\"");
    }
    /// BORROW: `pRef`; valid in this function; never deleted here.
    for ( const char* qRef = pRef; *qRef != '\0'; qRef++ ) {
        if ( *qRef < '0' || *qRef > '9' ) {
            throw NumberFormatException(
                java::String("For input string: \"") + text + "\"");
        }
    }
    errno = 0;
    long long value = std::strtoll(startRef, nullptr, 10);
    if ( errno != 0 ) {
        throw NumberFormatException(
            java::String("For input string: \"") + text + "\"");
    }
    return value;
}

}

int java::Double::compare(double d1, double d2)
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
    bool nan1 = std::isnan(d1);
    bool nan2 = std::isnan(d2);
    if ( nan1 || nan2 ) {
        return nan1 == nan2 ? 0 : (nan1 ? 1 : -1);
    }
    bool negative1 = std::signbit(d1);
    bool negative2 = std::signbit(d2);
    if ( negative1 == negative2 ) {
        return 0;
    }
    return negative1 ? -1 : 1;
}


bool java::Double::isNaN(double value)
{
    return value != value;
}

bool java::Double::isFinite(double value)
{
    return value >= -MAX_VALUE && value <= MAX_VALUE;
}

long long java::Double::doubleToRawLongBits(double value)
{
    long long bits;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

long long java::Double::doubleToLongBits(double value)
{
    return isNaN(value) ? 0x7ff8000000000000LL : doubleToRawLongBits(value);
}

double java::Double::longBitsToDouble(long long bits)
{
    double value;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}
