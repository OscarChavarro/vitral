#include <cmath>
#include <cstdlib>
#include <cstring>

#include "java/lang/Double.h"
#include "java/lang/NumberFormatException.h"
#include "java/lang/_FloatingDecimal.h"

namespace java {

namespace {

/**
A natural number of up to 1280 bits: enough for the numbers that the
conversion of a `double` compares (about 1140 bits).
*/
class Natural {
  private:
    static const int CAPACITY = 80;
    // Digits in base 65536, from the lowest one. A product of two of them
    // fits in 32 bits, the largest integer of all the compilers.
    unsigned short digits[CAPACITY];
    int length;

  public:
    Natural() : length(0) {}

    bool
    isZero() const
    {
        return length == 0;
    }

    bool
    isOdd() const
    {
        return length > 0 && (digits[0] & 1) != 0;
    }

    /**
    Keeps the lowest bits.
    @param bits a multiple of 16
    */
    void
    truncate(int bits)
    {
        if ( length > bits / 16 ) {
            length = bits / 16;
            trim();
        }
    }

    int
    bitLength() const
    {
        int bits = length * 16;
        if ( length > 0 ) {
            for ( unsigned long top = digits[length - 1]; (top & 0x8000UL) == 0; top <<= 1 ) {
                bits--;
            }
        }
        return bits;
    }

    void
    multiplyAndAdd(unsigned int factor, unsigned int addend)
    {
        unsigned long carry = addend;
        for ( int i = 0; i < length; i++ ) {
            carry += static_cast<unsigned long>(digits[i]) * factor;
            digits[i] = static_cast<unsigned short>(carry & 0xffffUL);
            carry >>= 16;
        }
        if ( carry != 0 ) {
            digits[length++] = static_cast<unsigned short>(carry);
        }
    }

    void
    multiplyByPower(unsigned int base, int exponent)
    {
        for ( int i = 0; i < exponent; i++ ) {
            multiplyAndAdd(base, 0);
        }
    }

    void
    shiftLeft(int bits)
    {
        for ( ; bits >= 15; bits -= 15 ) {
            multiplyAndAdd(1U << 15, 0);
        }
        multiplyAndAdd(1U << bits, 0);
    }

    /**
    Divides this number.
    @return the remainder
    */
    unsigned int
    divide(unsigned int divisor)
    {
        unsigned long remainder = 0;
        for ( int i = length - 1; i >= 0; i-- ) {
            remainder = (remainder << 16) | digits[i];
            digits[i] = static_cast<unsigned short>(remainder / divisor);
            remainder %= divisor;
        }
        trim();
        return static_cast<unsigned int>(remainder);
    }

    void
    add(const Natural &other)
    {
        unsigned long carry = 0;
        for ( int i = 0; i < other.length || i < length || carry != 0; i++ ) {
            if ( i == length ) {
                digits[length++] = 0;
            }
            carry += digits[i];
            if ( i < other.length ) {
                carry += other.digits[i];
            }
            digits[i] = static_cast<unsigned short>(carry & 0xffffUL);
            carry >>= 16;
        }
        trim();
    }

    /**
    @param other a number that is not greater than this one
    */
    void
    subtract(const Natural &other)
    {
        long borrow = 0;
        for ( int i = 0; i < length; i++ ) {
            long digit = static_cast<long>(digits[i]) - borrow;
            if ( i < other.length ) {
                digit -= other.digits[i];
            }
            borrow = digit < 0 ? 1 : 0;
            digits[i] = static_cast<unsigned short>(digit + (borrow != 0 ? 0x10000L : 0L));
        }
        trim();
    }

    int
    compareTo(const Natural &other) const
    {
        if ( length != other.length ) {
            return length < other.length ? -1 : 1;
        }
        for ( int i = length - 1; i >= 0; i-- ) {
            if ( digits[i] != other.digits[i] ) {
                return digits[i] < other.digits[i] ? -1 : 1;
            }
        }
        return 0;
    }

