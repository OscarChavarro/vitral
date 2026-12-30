#include <cmath>
#include <vector>
#include <gtest/gtest.h>
#include "java/util/Random.h"
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialSolver.h"

static const double SOLVER_EPSILON = 1.0e-10;

static int solvePolynomial(int order, const double *coefficients, double *roots) {
    const PolynomialSolver solver(order, coefficients);
    return solver.solve(roots, 0.0, SOLVER_EPSILON);
}

// The only visible root used to be reported as the middle of the search interval
TEST(PolynomialSolverTest, SingleVisibleRootIsNotTheMiddleOfTheInterval) {
    // 1. Arrange
    const double coefficients[] = {1, -9, -9, -9};
    double roots[PolynomialSolver::MAX_ORDER];

    // Action
    const int count = solvePolynomial(3, coefficients, roots);

    // Assert
    ASSERT_EQ(count, 1);
    const double x = roots[0];
    EXPECT_GT(x, 9.0);
    EXPECT_LT(x, 11.0);
    EXPECT_NEAR(((x - 9) * x - 9) * x - 9, 0.0, 1.0e-6);
}

// A cubic polynomial of negative constant term and positive leading one has
// an odd number of positive roots, all of them under the bound of Cauchy
TEST(PolynomialSolverTest, RootsOfSmallIntegerCubicsAnnulThem) {
    int a;
    int b;
    int c;
    int i;

    for ( a = -5; a <= 5; a++ ) {
        for ( b = -5; b <= 5; b++ ) {
            for ( c = 1; c <= 5; c++ ) {
                // 1. Arrange
                double coefficients[4];
                coefficients[0] = 1;
                coefficients[1] = a;
                coefficients[2] = b;
                coefficients[3] = -c;
                double roots[PolynomialSolver::MAX_ORDER];

                // Action
                const int count = solvePolynomial(3, coefficients, roots);

                // Assert
                EXPECT_GT(count, 0);
                for ( i = 0; i < count; i++ ) {
                    const double x = roots[i];
                    EXPECT_GE(x, 0.0);
                    EXPECT_LE(x, 6.0);
                    EXPECT_NEAR(((x + a) * x + b) * x - c, 0.0, 1.0e-5);
                }
            }
        }
    }
}

// When the degree falls two or more steps between two terms of the Sturm
// sequence, the sign of the remainder has to be kept
TEST(PolynomialSolverTest, QuarticsWithoutInnerTermsHaveOnePositiveRoot) {
    // 1. Arrange
    const double huge[] = {1, 0, 0, 1.0e12, -1.0e12};
    const double large[] = {1, 0, 0, 1.0e3, -1.0e3};
    const double small[] = {1, 0, 0, -1, -1};
    double hugeRoots[PolynomialSolver::MAX_ORDER];
    double largeRoots[PolynomialSolver::MAX_ORDER];
    double smallRoots[PolynomialSolver::MAX_ORDER];

    // Action
    const int hugeCount = solvePolynomial(4, huge, hugeRoots);
    const int largeCount = solvePolynomial(4, large, largeRoots);
    const int smallCount = solvePolynomial(4, small, smallRoots);

    // Assert
    ASSERT_EQ(hugeCount, 1);
    ASSERT_EQ(largeCount, 1);
    ASSERT_EQ(smallCount, 1);
    EXPECT_NEAR(hugeRoots[0], 1.0, 1.0e-7);
    EXPECT_NEAR(largeRoots[0], 0.9990039781390381, 1.0e-7);
    EXPECT_NEAR(smallRoots[0], 1.2207440846057596, 1.0e-7);
}

const double TOLERANCE = 1.0e-7;

/**
Coefficients, from the highest power, of scale * (x - roots[0]) ...
*/
static std::vector<double> polynomial(double scale, const std::vector<double> &roots)
{
    std::vector<double> product(1, scale);
    for ( const double root : roots ) {
        std::vector<double> next(product.size() + 1, 0.0);
        for ( size_t i = 0; i < product.size(); i++ ) {
            next[i] += product[i];
            next[i + 1] -= root * product[i];
        }
        product = next;
    }
    return product;
}

