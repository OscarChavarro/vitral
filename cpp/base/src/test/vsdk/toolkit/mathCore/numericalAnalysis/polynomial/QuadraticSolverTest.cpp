#include <algorithm>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/QuadraticSolver.h"

// The discriminant is tiny, or the two terms of the numerator almost cancel
TEST(QuadraticSolverTest, RootsArePreciseForCoefficientsOfAnyScale) {
    // 1. Arrange
    // a, b, c, smaller root, larger root
    const double cases[][5] = {
        {1.0e-11, 0, -1.0e-11, -1, 1},
        {-1.0e-11, 0, 4.0e-11, -2, 2},
        {1.0e-12, 1, -2, -1.000000000002e12, 2},
        {1, -1.0e9, 1, 1.0e-9, 1.0e9}};
    int k;

    for ( k = 0; k < 4; k++ ) {
        double roots[2];

        // Action
        const int count = QuadraticSolver::solve(cases[k], roots);

        // Assert
        ASSERT_EQ(count, 2);
        const int smaller = roots[0] < roots[1] ? 0 : 1;
        EXPECT_NEAR(roots[smaller] / cases[k][3], 1.0, 1.0e-9);
        EXPECT_NEAR(roots[1 - smaller] / cases[k][4], 1.0, 1.0e-9);
    }
}

const double EPS = 1.0e-12;

TEST(QuadraticSolverTest, given_twoRealRoots_when_solved_then_bothAreFound) {
    struct Case {
        double a;
        double b;
        double c;
        double firstRoot;
        double secondRoot;
    };
    const Case cases[] = {
        {1, -5, 6, 3, 2},
        {-2, 10, -12, 2, 3},
        {1, 0, -4, 2, -2},
        {2, 3, 0, 0, -1.5}};
    for ( const Case &testCase : cases ) {
        const double a = testCase.a;
        const double b = testCase.b;
        const double c = testCase.c;
        const double firstRoot = testCase.firstRoot;
        const double secondRoot = testCase.secondRoot;
        // 1. Arrange
        const double coefficients[] = {a, b, c};
        double roots[2] = {};

        // Action
        const int count = QuadraticSolver::solve(coefficients, roots);

        // Assert
        EXPECT_EQ(count, 2);
        EXPECT_NEAR(roots[0], firstRoot, EPS);
        EXPECT_NEAR(roots[1], secondRoot, EPS);
    }
}

TEST(QuadraticSolverTest, given_singleSolution_when_solved_then_itIsReportedOnce) {
    struct Case {
        double a;
        double b;
        double c;
        double expected;
    };
    const Case cases[] = {
        {1, -6, 9, 3},
        {4, 4, 1, -0.5},
        {0, 2, -8, 4},
        {0, -4, -2, -0.5}};
    for ( const Case &testCase : cases ) {
        const double a = testCase.a;
        const double b = testCase.b;
        const double c = testCase.c;
        const double expected = testCase.expected;
        // 1. Arrange
        const double coefficients[] = {a, b, c};
        double roots[2] = {};

        // Action
        const int count = QuadraticSolver::solve(coefficients, roots);

        // Assert
        EXPECT_EQ(count, 1);
        EXPECT_NEAR(roots[0], expected, EPS);
    }
}

TEST(QuadraticSolverTest, given_equationWithoutIsolatedRealRoots_when_solved_then_noneIsReported) {
    struct Case {
        double a;
        double b;
        double c;
    };
    const Case cases[] = {
        {1, 0, 1},
        {-1, 2, -5},
        {0, 0, 3},
        {0, 0, 0}};
    for ( const Case &testCase : cases ) {
        const double a = testCase.a;
        const double b = testCase.b;
        const double c = testCase.c;
        // 1. Arrange
        const double coefficients[] = {a, b, c};
        double roots[2] = {};

        // Action
        const int count = QuadraticSolver::solve(coefficients, roots);

        // Assert
        EXPECT_EQ(count, 0);
    }
}

/// The discriminant is tiny, or the two terms of the numerator almost cancel
TEST(QuadraticSolverTest, given_coefficientsOfAnyScale_when_solved_then_bothRootsArePrecise) {
    struct Case {
        double a;
        double b;
        double c;
        double first;
        double second;
    };
    const Case cases[] = {
        {1.0e-11, 0, -1.0e-11, 1, -1},
        {-1.0e-11, 0, 4.0e-11, 2, -2},
        {1.0e-12, 1, -2, 2, -1.000000000002e12},
        {1, -1.0e9, 1, 1.0e-9, 1.0e9}};
    for ( const Case &testCase : cases ) {
        const double a = testCase.a;
        const double b = testCase.b;
        const double c = testCase.c;
        const double first = testCase.first;
        const double second = testCase.second;
        // 1. Arrange
        const double coefficients[] = {a, b, c};
        double roots[2] = {};

        // Action
        const int count = QuadraticSolver::solve(coefficients, roots);

        // Assert
        EXPECT_EQ(count, 2);
        std::sort(roots, roots + 2);
        EXPECT_NEAR(roots[0] / std::min(first, second), 1.0, 1.0e-9);
        EXPECT_NEAR(roots[1] / std::max(first, second), 1.0, 1.0e-9);
    }
}
