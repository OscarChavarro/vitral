#include <climits>
#include <cstdint>
#include <cstdlib>

#include "vsdk/toolkit/numericalAnalysis/fixedPointArithmetic/FixedPoint.h"

fixed_t FixedPoint::fixedMul(fixed_t a, fixed_t b)
{
    return ((int64_t)a * (int64_t)b) >> FRACBITS;
}

fixed_t FixedPoint::fixedDiv(fixed_t a, fixed_t b)
{
    if ((abs(a) >> 14) >= abs(b))
    {
        return (a ^ b) < 0 ? INT_MIN : INT_MAX;
    }
    else
    {
        int64_t result;

        result = ((int64_t)a << FRACBITS) / b;

        return (fixed_t)result;
    }
}