static std::vector<double> solve(const std::vector<double> &coefficients, double minimum, double epsilon)
{
    double roots[PolynomialSolver::MAX_ORDER] = {};
    const PolynomialSolver solver =
        PolynomialSolver((int)coefficients.size() - 1, coefficients.data());
    const int count = solver.solve(roots, minimum, epsilon);
    return std::vector<double>(roots, roots + count);
}

TEST(PolynomialSolverTest, given_separatedPositiveRoots_when_solved_then_allAreFoundInIncreasingOrder) {
    for ( const int order : {2, 3, 4, 5, 6, 7} ) {
        // 1. Arrange
        java::Random random(20261204L + order);

        for ( int sample = 0; sample < 100; sample++ ) {
            std::vector<double> expected(order);
            double root = 0.0;
            for ( int i = 0; i < order; i++ ) {
                root += 1.0 + random.nextDouble();
                expected[i] = root;
            }
            const auto coefficients = polynomial(sample % 2 == 0 ? 1.0 : -3.0, expected);

            // Action
            const auto roots = solve(coefficients, 0.0, SOLVER_EPSILON);

            // Assert
            ASSERT_EQ(roots.size(), expected.size());
            for ( int i = 0; i < order; i++ ) {
                EXPECT_NEAR(roots[i], expected[i], TOLERANCE);
            }
        }
    }
}

TEST(PolynomialSolverTest, given_negativeAndComplexRoots_when_solved_then_onlyThePositiveOnesAreVisible) {
    // Action
    const auto mixed = solve(polynomial(1.0, {-4.0, -1.0, 2.0, 5.0}), 0.0, SOLVER_EPSILON);
    const auto negative = solve(polynomial(1.0, {-3.0, -2.0, -1.0}), 0.0, SOLVER_EPSILON);
    const auto complex = solve({1, 0, 5, 0, 4}, 0.0, SOLVER_EPSILON);

    // Assert
    ASSERT_EQ(mixed.size(), 2u);
    expectElementsNear({2.0, 5.0}, mixed, TOLERANCE);
    EXPECT_TRUE(negative.empty());
    EXPECT_TRUE(complex.empty());
}

TEST(PolynomialSolverTest, given_minimumValue_when_solved_then_smallerRootsAreSkipped) {
    // 1. Arrange
    const auto coefficients = polynomial(1.0, {1.0, 4.0, 6.0});

    // Action
    const auto afterFirst = solve(coefficients, 3.0, SOLVER_EPSILON);
    const auto afterAll = solve(coefficients, 7.0, SOLVER_EPSILON);

    // Assert
    ASSERT_EQ(afterFirst.size(), 2u);
    expectElementsNear({4.0, 6.0}, afterFirst, TOLERANCE);
    EXPECT_TRUE(afterAll.empty());
}

TEST(PolynomialSolverTest, given_rootAtTheMinimumValue_when_solved_then_itIsReported) {
    // Action
    const auto roots = solve(polynomial(1.0, {1.0, 5.0}), 1.0, SOLVER_EPSILON);

    // Assert
    ASSERT_EQ(roots.size(), 2u);
    expectElementsNear({1.0, 5.0}, roots, TOLERANCE);
}

TEST(PolynomialSolverTest, given_linearPolynomial_when_solved_then_itsRootIsFound) {
    // Action
    const auto roots = solve({4.0, -8.0}, 0.0, SOLVER_EPSILON);

    // Assert
    ASSERT_EQ(roots.size(), 1u);
    expectElementsNear({2.0}, roots, TOLERANCE);
}

/**
Bisection can not separate roots closer than the resolution of its
fifty steps from 1e7: the same value is reported for both.
*/
TEST(PolynomialSolverTest, given_almostDoubleRoot_when_solved_then_itIsReportedTwice) {
    // Action
    const auto roots =
        solve(polynomial(1.0, {1.0, 1.0 + 1.0e-11, 4.0}), 0.0, SOLVER_EPSILON);

    // Assert
    ASSERT_EQ(roots.size(), 3u);
    expectElementsNear({1.0, 1.0, 4.0}, roots, TOLERANCE);
}

