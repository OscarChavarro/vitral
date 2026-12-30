#include <algorithm>
#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/CubicSolver.h"

static bool containsRoot(const double *roots, int count, double expected, double tolerance) {
    int i;

    for ( i = 0; i < count; i++ ) {
        if ( fabs(roots[i] - expected) <= tolerance ) {
            return true;
        }
    }
    return false;
}

TEST(CubicSolverTest, EverySolutionOfATripleRootIsTheRoot) {
    // 1. Arrange
    const double values[] = {0.0, 1.0, -2.5, 0.1};
    int k;
    int i;

    for ( k = 0; k < 4; k++ ) {
        // The coefficients of (x - root)^3
        const double root = values[k];
        double coefficients[4];
        coefficients[0] = 1;
        coefficients[1] = -3 * root;
        coefficients[2] = 3 * root * root;
        coefficients[3] = -root * root * root;
        double roots[3];

        // Action
        const int count = CubicSolver::solve(coefficients, roots);

        // Assert
        // A perturbation e of the coefficients moves a triple root by the cube root of e
        EXPECT_GT(count, 0);
        for ( i = 0; i < count; i++ ) {
            EXPECT_NEAR(roots[i], root, 1.0e-4);
        }
    }
}

TEST(CubicSolverTest, DoubleRootsAreNotLost) {
    // 1. Arrange
    const double values[][2] = {{-2, 3}, {3, -2}, {0, 1}, {0.1, 0.7}, {-7, 0.3}};
    int k;

    for ( k = 0; k < 5; k++ ) {
        // The coefficients of (x - single) (x - twice)^2
        const double single = values[k][0];
        const double twice = values[k][1];
        double coefficients[4];
        coefficients[0] = 1;
        coefficients[1] = -(single + 2 * twice);
        coefficients[2] = twice * twice + 2 * single * twice;
        coefficients[3] = -single * twice * twice;
        double roots[3];

        // Action
        const int count = CubicSolver::solve(coefficients, roots);

        // Assert
        EXPECT_TRUE(containsRoot(roots, count, single, 1.0e-6));
        EXPECT_TRUE(containsRoot(roots, count, twice, 1.0e-6));
    }
}

// With an almost null leading coefficient there is a huge root, and the other
// two are near the ones of the quadratic equation x^2 - 4 = 0
TEST(CubicSolverTest, SmallRootsAreKeptWithAlmostNullLeadingCoefficient) {
    // 1. Arrange
    const double values[] = {1.0e-7, 1.0e-10, -1.0e-10, 1.0e-13, -1.0e-30, 1.0e-51, -1.0e-60};
    int k;

    for ( k = 0; k < 7; k++ ) {
        const double coefficients[] = {values[k], 1, 0, -4};
        double roots[3];

        // Action
        const int count = CubicSolver::solve(coefficients, roots);

        // Assert
        ASSERT_EQ(count, 3);
        EXPECT_TRUE(containsRoot(roots, count, 2, 1.0e-6));
        EXPECT_TRUE(containsRoot(roots, count, -2, 1.0e-6));
    }
}

// Like the previous one with x^2 + 4 = 0, which does not have real roots
TEST(CubicSolverTest, NoRootsAreInventedWithAlmostNullLeadingCoefficient) {
    // 1. Arrange
    const double values[] = {1.0e-7, 1.0e-10, -1.0e-10, 1.0e-13, -1.0e-30, 1.0e-51, -1.0e-60};
    int k;

    for ( k = 0; k < 7; k++ ) {
        const double coefficients[] = {values[k], 1, 0, 4};
        double roots[3];

        // Action
        const int count = CubicSolver::solve(coefficients, roots);

        // Assert
        ASSERT_EQ(count, 1);
        EXPECT_NEAR(roots[0] * values[k], -1, 1.0e-6);
    }
}

const double EPS = 1.0e-9;

/// The solution that is nearest to a value
static double nearest(const double *roots, int count, double value)
{
    double best = roots[0];
    for ( int i = 1; i < count; i++ ) {
        if ( std::fabs(roots[i] - value) < std::fabs(best - value) ) {
            best = roots[i];
        }
    }
    return best;
}

/**
The coefficients are those of scale * (x - r0) (x - r1) (x - r2).
*/
TEST(CubicSolverTest, given_threeRealRoots_when_solved_then_allAreFound) {
    struct Case {
        double scale;
        double r0;
        double r1;
        double r2;
    };
    const Case cases[] = {
        {1, 1, 2, 3},
        {1, -5, 0, 5},
        {2, 1, 2, 3},
        {-0.5, -4, -1, 7},
        {1, 1, 1, 2}};
    for ( const Case &testCase : cases ) {
        const double scale = testCase.scale;
        const double r0 = testCase.r0;
        const double r1 = testCase.r1;
        const double r2 = testCase.r2;
        // 1. Arrange
        const double coefficients[] = {
            scale, -scale * (r0 + r1 + r2), scale * (r0 * r1 + r0 * r2 + r1 * r2),
            -scale * r0 * r1 * r2};
        double roots[3] = {};

        // Action
        const int count = CubicSolver::solve(coefficients, roots);
        std::sort(roots, roots + 3);

        // Assert
        EXPECT_EQ(count, 3);
        expectElementsNear({r0, r1, r2}, roots, 1.0e-7);
    }
}

