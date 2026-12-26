#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/StringBuilder.h"
#include "java/text/DecimalFormat.h"

/**
The digits of a number, `0.digits * 10^exponent`, from the text that
`Double.toString` gives.
*/
static void
splitDigits(double magnitude, String &digits, int &exponent) {
    const String text = Double::toString(magnitude);
    const int exponentAt = text.indexOf('E');
    const String mantissa = exponentAt < 0 ? text : text.substring(0, exponentAt);
    exponent = exponentAt < 0 ? 0 : atoi(text.substring(exponentAt + 1).c_str());
    const int point = mantissa.indexOf('.');
    exponent += point;
    String all = mantissa.substring(0, point) + mantissa.substring(point + 1);
    int start = 0;
    while ( start < all.length() && all.charAt(start) == '0' ) {
        start++;
        exponent--;
    }
    int end = all.length();
    while ( end > start && all.charAt(end - 1) == '0' ) {
        end--;
    }
    digits = all.substring(start, end);
    if ( digits.isEmpty() ) {
        exponent = 0;
    }
}

static String
zeros(int count) {
    StringBuilder text;
    for ( int i = 0; i < count; i++ ) {
        text.append('0');
    }
    return text.toString();
}

DecimalFormat::DecimalFormat() :
    minimumIntegerDigits(0), minimumFractionDigits(0), maximumFractionDigits(0), groupingSize(0),
    decimalSeparatorAlwaysShown(FALSE)
{
    applyPattern("#,##0.###");
}

DecimalFormat::DecimalFormat(const String &pattern) :
    minimumIntegerDigits(0), minimumFractionDigits(0), maximumFractionDigits(0), groupingSize(0),
    decimalSeparatorAlwaysShown(FALSE)
{
    applyPattern(pattern);
}

void
DecimalFormat::throwMalformed(const String &pattern) {
    throw IllegalArgumentException(String("Malformed pattern \"") + pattern + "\"");
}

void
DecimalFormat::applyPattern(const String &pattern) {
    if ( pattern.isEmpty() ) {
        // As Java: all the digits, in groups of three
        groupingSize = 3;
        maximumFractionDigits = 0x7FFF;
        return;
    }
    int leftCount = 0;
    int zeroCount = 0;
    int rightCount = 0;
    int point = -1;
    int grouping = -1;
    for ( int i = 0; i < pattern.length(); i++ ) {
        const char symbol = pattern.charAt(i);
        if ( symbol == '#' ) {
            if ( zeroCount > 0 ) {
                rightCount++;
            }
            else {
                leftCount++;
            }
            if ( grouping >= 0 && point < 0 ) {
                grouping++;
            }
        }
        else if ( symbol == '0' ) {
            if ( rightCount > 0 ) {
                throw IllegalArgumentException(String("Unexpected '0' in pattern \"") + pattern + "\"");
            }
            zeroCount++;
            if ( grouping >= 0 && point < 0 ) {
                grouping++;
            }
        }
        else if ( symbol == ',' && point < 0 ) {
            grouping = 0;
        }
        else if ( symbol == '.' && point < 0 ) {
            point = leftCount + zeroCount + rightCount;
        }
        else if ( symbol == ',' ) {
            throwMalformed(pattern);
        }
        else if ( symbol == '.' ) {
            throw IllegalArgumentException(
                String("Multiple decimal separators in pattern \"") + pattern + "\"");
        }
        else {
            throw IllegalArgumentException(String("Unsupported DecimalFormat pattern: ") + pattern);
        }
    }

    if ( zeroCount == 0 && leftCount > 0 && point >= 0 ) {
        // Without zeros, as "#.##": the digit before the point is taken for
        // one, or the first one after it
        int first = point;
        if ( first == 0 ) {
            first++;
        }
        rightCount = leftCount - first;
        leftCount = first - 1;
        zeroCount = 1;
    }
    if ( (point < 0 && rightCount > 0) ||
         (point >= 0 && (point < leftCount || point > leftCount + zeroCount)) || grouping == 0 ) {
        throwMalformed(pattern);
    }
    const int total = leftCount + zeroCount + rightCount;
    const int effectivePoint = point >= 0 ? point : total;
    minimumIntegerDigits = effectivePoint - leftCount;
    maximumFractionDigits = point >= 0 ? total - point : 0;
    minimumFractionDigits = point >= 0 ? leftCount + zeroCount - point : 0;
    if ( minimumFractionDigits < 0 ) {
        minimumFractionDigits = 0;
    }
    groupingSize = grouping > 0 ? grouping : 0;
    decimalSeparatorAlwaysShown = point == 0 || point == total;
}

