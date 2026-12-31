#ifndef __JAVA_FLOATING_DECIMAL__
#define __JAVA_FLOATING_DECIMAL__

#include "java/lang/String.h"

namespace java {

/**
The texts of `Double.toString` and `Float.toString`, and the numbers of
`Double.parseDouble` and `Float.parseFloat` (internal to them, as
`jdk.internal.math.FloatingDecimal` in the JDK 17), digit by digit the ones of
the JDK 17. They are not always the shortest ones: 2.0E23 is written as
1.9999999999999998E23 (the JDK 19 changed it).
*/
class _FloatingDecimal {
  public:
    /// Bits of the mantissa of a `double`, and exponent of its smallest normal number
    static const int DOUBLE_PRECISION = 53;
    static const int DOUBLE_MIN_EXPONENT = -1022;
    /// Bits of the mantissa of a `float`, and exponent of its smallest normal number
    static const int FLOAT_PRECISION = 24;
    static const int FLOAT_MIN_EXPONENT = -126;

    /**
    @param value number of a format of `precision` bits and exponents from
    `minExponent`
    */
    static String
    toString(double value, int precision, int minExponent);

    /**
    The number of a text, rounded once to its format; the characters up to
    the space around it are ignored, as in `String.trim`.
    @param isFloat true for a `float`, false for a `double`
    @throws NumberFormatException if the text is not a number for Java
    */
    static double
    parse(const String &text, bool isFloat);
};

}

#endif