/**
A huge scale keeps the value of the polynomial far from zero near the
roots, which are then closed in by the width of the interval.
*/
TEST(PolynomialSolverTest, given_steepPolynomial_when_solved_then_rootsAreFound) {
    for ( const double scale : {1.0e14, -1.0e14} ) {
        // Action
        const auto roots = solve(polynomial(scale, {1.0, 2.0, 3.0}), 0.0, SOLVER_EPSILON);

        // Assert
        ASSERT_EQ(roots.size(), 3u);
        expectElementsNear({1.0, 2.0, 3.0}, roots, TOLERANCE);
    }
}

TEST(PolynomialSolverTest, given_rootSmallerThanTheTolerance_when_solved_then_itIsFoundWithinIt) {
    // Action
    const auto roots = solve(polynomial(1.0, {1.0e-9, 5.0}), 0.0, 1.0e-6);

    // Assert
    ASSERT_EQ(roots.size(), 2u);
    expectElementsNear({0.0, 5.0}, roots, 1.0e-6);
}

/**
Fifty halvings of [0, 1e7] end in an interval of about 9e-9, wider than
the one that contains the two smallest roots.
*/
TEST(PolynomialSolverTest, given_rootsCloserThanTheLastBisection_when_solved_then_theirIntervalIsReported) {
    // Action
    const auto roots = solve(polynomial(1.0, {1.0e-9, 2.0e-9, 4.0}), 0.0, 1.0e-6);

    // Assert
    ASSERT_EQ(roots.size(), 3u);
    expectElementsNear({0.0, 0.0, 4.0}, roots, 1.0e-6);
}

/// The only visible root used to be reported as the middle of the search interval
TEST(PolynomialSolverTest, given_onlyOneVisibleRoot_when_solved_then_itIsNotTheMiddleOfTheInterval) {
    // Action
    const auto roots = solve({1, -9, -9, -9}, 0.0, SOLVER_EPSILON);

    // Assert
    ASSERT_EQ(roots.size(), 1u);
    const double x = roots[0];
    EXPECT_GE(x, 9.0);
    EXPECT_LE(x, 11.0);
    EXPECT_NEAR(((x - 9) * x - 9) * x - 9, 0.0, 1.0e-6);
}

/**
A cubic polynomial of negative constant term and positive leading one has
an odd number of positive roots, all of them under the bound of Cauchy.
*/
TEST(PolynomialSolverTest, given_smallIntegerCubics_when_solved_then_everyRootAnnulsThePolynomial) {
    for ( int a = -5; a <= 5; a++ ) {
        for ( int b = -5; b <= 5; b++ ) {
            for ( int c = 1; c <= 5; c++ ) {
                // Action
                const auto roots = solve({1.0, (double)a, (double)b, -(double)c}, 0.0, SOLVER_EPSILON);

                // Assert
                EXPECT_FALSE(roots.empty());
                for ( double x : roots ) {
                    EXPECT_GE(x, 0.0);
                    EXPECT_LE(x, 6.0);
                    EXPECT_NEAR(((x + a) * x + b) * x - c, 0.0, 1.0e-5);
                }
            }
        }
    }
}

/**
When the degree falls two or more steps between two terms of the Sturm
sequence, the sign of the remainder has to be kept.
*/
TEST(PolynomialSolverTest, given_quarticWithoutInnerTerms_when_solved_then_itsPositiveRootIsFound) {
    struct Case {
        double linear;
        double expected;
    };
    const Case cases[] = {
        {1.0e12, 1.0},
        {1.0e3, 0.9990039781390381},
        {-1.0, 1.2207440846057596}};
    for ( const Case &testCase : cases ) {
        const double linear = testCase.linear;
        const double expected = testCase.expected;
        // 1. Arrange
        const double constant = linear > 0 ? -linear : -1.0;

        // Action
        const auto roots = solve(
            {1, 0, 0, linear, constant}, 0.0, SOLVER_EPSILON);

        // Assert
        ASSERT_EQ(roots.size(), 1u);
        expectElementsNear({expected}, roots, TOLERANCE);
    }
}
