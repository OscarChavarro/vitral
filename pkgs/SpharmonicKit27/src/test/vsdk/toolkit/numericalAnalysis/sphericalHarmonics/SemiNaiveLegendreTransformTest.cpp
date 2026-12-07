#include <gtest/gtest.h>
#include <math.h>
#include <string.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/AssociatedLegendreFunctions.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/LegendreCosineTables.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SemiNaiveLegendreTransform.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicTestFunctions.h"

typedef SphericalHarmonicTestFunctions F;

/**
Sines of the 2 * bandwidth node angles, as the inverse transform needs them.
*/
static void
computeSinValues(int bandwidth, double *sinValues)
{
    int i;

    AssociatedLegendreFunctions::computeChebyshevNodeAngles(2 * bandwidth,
                                                            sinValues);
    for ( i = 0; i < 2 * bandwidth; i++ ) {
        sinValues[i] = sin(sinValues[i]);
    }
}

TEST(SemiNaiveLegendreTransformTest, IsValidForTheSupportedBandwidths) {
    int bandwidth;

    for ( bandwidth = 4; bandwidth <= 1024; bandwidth *= 2 ) {
        // Action
        const SemiNaiveLegendreTransform transform(bandwidth);

        // Assert
        EXPECT_TRUE(transform.isValid());
        EXPECT_EQ(bandwidth, transform.getBandwidth());
        EXPECT_EQ(9 * bandwidth, transform.getForwardWorkspaceSize());
        EXPECT_EQ(5 * bandwidth, transform.getInverseWorkspaceSize());
    }
}

TEST(SemiNaiveLegendreTransformTest, IsInvalidForOtherBandwidths) {
    // Arrange
    const int bandwidths[] = {0, 2, 3, 24, 2048};
    int i;

    for ( i = 0; i < 5; i++ ) {
        // Action
        const SemiNaiveLegendreTransform transform(bandwidths[i]);

        // Assert
        EXPECT_FALSE(transform.isValid());
    }
}

TEST(SemiNaiveLegendreTransformTest, ForwardInvertsInverseForEveryOrder) {
    int bandwidth;
    int m;

    for ( bandwidth = 4; bandwidth <= 64; bandwidth *= 2 ) {
        // Arrange
        const LegendreCosineTables tables(bandwidth);
        const SemiNaiveLegendreTransform transform(bandwidth);
        DoubleBuffer sinValues(2 * bandwidth);
        DoubleBuffer coefficients(2 * bandwidth);
        DoubleBuffer samples(2 * bandwidth);
        DoubleBuffer back(bandwidth);
        DoubleBuffer workspace(transform.getForwardWorkspaceSize());
        computeSinValues(bandwidth, sinValues.get());

        for ( m = 0; m < bandwidth; m++ ) {
            PseudoRandomSequence(bandwidth + m).fill(coefficients.get(),
                                                     bandwidth - m);

            // Action
            transform.inverse(coefficients.get(), m, tables.getInverseTable(m),
                              sinValues.get(), samples.get(), workspace.get());
            transform.forward(samples.get(), m, tables.getForwardTable(m),
                              back.get(), workspace.get());

            // Assert
            EXPECT_LT(F::maximumDifference(coefficients.get(), back.get(),
                                           bandwidth - m), 1.0e-10)
                << "bandwidth " << bandwidth << ", order " << m;
        }
    }
}