  private:
    void
    trim()
    {
        while ( length > 0 && digits[length - 1] == 0 ) {
            length--;
        }
    }
};

/**
The decimal digits of a positive number, 0.ddd * 10^exponent.
*/
class DecimalDigits {
  private:
    static const int CAPACITY = 24;
    // Largest exponent of an integer that fits in a `long`
    static const int MAX_INTEGER_EXPONENT = 62;
    static constexpr double LOG10_OF_2 = 0.301029995663981;
    char digits[CAPACITY];
    int count;
    int exponent;

    /**
    @return bits of 5^power, as the table of the JDK: exact up to 26, and
    an upper bound for the larger ones
    */
    static int
    bitsOfPowerOf5(int power)
    {
        if ( power == 0 ) {
            return 0;
        }
        return power <= 26 ? static_cast<int>(std::floor(power * 2.321928094887362)) + 1 : power * 3;
    }

    static int
    maximum(int a, int b)
    {
        return a > b ? a : b;
    }

    void
    roundUp()
    {
        int i = count - 1;
        while ( i > 0 && digits[i] == '9' ) {
            digits[i] = '0';
            i--;
        }
        if ( digits[i] == '9' ) {
            digits[i] = '1';
            exponent++;
        }
        else {
            digits[i]++;
        }
    }

    /**
    The digits of an integer, without the ones that its format does not
    tell apart.
    */
    void
    ofInteger(Natural &integer, int insignificantDigits)
    {
        unsigned int dropped = 0;
        for ( int i = 0; i < insignificantDigits; i++ ) {
            dropped = integer.divide(10);
        }
        if ( dropped >= 5 ) {
            integer.multiplyAndAdd(1, 1);
        }
        char reversed[CAPACITY];
        count = 0;
        while ( !integer.isZero() ) {
            reversed[count++] = static_cast<char>('0' + integer.divide(10));
        }
        exponent = count + insignificantDigits;
        for ( int i = 0; i < count; i++ ) {
            digits[i] = reversed[count - 1 - i];
        }
        while ( count > 1 && digits[count - 1] == '0' ) {
            count--;
        }
    }

