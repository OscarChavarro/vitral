#ifndef INTERVAL_ARITHMETIC_GLSL
#define INTERVAL_ARITHMETIC_GLSL

#include "common/real.glsl"

// Intervals of numbers, as `FloatingInterval`: x is the lower limit and y the
// upper one. GLSL can not choose the rounding: each result is widened by more
// than the rounding of its operation, so it contains the exact one.

#ifdef DOUBLE_PRECISION
const real INTERVAL_TINY = 1.0e-300LF;
#else
const real INTERVAL_TINY = 1.0e-37;
#endif

struct IntervalVector {
    rvec2 x;
    rvec2 y;
    rvec2 z;
};

rvec2 widenInterval(real low, real high)
{
    const real margin = real(2.0) * REAL_EPSILON;
    precise rvec2 result = rvec2(low - (abs(low) * margin + INTERVAL_TINY), high + (abs(high) * margin + INTERVAL_TINY));
    return result;
}

rvec2 addIntervals(rvec2 a, rvec2 b)
{
    precise rvec2 sum = a + b;
    return widenInterval(sum.x, sum.y);
}

rvec2 addToInterval(rvec2 a, real b)
{
    return addIntervals(a, rvec2(b));
}

rvec2 multiplyIntervals(rvec2 a, rvec2 b)
{
    precise rvec4 products = rvec4(a.x * b.x, a.x * b.y, a.y * b.x, a.y * b.y);
    return widenInterval(min(min(products.x, products.y), min(products.z, products.w)),
        max(max(products.x, products.y), max(products.z, products.w)));
}

rvec2 scaleInterval(rvec2 a, real factor)
{
    precise rvec2 products = a * factor;
    return widenInterval(min(products.x, products.y), max(products.x, products.y));
}

rvec2 squareInterval(rvec2 a)
{
    precise rvec2 squares = a * a;
    real low = a.x <= real(0) && a.y >= real(0) ? real(0) : min(squares.x, squares.y);
    rvec2 wide = widenInterval(low, max(squares.x, squares.y));
    return rvec2(max(real(0), wide.x), wide.y);
}

// False too when a limit is not a number
bool excludesZero(rvec2 a)
{
    return a.x > real(0) || a.y < real(0);
}

#endif