// A single coefficient synthesizes P(m, l) itself: P(0, 0) is constant,
// P(0, 1) proportional to cos(theta) and P(1, 1) to sin(theta)
TEST(SemiNaiveLegendreTransformTest, InverseSynthesizesTheLegendreFunctions) {
    // Arrange
    const int bandwidth = 16;
    const int n = 2 * bandwidth;
    const LegendreCosineTables tables(bandwidth);
    const SemiNaiveLegendreTransform transform(bandwidth);
    DoubleBuffer sinValues(n);
    DoubleBuffer angles(n);
    DoubleBuffer coefficients(2 * bandwidth);
    DoubleBuffer p00(n);
    DoubleBuffer p01(n);
    DoubleBuffer p11(n);
    DoubleBuffer workspace(transform.getForwardWorkspaceSize());
    int i;
    computeSinValues(bandwidth, sinValues.get());
    AssociatedLegendreFunctions::computeChebyshevNodeAngles(n, angles.get());

    // Action
    coefficients[0] = 1.0;
    transform.inverse(coefficients.get(), 0, tables.getInverseTable(0),
                      sinValues.get(), p00.get(), workspace.get());
    transform.inverse(coefficients.get(), 1, tables.getInverseTable(1),
                      sinValues.get(), p11.get(), workspace.get());
    coefficients[0] = 0.0;
    coefficients[1] = 1.0;
    transform.inverse(coefficients.get(), 0, tables.getInverseTable(0),
                      sinValues.get(), p01.get(), workspace.get());

    // Assert
    for ( i = 0; i < n; i++ ) {
        EXPECT_NEAR(p00[0], p00[i], 1.0e-13);
        EXPECT_NEAR(p01[0] / cos(angles[0]), p01[i] / cos(angles[i]),
                    1.0e-12);
        EXPECT_NEAR(p11[0] / sin(angles[0]), p11[i] / sin(angles[i]),
                    1.0e-12);
    }
    EXPECT_NE(0.0, p00[0]);
}

TEST(SemiNaiveLegendreTransformTest, ForwardIsLinear) {
    // Arrange
    const int bandwidth = 16;
    const int m = 3;
    const LegendreCosineTables tables(bandwidth);
    const SemiNaiveLegendreTransform transform(bandwidth);
    DoubleBuffer a(2 * bandwidth);
    DoubleBuffer b(2 * bandwidth);
    DoubleBuffer sum(2 * bandwidth);
    DoubleBuffer resultA(bandwidth);
    DoubleBuffer resultB(bandwidth);
    DoubleBuffer resultSum(bandwidth);
    DoubleBuffer workspace(transform.getForwardWorkspaceSize());
    PseudoRandomSequence random(11);
    int i;
    random.fill(a.get(), 2 * bandwidth);
    random.fill(b.get(), 2 * bandwidth);
    for ( i = 0; i < 2 * bandwidth; i++ ) {
        sum[i] = 2.0 * a[i] - b[i];
    }

    // Action
    transform.forward(a.get(), m, tables.getForwardTable(m), resultA.get(),
                      workspace.get());
    transform.forward(b.get(), m, tables.getForwardTable(m), resultB.get(),
                      workspace.get());
    transform.forward(sum.get(), m, tables.getForwardTable(m),
                      resultSum.get(), workspace.get());

    // Assert
    for ( i = 0; i < bandwidth - m; i++ ) {
        EXPECT_NEAR(2.0 * resultA[i] - resultB[i], resultSum[i], 1.0e-14);
    }
}

TEST(SemiNaiveLegendreTransformTest, LeavesTheInputsUntouched) {
    // Arrange
    const int bandwidth = 8;
    const LegendreCosineTables tables(bandwidth);
    const SemiNaiveLegendreTransform transform(bandwidth);
    DoubleBuffer samples(2 * bandwidth);
    DoubleBuffer samplesCopy(2 * bandwidth);
    DoubleBuffer coefficients(2 * bandwidth);
    DoubleBuffer coefficientsCopy(2 * bandwidth);
    DoubleBuffer sinValues(2 * bandwidth);
    DoubleBuffer output(2 * bandwidth);
    DoubleBuffer workspace(transform.getForwardWorkspaceSize());
    PseudoRandomSequence random(21);
    random.fill(samples.get(), 2 * bandwidth);
    random.fill(coefficients.get(), bandwidth);
    memcpy(samplesCopy.get(), samples.get(), sizeof(double) * 2 * bandwidth);
    memcpy(coefficientsCopy.get(), coefficients.get(),
           sizeof(double) * 2 * bandwidth);
    computeSinValues(bandwidth, sinValues.get());

    // Action
    transform.forward(samples.get(), 2, tables.getForwardTable(2),
                      output.get(), workspace.get());
    transform.inverse(coefficients.get(), 2, tables.getInverseTable(2),
                      sinValues.get(), output.get(), workspace.get());

    // Assert
    EXPECT_TRUE(F::sameBits(samplesCopy.get(), samples.get(), 2 * bandwidth));
    EXPECT_TRUE(F::sameBits(coefficientsCopy.get(), coefficients.get(),
                            2 * bandwidth));
}
