#include <time.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/StringBuilder.h"
#include "java/text/ParseException.h"
#include "java/text/SimpleDateFormat.h"

static const int NUMBER_OF_MONTHS = 12;

/// BORROW: string constants; never deleted.
static const char *const MONTHS[NUMBER_OF_MONTHS] = {
    "January", "February", "March", "April", "May", "June", "July", "August", "September", "October",
    "November", "December"
};

static void
appendNumber(StringBuilder &out, long value, int width) {
    const String digits = String::valueOf(value);
    for ( int i = digits.length(); i < width; i++ ) {
        out.append('0');
    }
    out.append(digits);
}

/**
@return the same instant without milliseconds, and them, which are never
negative
*/
static time_t
splitMillis(long long time, int &millis) {
    long long seconds = time / 1000;
    long long rest = time % 1000;
    if ( rest < 0 ) {
        rest += 1000;
        seconds--;
    }
    millis = ((int)(rest));
    return ((time_t)(seconds));
}

/**
@return the seconds from the start of 1970 to a date without time zone, of the
Gregorian calendar; the fields can be out of their ranges
*/
static long long
countSeconds(const struct tm &fields) {
    long long year = fields.tm_year + 1900LL;
    long long month = fields.tm_mon;
    year += month / 12;
    month %= 12;
    if ( month < 0 ) {
        month += 12;
        year--;
    }
    // Years that start in March: the day of the leap years is the last one
    month = (month + 10) % 12;
    if ( month >= 10 ) {
        year--;
    }
    const long long century = (year >= 0 ? year : year - 399) / 400;
    const long long yearOfCentury = year - century * 400;
    const long long dayOfYear = (153 * month + 2) / 5 + fields.tm_mday - 1;
    const long long days = century * 146097 + yearOfCentury * 365 + yearOfCentury / 4 - yearOfCentury / 100 +
        dayOfYear - 719468;
    return ((days * 24 + fields.tm_hour) * 60 + fields.tm_min) * 60 + fields.tm_sec;
}

/**
@return the seconds that the local time is ahead of UTC at an instant
*/
static long long
offsetAt(long long seconds) {
    const time_t instant = ((time_t)(seconds));
    struct tm fields;
    fields = *localtime(&instant);
    return countSeconds(fields) - seconds;
}

/**
@return the instant of a local time, as Java chooses it when the clocks change:
the second one of a time that happened twice, and one hour later for a time
that did not exist. `mktime` does not tell these cases in all the time zones
*/
static time_t
toInstant(const struct tm &local) {
    const long long day = 24 * 60 * 60;
    const long long wanted = countSeconds(local);
    const long long before = offsetAt(wanted - day);
    const long long after = offsetAt(wanted + day);
    const long long second = wanted - after;
    if ( offsetAt(second) == after ) {
        return ((time_t)(second));
    }
    return ((time_t)(wanted - before));
}

/**
@return the first instant of the hundred years where the years of two digits
are: 80 years ago
*/
/// BORROW: `fieldsRef`: receives its parts; valid during the call; never deleted here.
static time_t
findCenturyStart(struct tm *fieldsRef) {
    int millis = 0;
    const time_t now = splitMillis(Date().getTime(), millis);
    *fieldsRef = *localtime(&now);
    fieldsRef->tm_year -= 80;
    return toInstant(*fieldsRef);
}

static BOOLEAN
isDigit(char symbol) {
    return symbol >= '0' && symbol <= '9';
}

/**
@return the number of the month whose name, or its first three letters, is at
`offset`, or -1; `length` is the one of the text found
*/
static int
findMonth(const String &text, int offset, int &length) {
    const String rest = text.substring(offset).toLowerCase();
    int found = -1;
    length = 0;
    for ( int i = 0; i < NUMBER_OF_MONTHS; i++ ) {
        const String name = String(MONTHS[i]).toLowerCase();
        const String shortName = name.substring(0, 3);
        if ( rest.startsWith(name.c_str()) && name.length() > length ) {
            found = i;
            length = name.length();
        }
        else if ( rest.startsWith(shortName.c_str()) && shortName.length() > length ) {
            found = i;
            length = shortName.length();
        }
    }
    return found;
}

SimpleDateFormat::SimpleDateFormat(const String &pattern) : pattern(pattern) {
    checkPattern(pattern);
}

BOOLEAN
SimpleDateFormat::isLetter(char symbol) {
    return (symbol >= 'a' && symbol <= 'z') || (symbol >= 'A' && symbol <= 'Z');
}

void
SimpleDateFormat::checkPattern(const String &pattern) {
    const String known("yMdHmsS");
    const String missing("GYLwWDFEuakKhzZX");
    BOOLEAN isQuoted = FALSE;
    for ( int i = 0; i < pattern.length(); i++ ) {
        const char symbol = pattern.charAt(i);
        if ( symbol == '\'' ) {
            isQuoted = !isQuoted;
        }
        else if ( !isQuoted && isLetter(symbol) && known.indexOf(symbol) < 0 ) {
            String message(missing.indexOf(symbol) < 0 ? "Illegal pattern character '" :
                "Unsupported pattern character '");
            message += pattern.substring(i, i + 1);
            message += "'";
            throw IllegalArgumentException(message);
        }
    }
    if ( isQuoted ) {
        throw IllegalArgumentException("Unterminated quote");
    }
}

/**
@return how many times the letter at `offset` of the pattern is there
*/
int
SimpleDateFormat::countRepetitions(int offset) const {
    int count = 1;
    while ( pattern.charAt(offset + count) == pattern.charAt(offset) ) {
        count++;
    }
    return count;
}