  public:
    /**
    @param value a positive number of a format of `precision` bits and
    exponents from `minExponent`
    */
    DecimalDigits(double value, int precision, int minExponent)
        : count(0), exponent(0)
    {
        // value = fraction * 2^(binaryExponent + 1), and the fraction is an
        // odd mantissa over 2^mantissaBits
        int binaryExponent = 0;
        const double fraction = std::frexp(value, &binaryExponent);
        binaryExponent--;
        const int significantBits =
            binaryExponent < minExponent ? precision - (minExponent - binaryExponent) : precision;
        Natural mantissa;
        int mantissaBits = 0;
        double rest = fraction;
        while ( rest != 0.0 ) {
            rest *= 256.0;
            const double digit = std::floor(rest);
            mantissa.multiplyAndAdd(256U, static_cast<unsigned int>(digit));
            rest -= digit;
            mantissaBits += 8;
        }
        while ( !mantissa.isOdd() ) {
            mantissa.divide(2);
            mantissaBits--;
        }

        const int fractionBits = maximum(0, mantissaBits - binaryExponent - 1);
        if ( fractionBits == 0 && binaryExponent <= MAX_INTEGER_EXPONENT ) {
            mantissa.shiftLeft(binaryExponent + 1 - mantissaBits);
            const int unknownBits = binaryExponent - significantBits - 1;
            ofInteger(mantissa, unknownBits > 1 ? static_cast<int>(std::floor(unknownBits * LOG10_OF_2)) : 0);
            return;
        }

        // The value is numerator / denominator * 10^decimalExponent, and
        // halfStep / denominator is half of the distance to the next number
        // of the format
        int decimalExponent = static_cast<int>(std::floor(
            (fraction * 2.0 - 1.5) * 0.289529654 + 0.176091259 + static_cast<double>(binaryExponent) * LOG10_OF_2));
        const int numeratorPower5 = maximum(0, -decimalExponent);
        const int denominatorPower5 = maximum(0, decimalExponent);
        int numeratorPower2 = numeratorPower5 + fractionBits + binaryExponent;
        int denominatorPower2 = denominatorPower5 + fractionBits;
        int halfStepPower2 = numeratorPower2 - significantBits;
        numeratorPower2 -= mantissaBits - 1;
        const int commonPower2 = numeratorPower2 < denominatorPower2 ? numeratorPower2 : denominatorPower2;
        numeratorPower2 -= commonPower2;
        denominatorPower2 -= commonPower2;
        halfStepPower2 -= commonPower2;
        if ( mantissaBits == 1 ) {
            // The number before a power of 2 is at half of the distance
            halfStepPower2--;
        }
        if ( halfStepPower2 < 0 ) {
            numeratorPower2 -= halfStepPower2;
            denominatorPower2 -= halfStepPower2;
            halfStepPower2 = 0;
        }

        // The JDK uses `int` or `long` for the numbers that fit in them, but
        // the half step and the sum may overflow in the last digit, and then
        // this gives the digit of the JDK too
        const int usedBits = maximum(mantissaBits + numeratorPower2 + bitsOfPowerOf5(numeratorPower5),
            denominatorPower2 + 1 + bitsOfPowerOf5(denominatorPower5 + 1));
        const int integerBits = usedBits < 32 ? 32 : (usedBits < 64 ? 64 : 0);

        Natural numerator(mantissa);
        numerator.multiplyByPower(5, numeratorPower5);
        numerator.shiftLeft(numeratorPower2);
        Natural denominator;
        denominator.multiplyAndAdd(1, 1);
        denominator.multiplyByPower(5, denominatorPower5);
        denominator.shiftLeft(denominatorPower2);
        Natural halfStep;
        halfStep.multiplyAndAdd(1, 1);
        halfStep.multiplyByPower(5, numeratorPower5);
        halfStep.shiftLeft(halfStepPower2);
        Natural tenDenominators(denominator);
        tenDenominators.multiplyAndAdd(10, 0);

        bool isLow = false;
        bool isHigh = false;
        bool isFirst = true;
        while ( isFirst || (!isLow && !isHigh) ) {
            int digit = 0;
            while ( numerator.compareTo(denominator) >= 0 ) {
                numerator.subtract(denominator);
                digit++;
            }
            numerator.multiplyAndAdd(10, 0);
            halfStep.multiplyAndAdd(10, 0);
            if ( integerBits != 0 ) {
                halfStep.truncate(integerBits);
            }
            if ( integerBits != 0 && (halfStep.isZero() || halfStep.bitLength() == integerBits) ) {
                // Not a positive number in Java
                isLow = true;
                isHigh = true;
            }
            else {
                isLow = numerator.compareTo(halfStep) < 0;
                Natural upper(numerator);
                upper.add(halfStep);
                const int order = upper.compareTo(tenDenominators);
                isHigh = integerBits == 0 ? order >= 0 : order > 0 && upper.bitLength() < integerBits;
            }
            if ( isFirst && digit == 0 && !isHigh ) {
                decimalExponent--;
            }
            else {
                digits[count++] = static_cast<char>('0' + digit);
            }
            if ( isFirst && (decimalExponent < -3 || decimalExponent >= 8) ) {
                // At least two digits in the scientific notation
                isLow = false;
                isHigh = false;
            }
            isFirst = false;
        }
        exponent = decimalExponent + 1;

        if ( isHigh && isLow ) {
            numerator.multiplyAndAdd(2, 0);
            const int order = numerator.compareTo(tenDenominators);
            if ( order > 0 || (order == 0 && (digits[count - 1] & 1) != 0) ) {
                roundUp();
            }
        }
        else if ( isHigh ) {
            roundUp();
        }
    }

