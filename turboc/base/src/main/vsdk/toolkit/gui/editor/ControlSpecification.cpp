#include <stddef.h>
#include <ctype.h>
#include <math.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/NumberFormatException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/editor/ControlSpecification.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "java/util/ArrayList.txx"

const char *const ControlSpecification::INFINITE = "INFINITE";


static String trim(const String &text)
{
    int begin = 0;
    int end = text.length();
    while ( begin < end && isspace((unsigned char)text.charAt(begin)) ) {
        begin++;
    }
    while ( end > begin && isspace((unsigned char)text.charAt(end - 1)) ) {
        end--;
    }
    return text.substring(begin, end);
}

/**
Splits as Java `String.split` does with a one character pattern: trailing
empty fields are dropped.
*/
static ArrayList<String> split(const String &text, char separator)
{
    ArrayList<String> parts;
    int begin = 0;
    for ( ;; ) {
        int end = text.indexOf(separator, begin);
        if ( end < 0 ) {
            parts.add(text.substring(begin));
            break;
        }
        parts.add(text.substring(begin, end));
        begin = end + 1;
    }
    while ( !parts.isEmpty() && parts.get(parts.size() - 1).isEmpty() ) {
        parts.remove(parts.size() - 1);
    }
    return parts;
}

static double parseLimit(const String &limit)
{
    // The signed spellings are built apart: gcc 2.7.2 dies (internal
    // compiler error) on String temporaries inside these conditions
    const String infinite(ControlSpecification::INFINITE);
    const String positiveInfinite = String("+") + infinite;
    const String negativeInfinite = String("-") + infinite;
    if ( limit.equals(infinite) || limit.equals(positiveInfinite) ) {
        return HUGE_VAL;
    }
    if ( limit.equals(negativeInfinite) ) {
        return -HUGE_VAL;
    }
    return Double::parseDouble(limit);
}


ControlSpecification::ControlSpecification(const String &type,
    const String &name, const String &intervalText,
    double lowerBound, double upperBound, BOOLEAN lowerInclusive,
    BOOLEAN upperInclusive) :
    type(type), name(name), intervalText(intervalText),
    lowerBound(lowerBound), upperBound(upperBound),
    lowerInclusive(lowerInclusive), upperInclusive(upperInclusive)
{
}

ControlSpecification *
ControlSpecification::parse(const String &specification)
{
    ArrayList<String> parts = split(specification, ';');
    if ( parts.size() < 2 || parts.size() > 3 ) {
        reportMalformed(specification,
            "expected \"type;name\" or \"type;name;interval\"");
        return NULL;
    }

    String type = trim(parts.get(0));
    String name = trim(parts.get(1));
    if ( type.isEmpty() || name.isEmpty() ) {
        reportMalformed(specification, "empty type or name");
        return NULL;
    }

    if ( parts.size() == 2 || trim(parts.get(2)).isEmpty() ) {
        return new ControlSpecification(type, name, "",
            -HUGE_VAL,
            HUGE_VAL, FALSE, FALSE);
    }

    String interval = trim(parts.get(2));
    char open = interval.charAt(0);
    char close = interval.charAt(interval.length() - 1);
    if ( (open != '[' && open != '(') || (close != ']' && close != ')') ) {
        reportMalformed(specification,
            "interval must start with '[' or '(' and end with ']' or ')'");
        return NULL;
    }

    ArrayList<String> limits =
        split(interval.substring(1, interval.length() - 1), ',');
    if ( limits.size() != 2 ) {
        reportMalformed(specification,
            "interval must have two limits separated by ','");
        return NULL;
    }

    double lower;
    double upper;
    try {
        lower = parseLimit(trim(limits.get(0)));
        upper = parseLimit(trim(limits.get(1)));
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const NumberFormatException & ) {
        reportMalformed(specification, "invalid interval limit");
        return NULL;
    }
#endif
    if ( lower > upper ) {
        reportMalformed(specification,
            "lower limit is greater than upper limit");
        return NULL;
    }

    return new ControlSpecification(type, name,
        interval, lower, upper, open == '[', close == ']');
}

void
ControlSpecification::reportMalformed(const String &specification,
                                      const char *reasonRef)
{
    Logger::reportMessage("ControlSpecification", Logger::WARNING,
        "ControlSpecification.parse",
        String("Ignoring malformed control specification \"") +
        specification + "\": " + reasonRef + ". Expected format is " +
        "\"type;name;interval\", for example " +
        "\"double;radius;(0, INFINITE)\".");
}

String
ControlSpecification::getLabel() const
{
    String label(name);
    if ( label.isEmpty() ) {
        return label;
    }
    return label.substring(0, 1).toUpperCase() + label.substring(1);
}

BOOLEAN
ControlSpecification::contains(double value) const
{
    if ( Cpp98Support::isNaN(value) ) {
        return FALSE;
    }
    BOOLEAN aboveLower = lowerInclusive ? value >= lowerBound :
        value > lowerBound;
    BOOLEAN belowUpper = upperInclusive ? value <= upperBound :
        value < upperBound;
    return aboveLower && belowUpper;
}
