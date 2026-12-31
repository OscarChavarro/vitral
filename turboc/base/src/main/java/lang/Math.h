#ifndef __VITRAL_JAVA_LANG_MATH__
#define __VITRAL_JAVA_LANG_MATH__

#include <math.h>

#ifdef PI
#undef PI
#endif
#include "vsdk/toolkit/common/Cpp98Support.h"
class Math {
  public:
    static const double E;
    static const double PI;

    static double floor(double a);
    static float floor(float a);
    static double ceil(double a);
    /**
    As Java `Math.round`: the closest integer, the greater one for halfway
    cases; 0 for NaN, and the closest limit of `long` when out of range.
    */
    static long round(double a);
    static double rint(double a);
    static double log(double a);
    static float log(float a);
    static double log10(double a);
    static double sin(double a);
    static float sin(float a);
    static double cos(double a);
    static float cos(float a);
    static double tan(double a);
    static float tan(float a);
    static double acos(double a);
    static float acos(float a);
    static double asin(double a);
    static float asin(float a);
    static double atan(double a);
    /// Angle of the point (x, y): the first argument is `y`, as in Java.
    static double atan2(double y, double x);
    static double exp(double a);
    static float exp(float a);
    // NaN for (1, NaN) and (+-1, +-infinity), where the C library gives 1
    static double pow(double a, double e);
    static float pow(float a, float e);
    static double abs(double a);
    static float abs(float a);
    static int min(int a, int b);
    static int max(int a, int b);
    static long min(long a, long b);
    static long max(long a, long b);
    static float min(float a, float b);
    static float max(float a, float b);
    static double min(double a, double b);
    static double max(double a, double b);
    static float sqrt(float a);
    static double sqrt(double a);
    /**
    Emulation of `Math.hypot`: sqrt(x^2 + y^2) without intermediate overflow
    or underflow (the hypot of the C library, also in Turbo C++ 3.0 and libc
    5).
    */
    static double hypot(double x, double y);
    // C++ port note: C99 nextafter is missing in Turbo C++ 3.0 (and in some
    // libc 5 versions): the next binary64 value is found from the bytes of
    // the number (little endian, as every target of the port)
    static double nextAfter(double start, double direction);
    /**
    Size of an ulp of the argument: the distance from its magnitude to the
    next larger one. NaN for NaN and infinity for the infinities.
    */
    static double ulp(double d);
    static float ulp(float f);
    // C++ port note: C99 fma is missing in Turbo C++ 3.0 and in libc 5: the
    // exact value of the expression is evaluated with integers, and rounded
    // once
    /**
    As Java 9+ `Math.fma`: a * b + c with a single rounding, to the closest
    binary64 number (the even one for halfway cases).
    */
    static double fma(double a, double b, double c);
    /**
    As Java `Math.getExponent`: the unbiased exponent field, that is -1023
    (-127 for float) for zero and subnormal numbers, and 1024 (128) for
    infinity and NaN.
    */
    static int getExponent(double a);
    static int getExponent(float a);
    static double toRadians(double angdeg);
    static double toDegrees(double angrad);
    static double scalb(double a, int scaleFactor);
    static float scalb(float a, int scaleFactor);
};

// As Java 9+ (the reference JDK): a single multiplication by the rounded
// conversion constant, not `angdeg / 180.0 * PI` (Java 8)
inline double
Math::toRadians(double angdeg) {
    return angdeg * 0.017453292519943295;
}

inline double
Math::toDegrees(double angrad) {
    // As Java 9+: multiplication by the rounded conversion constant
    return angrad * 57.29577951308232;
}

inline double
Math::ceil(double a) {
    return ::ceil(a);
}

inline float
Math::floor(float a) {
    return ::floor(a);
}

inline double
Math::floor(double a) {
    return ::floor(a);
}

/**
As Java `Math.rint`: the closest mathematical integer, the even one for
halfway cases.
*/
inline double
Math::rint(double a) {
    double low = ::floor(a);
    double fraction = a - low;
    if ( fraction < 0.5 ) {
        return low;
    }
    if ( fraction > 0.5 ) {
        return low + 1.0;
    }
    return ::fmod(low, 2.0) == 0.0 ? low : low + 1.0;
}

