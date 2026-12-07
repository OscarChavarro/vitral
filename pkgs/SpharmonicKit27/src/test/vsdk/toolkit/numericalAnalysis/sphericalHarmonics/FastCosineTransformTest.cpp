#include <gtest/gtest.h>
#include <math.h>
#include <string.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/FastCosineTransform.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicTestFunctions.h"

typedef SphericalHarmonicTestFunctions F;

/**
Value at the ith of the n Chebyshev nodes, cos((2i + 1) pi / (2n)), of the
Chebyshev series with the given coefficients.
*/
static double
evaluateChebyshevSeries(const double *coefficients, int count, int i, int n)
{
    const double angle = (2 * i + 1) * F::PI / (2 * n);
    double sum = 0.0;
    int k;

    for ( k = 0; k < count; k++ ) {
        sum += coefficients[k] * cos(k * angle);
    }
    return sum;
}

TEST(FastCosineTransformTest, IsValidForPowerOfTwoSizes) {
    // Arrange
    const int sizes[][2] = {{4, 4}, {8, 4}, {64, 32}, {64, 64},
                            {4096, 2048}, {4096, 4096}};
    int i;

    for ( i = 0; i < 6; i++ ) {
        // Action
        const FastCosineTransform transform(sizes[i][0], sizes[i][1]);

        // Assert
        EXPECT_TRUE(transform.isValid());
        EXPECT_EQ(sizes[i][0], transform.getNumberOfSamples());
        EXPECT_EQ(sizes[i][1], transform.getNumberOfCoefficients());
        EXPECT_EQ(2 * sizes[i][0], transform.getWorkspaceSize());
    }
}

TEST(FastCosineTransformTest, IsInvalidForOtherSizes) {
    // Arrange: too small, more coefficients than samples, too large, not
    // powers of two
    const int sizes[][2] = {{2, 2}, {4, 2}, {32, 64}, {8192, 8},
                            {8192, 8192}, {48, 16}, {64, 24}, {16, 0},
                            {0, 0}, {-8, 4}};
    int i;

    for ( i = 0; i < 10; i++ ) {
        // Action
        const FastCosineTransform transform(sizes[i][0], sizes[i][1]);

        // Assert
        EXPECT_FALSE(transform.isValid())
            << sizes[i][0] << " x " << sizes[i][1];
    }
}

TEST(FastCosineTransformTest, ForwardRecoversChebyshevCoefficients) {
    // Arrange
    const int sizes[][2] = {{4, 4}, {16, 16}, {16, 8}, {64, 32}, {256, 128},
                            {512, 512}};
    int s;
    int i;

    for ( s = 0; s < 6; s++ ) {
        const int n = sizes[s][0];
        const int k = sizes[s][1];
        const FastCosineTransform transform(n, k);
        DoubleBuffer coefficients(k);
        DoubleBuffer samples(n);
        DoubleBuffer result(k);
        DoubleBuffer workspace(transform.getWorkspaceSize());
        PseudoRandomSequence(n + k).fill(coefficients.get(), k);
        for ( i = 0; i < n; i++ ) {
            samples[i] = evaluateChebyshevSeries(coefficients.get(), k, i, n);
        }

        // Action
        transform.forward(samples.get(), result.get(), workspace.get());

        // Assert
        EXPECT_LT(F::maximumDifference(coefficients.get(), result.get(), k),
                  1.0e-12) << n << " x " << k;
    }
}

// With n nodes, T_j for k <= j < n is orthogonal to T_0, ..., T_(k-1)
TEST(FastCosineTransformTest, ForwardIgnoresTheTermsAboveTheCoefficients) {
    // Arrange
    const FastCosineTransform transform(32, 16);
    DoubleBuffer series(32);
    DoubleBuffer samples(32);
    DoubleBuffer result(16);
    DoubleBuffer workspace(transform.getWorkspaceSize());
    int i;
    series[3] = 2.0;
    series[20] = 5.0;
    series[31] = -1.0;
    for ( i = 0; i < 32; i++ ) {
        samples[i] = evaluateChebyshevSeries(series.get(), 32, i, 32);
    }

    // Action
    transform.forward(samples.get(), result.get(), workspace.get());

    // Assert
    for ( i = 0; i < 16; i++ ) {
        EXPECT_NEAR(series[i], result[i], 1.0e-13) << "coefficient " << i;
    }
}

TEST(FastCosineTransformTest, InverseEvaluatesTheSeriesAtTheNodes) {
    // Arrange
    const int sizes[][2] = {{4, 4}, {16, 16}, {32, 8}, {64, 32}, {256, 256}};
    int s;
    int i;

    for ( s = 0; s < 5; s++ ) {
        const int n = sizes[s][0];
        const int k = sizes[s][1];
        const FastCosineTransform transform(n, k);
        DoubleBuffer coefficients(k);
        DoubleBuffer samples(n);
        DoubleBuffer workspace(transform.getWorkspaceSize());
        PseudoRandomSequence(5 * n + k).fill(coefficients.get(), k);

        // Action
        transform.inverse(coefficients.get(), samples.get(), workspace.get());

        // Assert
        for ( i = 0; i < n; i++ ) {
            EXPECT_NEAR(evaluateChebyshevSeries(coefficients.get(), k, i, n),
                        samples[i], 1.0e-12) << n << " x " << k;
        }
    }
}

TEST(FastCosineTransformTest, ForwardInvertsInverse) {
    int n;

    for ( n = 4; n <= 4096; n *= 2 ) {
        // Arrange
        const int k = n / 2 >= 4 ? n / 2 : 4;
        const FastCosineTransform transform(n, k);
        DoubleBuffer coefficients(k);
        DoubleBuffer samples(n);
        DoubleBuffer back(k);
        DoubleBuffer workspace(transform.getWorkspaceSize());
        PseudoRandomSequence(n).fill(coefficients.get(), k);

        // Action
        transform.inverse(coefficients.get(), samples.get(), workspace.get());
        transform.forward(samples.get(), back.get(), workspace.get());

        // Assert
        EXPECT_LT(F::maximumDifference(coefficients.get(), back.get(), k),
                  1.0e-12) << "n " << n;
    }
}

TEST(FastCosineTransformTest, LeavesTheInputsUntouched) {
    // Arrange
    const FastCosineTransform transform(64, 32);
    DoubleBuffer samples(64);
    DoubleBuffer samplesCopy(64);
    DoubleBuffer coefficients(32);
    DoubleBuffer coefficientsCopy(32);
    DoubleBuffer output(64);
    DoubleBuffer workspace(transform.getWorkspaceSize());
    PseudoRandomSequence random(5);
    random.fill(samples.get(), 64);
    random.fill(coefficients.get(), 32);
    memcpy(samplesCopy.get(), samples.get(), sizeof(double) * 64);
    memcpy(coefficientsCopy.get(), coefficients.get(), sizeof(double) * 32);

    // Action
    transform.forward(samples.get(), output.get(), workspace.get());
    transform.inverse(coefficients.get(), output.get(), workspace.get());

    // Assert
    EXPECT_TRUE(F::sameBits(samplesCopy.get(), samples.get(), 64));
    EXPECT_TRUE(F::sameBits(coefficientsCopy.get(), coefficients.get(), 32));
}