String
SimpleDateFormat::format(const Date &date) const {
    int millis = 0;
    const time_t seconds = splitMillis(date.getTime(), millis);
    struct tm fields;
    fields = *localtime(&seconds);

    StringBuilder out;
    BOOLEAN isQuoted = FALSE;
    int i = 0;
    while ( i < pattern.length() ) {
        const char symbol = pattern.charAt(i);
        if ( symbol == '\'' ) {
            if ( pattern.charAt(i + 1) == '\'' ) {
                out.append('\'');
                i++;
            }
            else {
                isQuoted = !isQuoted;
            }
            i++;
            continue;
        }
        if ( isQuoted || !isLetter(symbol) ) {
            out.append(symbol);
            i++;
            continue;
        }
        const int count = countRepetitions(i);
        i += count;
        const long year = fields.tm_year + 1900L;
        switch ( symbol ) {
          case 'y':
            appendNumber(out, count == 2 ? year % 100 : year, count);
            break;
          case 'M':
            if ( count >= 3 ) {
                const String name(MONTHS[fields.tm_mon]);
                out.append(count == 3 ? name.substring(0, 3) : name);
            }
            else {
                appendNumber(out, fields.tm_mon + 1, count);
            }
            break;
          case 'd':
            appendNumber(out, fields.tm_mday, count);
            break;
          case 'H':
            appendNumber(out, fields.tm_hour, count);
            break;
          case 'm':
            appendNumber(out, fields.tm_min, count);
            break;
          case 's':
            appendNumber(out, fields.tm_sec, count);
            break;
          default:
            appendNumber(out, millis, count);
            break;
        }
    }
    return out.toString();
}

Date
SimpleDateFormat::parse(const String &text) const {
    long year = 1970;
    long month = 0;
    long day = 1;
    long hour = 0;
    long minute = 0;
    long second = 0;
    long millis = 0;

    struct tm centuryFields;
    const time_t centuryStart = findCenturyStart(&centuryFields);
    BOOLEAN isAmbiguousYear = FALSE;

    int errorAt = -1;
    int at = 0;
    BOOLEAN isQuoted = FALSE;
    int i = 0;
    while ( i < pattern.length() && errorAt < 0 ) {
        const char symbol = pattern.charAt(i);
        if ( isQuoted || !isLetter(symbol) ) {
            BOOLEAN isLiteral = TRUE;
            if ( symbol == '\'' ) {
                isLiteral = pattern.charAt(i + 1) == '\'';
                if ( isLiteral ) {
                    i++;
                }
                else {
                    isQuoted = !isQuoted;
                }
            }
            i++;
            if ( isLiteral ) {
                if ( at >= text.length() || text.charAt(at) != symbol ) {
                    errorAt = at;
                }
                at++;
            }
            continue;
        }

        const int count = countRepetitions(i);
        i += count;
        // The blanks count as part of the field
        const int fieldStart = at;
        while ( at < text.length() && (text.charAt(at) == ' ' || text.charAt(at) == '\t') ) {
            at++;
        }
        if ( at >= text.length() ) {
            errorAt = fieldStart;
            continue;
        }
        if ( symbol == 'M' && count >= 3 ) {
            int length = 0;
            month = findMonth(text, fieldStart, length);
            if ( month < 0 ) {
                errorAt = at;
            }
            at = fieldStart + length;
            continue;
        }

        // Next to another number, this one has only the places of the pattern
        const BOOLEAN isLimited = isLetter(pattern.charAt(i)) &&
            !(pattern.charAt(i) == 'M' && countRepetitions(i) >= 3);
        const int end = isLimited ? fieldStart + count : text.length();
        const int start = at;
        const BOOLEAN isNegative = text.charAt(at) == '-';
        if ( isNegative ) {
            at++;
        }
        const int firstDigit = at;
        long value = 0;
        while ( at < end && isDigit(text.charAt(at)) ) {
            value = value * 10 + (text.charAt(at) - '0');
            at++;
        }
        const int digits = at - firstDigit;
        if ( digits <= 0 || end > text.length() ) {
            errorAt = start;
            continue;
        }
        if ( isNegative ) {
            value = -value;
        }
        switch ( symbol ) {
          case 'y':
            year = value;
            if ( count <= 2 && digits == 2 && !isNegative ) {
                const long first = centuryFields.tm_year + 1900L;
                year = first - first % 100 + value + (value < first % 100 ? 100 : 0);
                isAmbiguousYear = value == first % 100;
            }
            break;
          case 'M':
            month = value - 1;
            break;
          case 'd':
            day = value;
            break;
          case 'H':
            hour = value;
            break;
          case 'm':
            minute = value;
            break;
          case 's':
            second = value;
            break;
          default:
            millis = value;
            break;
        }
    }
    if ( errorAt >= 0 ) {
        throw ParseException(String("Unparseable date: \"") + text + "\"", errorAt);
    }

    struct tm fields = tm();
    fields.tm_year = ((int)(year - 1900));
    fields.tm_mon = ((int)(month));
    fields.tm_mday = ((int)(day));
    fields.tm_hour = ((int)(hour));
    fields.tm_min = ((int)(minute));
    fields.tm_sec = ((int)(second));
    time_t seconds = toInstant(fields);
    if ( isAmbiguousYear && seconds < centuryStart ) {
        fields.tm_year += 100;
        seconds = toInstant(fields);
    }
    return Date(((long long)(seconds)) * 1000 + millis);
}