inline float
Math::log(float a) {
    return ::log(a);
}

inline double
Math::log(double a) {
    return ::log(a);
}

inline double
Math::log10(double a) {
    return ::log10(a);
}

inline float
Math::sin(float a) {
    return ::sin(a);
}

inline double
Math::sin(double a) {
    return ::sin(a);
}

inline float
Math::cos(float a) {
    return ::cos(a);
}

inline double
Math::cos(double a) {
    return ::cos(a);
}

inline float
Math::tan(float a) {
    return ::tan(a);
}

inline double
Math::tan(double a) {
    return ::tan(a);
}

inline float
Math::acos(float a) {
    return ::acos(a);
}

inline double
Math::acos(double a) {
    return ::acos(a);
}

inline float
Math::asin(float a) {
    return ::asin(a);
}

inline double
Math::asin(double a) {
    return ::asin(a);
}

inline double
Math::atan(double a) {
    return ::atan(a);
}

inline double
Math::atan2(double y, double x) {
    return ::atan2(y, x);
}

inline float
Math::exp(float a) {
    return ::exp(a);
}

inline double
Math::exp(double a) {
    return ::exp(a);
}

inline float
Math::pow(float a, float e) {
    return (float)Math::pow((double)a, (double)e);
}

inline double
Math::abs(double a) {
    // Same as java.lang.Math.abs: -0.0 yields +0.0 and NaN stays NaN
    return (a <= 0.0) ? 0.0 - a : a;
}

inline float
Math::abs(float a) {
    // Same as java.lang.Math.abs: -0.0f yields +0.0f and NaN stays NaN
    return (a <= 0.0f) ? 0.0f - a : a;
}

inline int
Math::min(int a, int b) {
    return a < b ? a : b;
}

inline int
Math::max(int a, int b) {
    return a > b ? a : b;
}

inline long
Math::min(long a, long b) {
    return a < b ? a : b;
}

inline long
Math::max(long a, long b) {
    return a > b ? a : b;
}

inline float
Math::min(float a, float b) {
    // As java.lang.Math.min: NaN if any argument is NaN, and -0.0 < 0.0
    if ( a != a ) {
        return a;
    }
    if ( a == 0.0f && b == 0.0f ) {
        return Cpp98Support::signBit(a) ? a : b;
    }
    return a <= b ? a : b;
}

inline float
Math::max(float a, float b) {
    // As java.lang.Math.max: NaN if any argument is NaN, and -0.0 < 0.0
    if ( a != a ) {
        return a;
    }
    if ( a == 0.0f && b == 0.0f ) {
        return Cpp98Support::signBit(a) ? b : a;
    }
    return a >= b ? a : b;
}

inline double
Math::min(double a, double b) {
    // As java.lang.Math.min: NaN if any argument is NaN, and -0.0 < 0.0
    if ( a != a ) {
        return a;
    }
    if ( a == 0.0 && b == 0.0 ) {
        return Cpp98Support::signBit(a) ? a : b;
    }
    return a <= b ? a : b;
}

inline double
Math::max(double a, double b) {
    // As java.lang.Math.max: NaN if any argument is NaN, and -0.0 < 0.0
    if ( a != a ) {
        return a;
    }
    if ( a == 0.0 && b == 0.0 ) {
        return Cpp98Support::signBit(a) ? b : a;
    }
    return a >= b ? a : b;
}

inline float
Math::sqrt(float a) {
    return ::sqrt(a);
}

inline double
Math::sqrt(double a) {
    return ::sqrt(a);
}

inline double
Math::hypot(double x, double y) {
    return ::hypot(x, y);
}

inline double
Math::scalb(double a, int scaleFactor) {
    return ldexp(a, scaleFactor);
}

inline float
Math::scalb(float a, int scaleFactor) {
    return ldexp(a, scaleFactor);
}

#endif