/**
The coefficients are those of scale * (x - root) (x^2 + 1).
*/
TEST(CubicSolverTest, given_oneRealRoot_when_solved_then_onlyItIsFound) {
    struct Case {
        double scale;
        double root;
    };
    const Case cases[] = {
        {1, 2},
        {1, -2},
        {3, 5},
        {-3, -5},
        {1, 0.1}};
    for ( const Case &testCase : cases ) {
        const double scale = testCase.scale;
        const double root = testCase.root;
        // 1. Arrange
        const double coefficients[] = {scale, -scale * root, scale, -scale * root};
        double roots[3] = {};

        // Action
        const int count = CubicSolver::solve(coefficients, roots);

        // Assert
        EXPECT_EQ(count, 1);
        EXPECT_NEAR(roots[0], root, EPS);
    }
}

TEST(CubicSolverTest, given_nullLeadingCoefficient_when_solved_then_theQuadraticEquationIsSolved) {
    // 1. Arrange
    const double coefficients[] = {0, 1, -5, 6};
    double roots[3] = {};

    // Action
    const int count = CubicSolver::solve(coefficients, roots);

    // Assert
    EXPECT_EQ(count, 2);
    EXPECT_NEAR(roots[0], 3.0, EPS);
    EXPECT_NEAR(roots[1], 2.0, EPS);
}

/// The coefficients are those of (x - root)^3
TEST(CubicSolverTest, given_tripleRoot_when_solved_then_everySolutionIsTheRoot) {
    for ( const double root : {0.0, 1.0, -2.5, 0.1} ) {
        // 1. Arrange
        const double coefficients[] = {1, -3 * root, 3 * root * root, -root * root * root};
        double roots[3] = {};

        // Action
        const int count = CubicSolver::solve(coefficients, roots);

        // Assert
        // A perturbation e of the coefficients moves a triple root by the cube root of e
        EXPECT_GT(count, 0);
        for ( int i = 0; i < count; i++ ) {
            EXPECT_NEAR(roots[i], root, 1.0e-4);
        }
    }
}

/// The coefficients are those of (x - single) (x - twice)^2
TEST(CubicSolverTest, given_doubleRoot_when_solved_then_itIsNotLost) {
    struct Case {
        double single;
        double twice;
    };
    const Case cases[] = {
        {-2, 3},
        {3, -2},
        {0, 1},
        {0.1, 0.7},
        {-7, 0.3}};
    for ( const Case &testCase : cases ) {
        const double single = testCase.single;
        const double twice = testCase.twice;
        // 1. Arrange
        const double coefficients[] = {
            1, -(single + 2 * twice), twice * twice + 2 * single * twice, -single * twice * twice};
        double roots[3] = {};

        // Action
        const int count = CubicSolver::solve(coefficients, roots);

        // Assert
        EXPECT_NEAR(nearest(roots, count, single), single, 1.0e-6);
        EXPECT_NEAR(nearest(roots, count, twice), twice, 1.0e-6);
    }
}

/// With an almost null leading coefficient there is a huge root, and the
/// other two are near the ones of the quadratic equation x^2 - 4 = 0
TEST(CubicSolverTest, given_almostNullLeadingCoefficient_when_solved_then_theSmallRootsAreKept) {
    for ( const double leading : {1e-7, 1e-10, -1e-10, 1e-13, -1e-30, 1e-51, -1e-60} ) {
        // 1. Arrange
        const double coefficients[] = {leading, 1, 0, -4};
        double roots[3] = {};

        // Action
        const int count = CubicSolver::solve(coefficients, roots);

        // Assert
        EXPECT_EQ(count, 3);
        EXPECT_NEAR(nearest(roots, count, 2.0), 2.0, 1.0e-6);
        EXPECT_NEAR(nearest(roots, count, -2.0), -2.0, 1.0e-6);
    }
}

/// Like the previous one with x^2 + 4 = 0, which does not have real roots
TEST(CubicSolverTest, given_almostNullLeadingCoefficient_when_solved_then_noRootsAreInvented) {
    for ( const double leading : {1e-7, 1e-10, -1e-10, 1e-13, -1e-30, 1e-51, -1e-60} ) {
        // 1. Arrange
        const double coefficients[] = {leading, 1, 0, 4};
        double roots[3] = {};

        // Action
        const int count = CubicSolver::solve(coefficients, roots);

        // Assert
        EXPECT_EQ(count, 1);
        EXPECT_NEAR(roots[0] * leading, -1.0, 1.0e-6);
    }
}