void
DecimalFormat::write(BOOLEAN isNegative, const String &integerDigits, const String &fractionDigits,
    StringBuffer &out, FieldPosition *positionRef) const
{
    int start = 0;
    while ( start < integerDigits.length() && integerDigits.charAt(start) == '0' ) {
        start++;
    }
    int end = fractionDigits.length();
    while ( end > minimumFractionDigits && fractionDigits.charAt(end - 1) == '0' ) {
        end--;
    }
    String whole = integerDigits.substring(start);
    if ( whole.length() < minimumIntegerDigits ) {
        whole = zeros(minimumIntegerDigits - whole.length()) + whole;
    }
    if ( whole.isEmpty() && end == 0 ) {
        whole = "0";
    }

    StringBuilder text;
    if ( isNegative ) {
        text.append('-');
    }
    const int integerBegin = text.length();
    for ( int i = 0; i < whole.length(); i++ ) {
        if ( i > 0 && groupingSize > 0 && (whole.length() - i) % groupingSize == 0 ) {
            text.append(',');
        }
        text.append(whole.charAt(i));
    }
    const int integerEnd = text.length();
    if ( decimalSeparatorAlwaysShown || end > 0 ) {
        text.append('.');
    }
    const int fractionBegin = text.length();
    text.append(fractionDigits.substring(0, end));
    const int fractionEnd = text.length();

    const int before = out.length();
    out.append(text.toString());
    if ( positionRef != NULL && positionRef->getField() == INTEGER_FIELD ) {
        positionRef->setBeginIndex(before + integerBegin);
        positionRef->setEndIndex(before + integerEnd);
    }
    else if ( positionRef != NULL && positionRef->getField() == FRACTION_FIELD ) {
        positionRef->setBeginIndex(before + fractionBegin);
        positionRef->setEndIndex(before + fractionEnd);
    }
}

StringBuffer &
DecimalFormat::format(double value, StringBuffer &out, FieldPosition &position) const {
    position.setBeginIndex(0);
    position.setEndIndex(0);
    if ( value != value ) {
        const int begin = out.length();
        out.append("NaN");
        if ( position.getField() == INTEGER_FIELD ) {
            position.setBeginIndex(begin);
            position.setEndIndex(begin + 3);
        }
        return out;
    }
    const BOOLEAN isNegative = value < 0.0 || (value == 0.0 && 1.0 / value < 0.0);
    const double magnitude = isNegative ? -value : value;
    if ( magnitude > Double::MAX_VALUE ) {
        const int begin = out.length() + (isNegative ? 1 : 0);
        out.append(isNegative ? "-\xE2\x88\x9E" : "\xE2\x88\x9E");
        if ( position.getField() == INTEGER_FIELD ) {
            position.setBeginIndex(begin);
            position.setEndIndex(out.length());
        }
        return out;
    }

    String digits;
    int exponent = 0;
    splitDigits(magnitude, digits, exponent);
    String integerDigits;
    String fractionDigits;
    if ( digits.length() - exponent > maximumFractionDigits ) {
        // The digits of `Double.toString` are too many. They are rounded as
        // the exact number, which `printf` does, and not as that text
        /// OWN: deleted in this block.
        char *text = new char[((size_t)(maximumFractionDigits)) + 400];
        snprintf(text, ((size_t)(maximumFractionDigits)) + 400, "%.*f", maximumFractionDigits,
            magnitude);
        const size_t point = strspn(text, "0123456789");
        if ( text[point] != '\0' ) {
            fractionDigits = text + point + 1;
        }
        text[point] = '\0';
        integerDigits = text;
        delete[] text;
    }
    else if ( exponent <= 0 ) {
        fractionDigits = digits.isEmpty() ? digits : zeros(-exponent) + digits;
    }
    else if ( exponent >= digits.length() ) {
        integerDigits = digits + zeros(exponent - digits.length());
    }
    else {
        integerDigits = digits.substring(0, exponent);
        fractionDigits = digits.substring(exponent);
    }
    if ( fractionDigits.length() < minimumFractionDigits ) {
        fractionDigits += zeros(minimumFractionDigits - fractionDigits.length());
    }
    write(isNegative, integerDigits, fractionDigits, out, &position);
    return out;
}

StringBuffer &
DecimalFormat::format(long value, StringBuffer &out, FieldPosition &position) const {
    position.setBeginIndex(0);
    position.setEndIndex(0);
    const String text = String::valueOf(value);
    write(value < 0, value < 0 ? text.substring(1) : text, zeros(minimumFractionDigits), out, &position);
    return out;
}

#ifdef VSDK_HAS_LONG_LONG
StringBuffer &
DecimalFormat::format(long long value, StringBuffer &out, FieldPosition &position) const {
    position.setBeginIndex(0);
    position.setEndIndex(0);
    const String text = String::valueOf(value);
    write(value < 0, value < 0 ? text.substring(1) : text, zeros(minimumFractionDigits), out, &position);
    return out;
}
#endif

String
DecimalFormat::format(double value) const {
    StringBuffer out;
    FieldPosition position(0);
    return format(value, out, position).toString();
}

String
DecimalFormat::format(long value) const {
    StringBuffer out;
    FieldPosition position(0);
    return format(value, out, position).toString();
}

#ifdef VSDK_HAS_LONG_LONG
String
DecimalFormat::format(long long value) const {
    StringBuffer out;
    FieldPosition position(0);
    return format(value, out, position).toString();
}
#endif