    /// BORROW: `out`: valid during the call.
    void
    appendTo(String &out, int from, int to) const
    {
        char part[CAPACITY];
        int length = 0;
        for ( int i = from; i < to && i < count; i++ ) {
            part[length++] = digits[i];
        }
        part[length] = '\0';
        out += length > 0 ? part : "0";
    }

    int getCount() const { return count; }
    int getExponent() const { return exponent; }
};

}

/**
`strtod` also takes other texts: "inf", "nan" and their variants, and the
numbers in hexadecimal without exponent. The "NaN" of Java is not for it.
@return false for a text that is one of them, or that can not be a number
*/
/// BORROW: `textRef`: valid during the call; never deleted here.
static bool
isTextOfJava(const char *textRef)
{
    /// BORROW: place inside the text; valid in this function; never deleted here.
    const char *startRef = *textRef == '+' || *textRef == '-' ? textRef + 1 : textRef;
    if ( std::strcmp(startRef, "Infinity") == 0 ) {
        return true;
    }
    if ( startRef[0] == '0' && (startRef[1] == 'x' || startRef[1] == 'X') ) {
        return std::strpbrk(startRef, "pP") != nullptr;
    }
    return *startRef == '.' || (*startRef >= '0' && *startRef <= '9');
}

double
_FloatingDecimal::parse(const String &text, bool isFloat)
{
    if ( text.isEmpty() ) {
        throw NumberFormatException("empty String");
    }
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *startRef = text.c_str();
    if ( static_cast<unsigned char>(startRef[0]) <= ' ' ||
         static_cast<unsigned char>(startRef[std::strlen(startRef) - 1]) <= ' ' ) {
        return parse(text.trim(), isFloat);
    }
    if ( std::strcmp(*startRef == '+' || *startRef == '-' ? startRef + 1 : startRef, "NaN") == 0 ) {
        // It has no sign
        return Double::NaN;
    }
    if ( isTextOfJava(startRef) ) {
        /// BORROW: place inside the parsed text; valid in this function; never deleted here.
        char *endRef = nullptr;
        const double value = isFloat ?
            static_cast<double>(std::strtof(startRef, &endRef)) : std::strtod(startRef, &endRef);
        // Java accepts an optional float/double suffix
        if ( endRef != startRef && *endRef != '\0' && std::strchr("dDfF", *endRef) != nullptr ) {
            endRef++;
        }
        if ( endRef != startRef && *endRef == '\0' ) {
            return value;
        }
    }
    throw NumberFormatException(String("For input string: \"") + text + "\"");
}

String
_FloatingDecimal::toString(double value, int precision, int minExponent)
{
    if ( value != value ) {
        return "NaN";
    }
    // Also true for -0.0
    const bool isNegative = value < 0.0 || (value == 0.0 && std::signbit(value));
    String out = isNegative ? "-" : "";
    const double magnitude = std::fabs(value);
    if ( magnitude == 0.0 ) {
        out += "0.0";
        return out;
    }
    if ( std::isinf(magnitude) ) {
        out += "Infinity";
        return out;
    }

    const DecimalDigits digits(magnitude, precision, minExponent);
    const int exponent = digits.getExponent();
    if ( exponent > 0 && exponent < 8 ) {
        digits.appendTo(out, 0, exponent);
        for ( int i = digits.getCount(); i < exponent; i++ ) {
            out += "0";
        }
        out += ".";
        digits.appendTo(out, exponent, digits.getCount());
    }
    else if ( exponent <= 0 && exponent > -3 ) {
        out += "0.";
        for ( int i = exponent; i < 0; i++ ) {
            out += "0";
        }
        digits.appendTo(out, 0, digits.getCount());
    }
    else {
        digits.appendTo(out, 0, 1);
        out += ".";
        digits.appendTo(out, 1, digits.getCount());
        out += "E";
        out += String::valueOf(exponent - 1);
    }
    return out;
}

}
