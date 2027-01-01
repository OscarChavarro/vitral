#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialAlgorithms.h"

#include <gtest/gtest.h>

TEST(PolynomialEvaluationTest, BinomialCoefficientsAreTheTriangleOfPascal)
{
    const int maximumDegree = PolynomialAlgorithms::MAXIMUM_DEGREE;
    for (int total = 0; total <= maximumDegree; total++) {
        EXPECT_EQ(PolynomialAlgorithms::getBinomialCoefficient(total, 0), 1.0);
        EXPECT_EQ(PolynomialAlgorithms::getBinomialCoefficient(total, total), 1.0);
        for (int chosen = 1; chosen < total; chosen++) {
            EXPECT_EQ(PolynomialAlgorithms::getBinomialCoefficient(total, chosen),
                PolynomialAlgorithms::getBinomialCoefficient(total - 1, chosen - 1) +
                    PolynomialAlgorithms::getBinomialCoefficient(total - 1, chosen))
                << "C(" << total << ", " << chosen << ")";
        }
    }
}

// The evaluation has a version for each number of dimensions up to 15, and a general one
TEST(PolynomialEvaluationTest, EveryNumberOfDimensionsGivesTheSameValues)
{
    const int degree = 3;
    const double parameter = 0.75;
    for (int dimension = 1; dimension <= 40; dimension++) {
        double coefficients[4 * 40];
        for (int index = 0; index < 4 * dimension; index++) {
            coefficients[index] = (index * 7 + 3) % 11 - 5;
        }
        double results[3 * 40];
        PolynomialAlgorithms::evaluatePolynomial(parameter, 2, degree, dimension, coefficients[0], results[0]);
        double firstResults[2 * 40];
        PolynomialAlgorithms::evaluatePolynomial(parameter, 1, degree, dimension, coefficients[0], firstResults[0]);
        double values[40];
        PolynomialAlgorithms::evaluatePolynomialWithoutDerivatives(
            parameter, degree, dimension, degree * dimension, coefficients[0], values[0]);
        for (int component = 0; component < dimension; component++) {
            const double* coefficient = coefficients + component;
            const double value = ((coefficient[3 * dimension] * parameter + coefficient[2 * dimension]) * parameter +
                                     coefficient[dimension]) *
                    parameter +
                coefficient[0];
            const double firstDerivative =
                (3.0 * coefficient[3 * dimension] * parameter + 2.0 * coefficient[2 * dimension]) * parameter +
                coefficient[dimension];
            const double secondDerivative =
                6.0 * coefficient[3 * dimension] * parameter + 2.0 * coefficient[2 * dimension];
            EXPECT_EQ(values[component], value);
            EXPECT_EQ(firstResults[component], value);
            EXPECT_EQ(firstResults[dimension + component], firstDerivative);
            EXPECT_EQ(results[component], value);
            EXPECT_EQ(results[dimension + component], firstDerivative);
            EXPECT_EQ(results[2 * dimension + component], secondDerivative);
        }
    }
}
