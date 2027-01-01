#ifndef __POLYNOMIAL_EVALUATION__
#define __POLYNOMIAL_EVALUATION__

#include <stddef.h>

class PolynomialEvaluation {
public:
    static double multiplyAdd(const double multiplicand, const double multiplier, const double addend)
    {
        return multiplicand * multiplier + addend;
    }

    // Horner evaluation with highest-order coefficient rows first.
    // The coefficients of the highest order start at highestCoefficients, and the ones of each lower
    // order are dimension elements before. The result contains at least dimension elements.
    // The result must not overwrite coefficient rows that are still needed.
    /// BORROW: `highestCoefficients`, `result`: valid during the call; never deleted here.
    static void evaluatePolynomialValue(const size_t degree, const size_t dimension, const double parameter,
        const double* highestCoefficients, double* result)
    {
        size_t coordinate;
        for (coordinate = 0; coordinate < dimension; ++coordinate) {
            result[coordinate] = highestCoefficients[coordinate];
        }
        const double* stepCoefficients = highestCoefficients;
        for (size_t step = 1; step <= degree; ++step) {
            stepCoefficients -= dimension;
            for (coordinate = 0; coordinate < dimension; ++coordinate) {
                result[coordinate] = multiplyAdd(result[coordinate], parameter, stepCoefficients[coordinate]);
            }
        }
    }
};

#endif
