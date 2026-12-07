#include <gtest/gtest.h>
#include <math.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/AssociatedLegendreFunctions.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicTestFunctions.h"

typedef AssociatedLegendreFunctions A;

TEST(AssociatedLegendreFunctionsTest, KeepsBothValuesOfPi) {
    // Action & Assert
    EXPECT_EQ(3.141592653589793, A::PI);
    EXPECT_EQ(3.14159265358979, A::NODES_PI);
    EXPECT_NEAR(A::PI, A::NODES_PI, 1.0e-14);
}

TEST(AssociatedLegendreFunctionsTest, NodeAnglesFollowTheChebyshevFormula) {
    // Arrange
    double angles[64];
    double nodes[64];
    int i;

    // Action
    A::computeChebyshevNodeAngles(64, angles);
    A::computeChebyshevNodes(64, nodes);

    // Assert
    for ( i = 0; i < 64; i++ ) {
        EXPECT_EQ(((2.0 * i + 1.0) * A::NODES_PI) / 128.0, angles[i]);
        EXPECT_EQ(cos(angles[i]), nodes[i]);
    }
    EXPECT_GT(angles[0], 0.0);
    EXPECT_LT(angles[63], A::PI);
    EXPECT_NEAR(A::PI, angles[0] + angles[63], 1.0e-13);
}

TEST(AssociatedLegendreFunctionsTest, RecurrenceCIsZeroForDegreeZero) {
    // Action & Assert
    EXPECT_EQ(0.0, A::getRecurrenceC(0, 0));
    EXPECT_EQ(0.0, A::getRecurrenceC(3, 0));
}

TEST(AssociatedLegendreFunctionsTest, RecurrenceAStartsTheDegreeOneFunction) {
    // P(0, 1)(x) = A(0, 0) x P(0, 0)(x) = sqrt(3 / 2) x, with P(0, 0) =
    // sqrt(1 / 2)

    // Action & Assert
    EXPECT_NEAR(sqrt(3.0), A::getRecurrenceA(0, 0), 1.0e-15);
}

TEST(AssociatedLegendreFunctionsTest, PmmMatchesItsClosedForms) {
    // Arrange
    double angles[16];
    double p00[16];
    double p11[16];
    double p22[16];
    int i;
    A::computeChebyshevNodeAngles(16, angles);

    // Action
    A::evaluatePmm(0, angles, 16, p00);
    A::evaluatePmm(1, angles, 16, p11);
    A::evaluatePmm(2, angles, 16, p22);

    // Assert: L2 normed on [-1, 1]
    for ( i = 0; i < 16; i++ ) {
        const double s = sin(angles[i]);
        EXPECT_NEAR(sqrt(0.5), p00[i], 1.0e-15);
        EXPECT_NEAR(-sqrt(3.0) / 2.0 * s, p11[i], 1.0e-15);
        EXPECT_NEAR(sqrt(15.0) / 4.0 * s * s, p22[i], 1.0e-15);
    }
}

/**
Weights of Fejer's first quadrature rule on the n Chebyshev nodes
cos((2i + 1) pi / (2n)): exact for polynomials of degree below n on [-1, 1].
*/
static void
computeFejerWeights(int n, double *weights)
{
    const double pi = SphericalHarmonicTestFunctions::PI;
    int i;
    int j;

    for ( i = 0; i < n; i++ ) {
        const double angle = (2 * i + 1) * pi / (2 * n);
        double sum = 0.0;
        for ( j = 1; j <= n / 2; j++ ) {
            sum += cos(2 * j * angle) / (4.0 * j * j - 1.0);
        }
        weights[i] = (2.0 / n) * (1.0 - 2.0 * sum);
    }
}

// The recurrence from P(m, m) gives functions with unit L2 norm on [-1, 1],
// orthogonal for the same order m. P(m, l) P(m, k) is a polynomial of degree
// l + k, so Fejer's rule integrates it exactly up to rounding
TEST(AssociatedLegendreFunctionsTest, RecurrenceGeneratesOrthonormalFunctions) {
    // Arrange
    const int n = 64;
    const int degrees = 12;
    DoubleBuffer angles(n);
    DoubleBuffer nodes(n);
    DoubleBuffer weights(n);
    DoubleBuffer values(degrees * n);
    int m;
    int l;
    int k;
    int i;
    A::computeChebyshevNodeAngles(n, angles.get());
    A::computeChebyshevNodes(n, nodes.get());
    computeFejerWeights(n, weights.get());

    for ( m = 0; m < 5; m++ ) {
        // Action
        A::evaluatePmm(m, angles.get(), n, values.get() + m * n);
        for ( l = m; l + 1 < degrees; l++ ) {
            for ( i = 0; i < n; i++ ) {
                const double previous =
                    l > m ? values[(l - 1) * n + i] : 0.0;
                values[(l + 1) * n + i] =
                    A::getRecurrenceA(m, l) * nodes[i] * values[l * n + i] +
                    A::getRecurrenceC(m, l) * previous;
            }
        }

        // Assert
        for ( l = m; l < degrees; l++ ) {
            for ( k = m; k < degrees; k++ ) {
                double integral = 0.0;
                for ( i = 0; i < n; i++ ) {
                    integral += values[l * n + i] * values[k * n + i] *
                        weights[i];
                }
                EXPECT_NEAR(l == k ? 1.0 : 0.0, integral, 1.0e-13)
                    << "m " << m << ", l " << l << ", k " << k;
            }
        }
    }
}
