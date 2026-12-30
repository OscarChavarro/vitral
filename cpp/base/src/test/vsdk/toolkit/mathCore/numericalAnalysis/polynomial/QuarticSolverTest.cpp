#include <algorithm>
#include <cmath>
#include <vector>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/QuarticSolver.h"

static int solveQuartic(const double *coefficients, double *roots) {
    return QuarticSolver::solve(coefficients, roots, 0.0, 1.0e-10);
}

static bool containsRoot(const double *roots, int count, double expected, double tolerance) {
    int i;

    for ( i = 0; i < count; i++ ) {
        if ( fabs(roots[i] - expected) <= tolerance ) {
            return true;
        }
    }
    return false;
}

// x (x - 1)(x - 2)(x - 3)
TEST(QuarticSolverTest, ZeroIsARootWithoutConstantTerm) {
    // 1. Arrange
    const double coefficients[] = {1, -6, 11, -6, 0};
    double roots[4];
    int i;

    // Action
    const int count = solveQuartic(coefficients, roots);

    // Assert
    ASSERT_EQ(count, 4);
    for ( i = 0; i < 4; i++ ) {
        EXPECT_TRUE(containsRoot(roots, count, i, 1.0e-7));
    }
}

// A large coefficient is as difficult with a sign as with the other
TEST(QuarticSolverTest, SmallRootIsPositiveWithHugeNegativeCoefficient) {
    // 1. Arrange
    const double coefficients[] = {1, 0, 0, -1.0e12, 1};
    double roots[4];

    // Action
    const int count = solveQuartic(coefficients, roots);

    // Assert
    ASSERT_EQ(count, 2);
    const int smaller = roots[0] < roots[1] ? 0 : 1;
    EXPECT_GE(roots[smaller], 0.0);
    EXPECT_NEAR(roots[smaller], 0.0, 1.0e-9);
    EXPECT_NEAR(roots[1 - smaller], 1.0e4, 1.0e-4);
}

TEST(QuarticSolverTest, RepeatedRootsAreFound) {
    // 1. Arrange
    // (x - 1)^2 (x - 2)^2, (x - 1)^3 (x - 2) and (x + 3)^2 (x - 5)^2
    const double coefficients[][5] = {
        {1, -6, 13, -12, 4}, {1, -5, 9, -7, 2}, {1, -4, -26, 60, 225}};
    const double expected[][2] = {{1, 2}, {1, 2}, {-3, 5}};
    int k;

    for ( k = 0; k < 3; k++ ) {
        double roots[4];

        // Action
        const int count = solveQuartic(coefficients[k], roots);

        // Assert
        EXPECT_TRUE(containsRoot(roots, count, expected[k][0], 1.0e-4));
        EXPECT_TRUE(containsRoot(roots, count, expected[k][1], 1.0e-4));
    }
}

const double SOLVER_EPSILON = 1.0e-10;

static std::vector<double> solve(const std::vector<double> &coefficients)
{
    double roots[4] = {};
    const int count = QuarticSolver::solve(coefficients.data(), roots, 0.0, SOLVER_EPSILON);
    std::vector<double> found(roots, roots + count);
    std::sort(found.begin(), found.end());
    return found;
}

static void expectRoots(const std::vector<double> &roots, const std::vector<double> &expected, double tolerance)
{
    ASSERT_EQ(roots.size(), expected.size());
    for ( size_t i = 0; i < expected.size(); i++ ) {
        EXPECT_NEAR(roots[i], expected[i], tolerance);
    }
}

