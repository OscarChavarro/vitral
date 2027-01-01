#include "vsdk/toolkit/mathCore/numerics/PeriodicParameter.h"

#include <cmath>

#include "java/lang/Math.h"

namespace {

/** A parameter that is not less, in absolute value, stands for infinity: the operations with it could overflow. */
constexpr double LEAST_INFINITE_PARAMETER = 1.e+100;

bool
isInfinite(const double parameter)
{
    return std::abs(parameter) >= LEAST_INFINITE_PARAMETER;
}

} // namespace

// function : getInPeriod
//          Example of some case (checked on WIN64 platform)
//          with some surface having period 2*PI = 6.2831853071795862.
//            Let firstParameter be equal to 6.1645624650899675. Then,
//          lastParameter must be equal to
//              6.1645624650899675+6.2831853071795862=12.4477477722695537.
//
//          However, real result is 12.447747772269555.
//          Therefore, new period value to adjust will be equal to
//              12.447747772269555-6.1645624650899675=6.2831853071795871.
//
//          As we can see, (6.2831853071795871 != 6.2831853071795862).
//
//          According to above said, this method should be used carefully.
//          In order to increase reliability of this method, input arguments
//          needs to be replaced with following:
//            (parameter, firstParameter, period). lastParameter parameter is excess.
double
PeriodicParameter::getInPeriod(const double parameter, const double firstParameter, const double lastParameter)
{
    if (isInfinite(parameter) || isInfinite(firstParameter) ||
        isInfinite(lastParameter)) { // In order to avoid FLT_Overflow exception
        return parameter;
    }

    const double period = lastParameter - firstParameter;

    if (period < java::Math::ulp(lastParameter)) {
        return parameter;
    }

    double numberOfPeriods = std::ceil((firstParameter - parameter) / period);
    // A positive quotient can underflow to zero, but its ceiling is at least one.
    if (parameter < firstParameter && numberOfPeriods < 1.0) {
        numberOfPeriods = 1.0;
    }
    return java::Math::max(firstParameter, parameter + period * numberOfPeriods);
}
