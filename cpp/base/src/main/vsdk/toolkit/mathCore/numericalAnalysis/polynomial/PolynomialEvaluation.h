#ifndef __POLYNOMIAL_EVALUATION__
#define __POLYNOMIAL_EVALUATION__

#include <cstddef>

class PolynomialEvaluation {
public:
    // Scalar types may provide a fused product and sum.
    template <class Real>
    static Real multiplyAdd(const Real& multiplicand, const Real& multiplier, const Real& addend)
    {
        return multiplicand * multiplier + addend;
    }

    // Horner evaluation with highest-order coefficient rows first.
    // Each borrowed row and the result contain at least dimension elements.
    // The result must not overwrite coefficient rows that are still needed.
    template <class Real, class CoefficientAccessor>
    static void evaluatePolynomialValue(const size_t degree, const size_t dimension, const Real& parameter,
        const CoefficientAccessor& coefficient, Real* result)
    {
        const auto& firstCoefficients = coefficient(0);
        for (size_t coordinate = 0; coordinate < dimension; ++coordinate) {
            result[coordinate] = firstCoefficients[coordinate];
        }
        for (size_t step = 1; step <= degree; ++step) {
            const auto& stepCoefficients = coefficient(step);
            for (size_t coordinate = 0; coordinate < dimension; ++coordinate) {
                result[coordinate] = multiplyAdd(result[coordinate], parameter, stepCoefficients[coordinate]);
            }
        }
    }
};

#endif