TEST(QuarticSolverTest, given_equationWithKnownRoots_when_solved_then_exactlyTheRealOnesAreFound) {
    struct Case {
        std::vector<double> coefficients;
        std::vector<double> expected;
    };
    const Case cases[] = {
        // (x - 1)(x - 2)(x - 3)(x - 4)
        {{1, -10, 35, -50, 24}, {1, 2, 3, 4}},
        // The same multiplied by -2
        {{-2, 20, -70, 100, -48}, {1, 2, 3, 4}},
        // (x^2 - 1)(x^2 - 4)
        {{1, 0, -5, 0, 4}, {-2, -1, 1, 2}},
        // (x^2 - 1)(x^2 + 1)
        {{1, 0, 0, 0, -1}, {-1, 1}},
        // (x - 3)(x + 5)(x^2 + x + 1)
        {{1, 3, -12, -13, -15}, {-5, 3}},
        // (x^2 + 1)(x^2 + 4)
        {{1, 0, 5, 0, 4}, {}},
        {{1, 0, 0, 0, 1}, {}},
        // Degenerate degrees: (x - 1)(x - 2)(x - 3), (x - 2)(x - 3), 2x - 8, 5
        {{0, 1, -6, 11, -6}, {1, 2, 3}},
        {{0, 0, 1, -5, 6}, {2, 3}},
        {{0, 0, 0, 2, -8}, {4}},
        {{0, 0, 0, 0, 5}, {}},
        {{0, 0, 0, 0, 0}, {}}};
    for ( const Case &testCase : cases ) {
        const std::vector<double> &coefficients = testCase.coefficients;
        const std::vector<double> &expected = testCase.expected;
        // Action
        const auto roots = solve(coefficients);

        // Assert
        expectRoots(roots, expected, 1.0e-7);
    }
}

/**
Coefficients whose ratio is over 1e11 are sent to another solver: the
cubic or the quadratic one when the leading terms vanish, Sturm sequences
otherwise.
*/
TEST(QuarticSolverTest, given_coefficientsOfVeryDifferentSize_when_solved_then_rootsAreStillFound) {
    // Action
    // x^3 = -1e12, x^2 = 1e12 and (x - 1)(x - 2)(x - 3) with a tiny x^4 term
    const auto cubic = solve({0, 1, 0, 0, 1.0e12});
    const auto quadratic = solve({0, 0, -1, 0, 1.0e12});
    const auto quartic = solve({1.0e-15, 1, -6, 11, -6});

    // Assert
    EXPECT_EQ(cubic.size(), 1);
    EXPECT_NEAR(cubic[0], -1.0e4, std::fabs(-1.0e4) * (1.0e-9) / 100.0);
    EXPECT_EQ(quadratic.size(), 2);
    EXPECT_NEAR(quadratic[0], -1.0e6, std::fabs(-1.0e6) * (1.0e-9) / 100.0);
    EXPECT_NEAR(quadratic[1], 1.0e6, std::fabs(1.0e6) * (1.0e-9) / 100.0);
    expectRoots(quartic, {1, 2, 3}, 1.0e-9);
}

TEST(QuarticSolverTest, given_nullConstantTerm_when_solved_then_zeroIsAlsoARoot) {
    // Action
    // x (x - 1)(x - 2)(x - 3)
    const auto roots = solve({1, -6, 11, -6, 0});

    // Assert
    expectRoots(roots, {0, 1, 2, 3}, 1.0e-7);
}

/// A large coefficient is as difficult with a sign as with the other
TEST(QuarticSolverTest, given_hugeNegativeCoefficient_when_solved_then_theSmallRootIsPositive) {
    // Action
    // x^4 - 1e12 x + 1
    const auto roots = solve({1, 0, 0, -1.0e12, 1});

    // Assert
    EXPECT_EQ(roots.size(), 2);
    EXPECT_NEAR(roots[0], 0.0, 1.0e-9);
    EXPECT_GE(roots[0], 0.0);
    EXPECT_NEAR(roots[1], 1.0e4, 1.0e-4);
}

TEST(QuarticSolverTest, given_repeatedRoots_when_solved_then_allAreFound) {
    struct Case {
        std::vector<double> coefficients;
        std::vector<double> expected;
    };
    const Case cases[] = {
        // (x - 1)^2 (x - 2)^2
        {{1, -6, 13, -12, 4}, {1, 2}},
        // (x - 1)^3 (x - 2)
        {{1, -5, 9, -7, 2}, {1, 2}},
        // (x + 3)^2 (x - 5)^2
        {{1, -4, -26, 60, 225}, {-3, 5}}};
    for ( const Case &testCase : cases ) {
        const std::vector<double> &coefficients = testCase.coefficients;
        const std::vector<double> &expected = testCase.expected;
        // Action
        const auto roots = solve(coefficients);

        // Assert
        for ( const double root : expected ) {
            double distance = 1.0;
            for ( const double found : roots ) {
                distance = std::min(distance, std::fabs(found - root));
            }
            EXPECT_LE(distance, 1.0e-4);
        }
    }
}
