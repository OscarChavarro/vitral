#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/_FloatingDecimal.h"
#include "vsdk/toolkit/common/Cpp98Support.h"

/**
A natural number of up to 1280 bits: enough for the numbers that the
conversion of a `double` compares (about 1140 bits).
*/
class _DecimalNatural {
  private:
    enum { CAPACITY = 80 };
    // Digits in base 65536, from the lowest one. A product of two of them
    // fits in 32 bits, the largest integer of all the compilers.
    unsigned short digits[CAPACITY];
    int length;

  public:
    _DecimalNatural() : length(0) {}

    BOOLEAN
    isZero() const
    {
        return length == 0;
    }

    BOOLEAN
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
            carry += ((unsigned long)(digits[i])) * factor;
            digits[i] = ((unsigned short)(carry & 0xffffUL));
            carry >>= 16;
        }
        if ( carry != 0 ) {
            digits[length++] = ((unsigned short)(carry));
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
            digits[i] = ((unsigned short)(remainder / divisor));
            remainder %= divisor;
        }
        trim();
        return ((unsigned int)(remainder));
    }

    void
    add(const _DecimalNatural &other)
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
            digits[i] = ((unsigned short)(carry & 0xffffUL));
            carry >>= 16;
        }
        trim();
    }

    /**
    @param other a number that is not greater than this one
    */
    void
    subtract(const _DecimalNatural &other)
    {
        long borrow = 0;
        for ( int i = 0; i < length; i++ ) {
            long digit = ((long)(digits[i])) - borrow;
            if ( i < other.length ) {
                digit -= other.digits[i];
            }
            borrow = digit < 0 ? 1 : 0;
            digits[i] = ((unsigned short)(digit + (borrow != 0 ? 0x10000L : 0L)));
        }
        trim();
    }

    int
    compareTo(const _DecimalNatural &other) const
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

static const double LOG10_OF_2 = 0.301029995663981;

/**
The decimal digits of a positive number, 0.ddd * 10^exponent.
*/
class _DecimalDigits {
  private:
    enum { CAPACITY = 24 };
    // Largest exponent of an integer that fits in a `long`
    enum { MAX_INTEGER_EXPONENT = 62 };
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
        return power <= 26 ? ((int)(floor(power * 2.321928094887362))) + 1 : power * 3;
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
    ofInteger(_DecimalNatural &integer, int insignificantDigits)
    {
        unsigned int dropped = 0;
        int i;
        for ( i = 0; i < insignificantDigits; i++ ) {
            dropped = integer.divide(10);
        }
        if ( dropped >= 5 ) {
            integer.multiplyAndAdd(1, 1);
        }
        char reversed[CAPACITY];
        count = 0;
        while ( !integer.isZero() ) {
            reversed[count++] = ((char)('0' + integer.divide(10)));
        }
        exponent = count + insignificantDigits;
        for ( i = 0; i < count; i++ ) {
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
    _DecimalDigits(double value, int precision, int minExponent)
        : count(0), exponent(0)
    {
        // value = fraction * 2^(binaryExponent + 1), and the fraction is an
        // odd mantissa over 2^mantissaBits
        int binaryExponent = 0;
        const double fraction = frexp(value, &binaryExponent);
        binaryExponent--;
        const int significantBits =
            binaryExponent < minExponent ? precision - (minExponent - binaryExponent) : precision;
        _DecimalNatural mantissa;
        int mantissaBits = 0;
        double rest = fraction;
        while ( rest != 0.0 ) {
            rest *= 256.0;
            const double digit = floor(rest);
            mantissa.multiplyAndAdd(256U, ((unsigned int)(digit)));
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
            ofInteger(mantissa, unknownBits > 1 ? ((int)(floor(unknownBits * LOG10_OF_2))) : 0);
            return;
        }

        // The value is numerator / denominator * 10^decimalExponent, and
        // halfStep / denominator is half of the distance to the next number
        // of the format
        int decimalExponent = ((int)(floor(
            (fraction * 2.0 - 1.5) * 0.289529654 + 0.176091259 + ((double)(binaryExponent)) * LOG10_OF_2)));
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

        _DecimalNatural numerator(mantissa);
        numerator.multiplyByPower(5, numeratorPower5);
        numerator.shiftLeft(numeratorPower2);
        _DecimalNatural denominator;
        denominator.multiplyAndAdd(1, 1);
        denominator.multiplyByPower(5, denominatorPower5);
        denominator.shiftLeft(denominatorPower2);
        _DecimalNatural halfStep;
        halfStep.multiplyAndAdd(1, 1);
        halfStep.multiplyByPower(5, numeratorPower5);
        halfStep.shiftLeft(halfStepPower2);
        _DecimalNatural tenDenominators(denominator);
        tenDenominators.multiplyAndAdd(10, 0);

        BOOLEAN isLow = FALSE;
        BOOLEAN isHigh = FALSE;
        BOOLEAN isFirst = TRUE;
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
                isLow = TRUE;
                isHigh = TRUE;
            }
            else {
                isLow = numerator.compareTo(halfStep) < 0;
                _DecimalNatural upper(numerator);
                upper.add(halfStep);
                const int order = upper.compareTo(tenDenominators);
                isHigh = integerBits == 0 ? order >= 0 : order > 0 && upper.bitLength() < integerBits;
            }
            if ( isFirst && digit == 0 && !isHigh ) {
                decimalExponent--;
            }
            else {
                digits[count++] = ((char)('0' + digit));
            }
            if ( isFirst && (decimalExponent < -3 || decimalExponent >= 8) ) {
                // At least two digits in the scientific notation
                isLow = FALSE;
                isHigh = FALSE;
            }
            isFirst = FALSE;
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
        out += length > 0 ? ((const char *)(part)) : "0";
    }

    int getCount() const { return count; }
    int getExponent() const { return exponent; }
};

String
_FloatingDecimal::toString(double value, int precision, int minExponent)
{
    if ( Cpp98Support::isNaN(value) ) {
        return "NaN";
    }
    // Also TRUE for -0.0
    const BOOLEAN isNegative = Cpp98Support::signBit(value);
    String out = isNegative ? "-" : "";
    const double magnitude = fabs(value);
    if ( magnitude == 0.0 ) {
        out += "0.0";
        return out;
    }
    if ( Cpp98Support::isInfinite(magnitude) ) {
        out += "Infinity";
        return out;
    }

    const _DecimalDigits digits(magnitude, precision, minExponent);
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
