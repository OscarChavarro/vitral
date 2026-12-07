#include <gtest/gtest.h>
#include <math.h>
#include <string.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/FastFourierTransform.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicTestFunctions.h"

typedef SphericalHarmonicTestFunctions F;

TEST(FastFourierTransformTest, IsValidForPowersOfTwoFrom2To4096) {
    int size;

    for ( size = 2; size <= 4096; size *= 2 ) {
        // Action
        const FastFourierTransform transform(size);

        // Assert
        EXPECT_TRUE(transform.isValid()) << "size " << size;
        EXPECT_EQ(size, transform.getSize());
        EXPECT_EQ(2 * size, transform.getEvaluateWorkspaceSize());
        EXPECT_EQ(4 * size, transform.getInterpolateWorkspaceSize());
    }
}

TEST(FastFourierTransformTest, IsInvalidForOtherSizes) {
    // Arrange
    const int sizes[] = {-8, 0, 1, 3, 6, 100, 8192, 65536};
    int i;

    for ( i = 0; i < 8; i++ ) {
        // Action
        const FastFourierTransform transform(sizes[i]);

        // Assert
        EXPECT_FALSE(transform.isValid()) << "size " << sizes[i];
    }
}

TEST(FastFourierTransformTest, EvaluatesTwoCoefficientsAtBothRoots) {
    // Arrange
    const FastFourierTransform transform(2);
    const double reals[2] = {3.0, 5.0};
    const double imaginaries[2] = {1.0, -2.0};
    double realValues[2];
    double imaginaryValues[2];
    double workspace[4];

    // Action
    transform.evaluate(reals, imaginaries, realValues, imaginaryValues,
                       workspace);

    // Assert: p(1) = c0 + c1 and p(-1) = c0 - c1
    EXPECT_EQ(8.0, realValues[0]);
    EXPECT_EQ(-1.0, imaginaryValues[0]);
    EXPECT_EQ(-2.0, realValues[1]);
    EXPECT_EQ(3.0, imaginaryValues[1]);
}

// evaluate() computes v(j) = sum_k c(k) exp(+2 pi i j k / n)
TEST(FastFourierTransformTest, EvaluateMatchesTheDirectSum) {
    int size;
    int j;
    int k;

    for ( size = 4; size <= 128; size *= 2 ) {
        // Arrange
        const FastFourierTransform transform(size);
        DoubleBuffer reals(size);
        DoubleBuffer imaginaries(size);
        DoubleBuffer realValues(size);
        DoubleBuffer imaginaryValues(size);
        DoubleBuffer workspace(transform.getEvaluateWorkspaceSize());
        PseudoRandomSequence random(size);
        random.fill(reals.get(), size);
        random.fill(imaginaries.get(), size);

        // Action
        transform.evaluate(reals.get(), imaginaries.get(), realValues.get(),
                           imaginaryValues.get(), workspace.get());

        // Assert
        for ( j = 0; j < size; j++ ) {
            double realSum = 0.0;
            double imaginarySum = 0.0;
            for ( k = 0; k < size; k++ ) {
                const double angle = 2 * F::PI * j * k / size;
                realSum += reals[k] * cos(angle) - imaginaries[k] * sin(angle);
                imaginarySum += reals[k] * sin(angle) +
                    imaginaries[k] * cos(angle);
            }
            EXPECT_NEAR(realSum, realValues[j], 1.0e-12);
            EXPECT_NEAR(imaginarySum, imaginaryValues[j], 1.0e-12);
        }
    }
}

// interpolate() computes c(k) = (1 / n) sum_j v(j) exp(-2 pi i j k / n)
TEST(FastFourierTransformTest, InterpolateMatchesTheNormalizedDirectSum) {
    int size;
    int j;
    int k;

    for ( size = 2; size <= 128; size *= 2 ) {
        // Arrange
        const FastFourierTransform transform(size);
        DoubleBuffer reals(size);
        DoubleBuffer imaginaries(size);
        DoubleBuffer realCoefficients(size);
        DoubleBuffer imaginaryCoefficients(size);
        DoubleBuffer workspace(transform.getInterpolateWorkspaceSize());
        PseudoRandomSequence random(size + 7);
        random.fill(reals.get(), size);
        random.fill(imaginaries.get(), size);

        // Action
        transform.interpolate(reals.get(), imaginaries.get(),
                              realCoefficients.get(),
                              imaginaryCoefficients.get(), workspace.get());

        // Assert
        for ( k = 0; k < size; k++ ) {
            double realSum = 0.0;
            double imaginarySum = 0.0;
            for ( j = 0; j < size; j++ ) {
                const double angle = -2 * F::PI * j * k / size;
                realSum += reals[j] * cos(angle) - imaginaries[j] * sin(angle);
                imaginarySum += reals[j] * sin(angle) +
                    imaginaries[j] * cos(angle);
            }
            EXPECT_NEAR(realSum / size, realCoefficients[k], 1.0e-13);
            EXPECT_NEAR(imaginarySum / size, imaginaryCoefficients[k],
                        1.0e-13);
        }
    }
}

TEST(FastFourierTransformTest, InterpolateInvertsEvaluate) {
    int size;

    for ( size = 2; size <= 4096; size *= 2 ) {
        // Arrange
        const FastFourierTransform transform(size);
        DoubleBuffer reals(size);
        DoubleBuffer imaginaries(size);
        DoubleBuffer realValues(size);
        DoubleBuffer imaginaryValues(size);
        DoubleBuffer realBack(size);
        DoubleBuffer imaginaryBack(size);
        DoubleBuffer workspace(transform.getInterpolateWorkspaceSize());
        PseudoRandomSequence random(3 * size);
        random.fill(reals.get(), size);
        random.fill(imaginaries.get(), size);

        // Action
        transform.evaluate(reals.get(), imaginaries.get(), realValues.get(),
                           imaginaryValues.get(), workspace.get());
        transform.interpolate(realValues.get(), imaginaryValues.get(),
                              realBack.get(), imaginaryBack.get(),
                              workspace.get());

        // Assert
        EXPECT_LT(F::maximumDifference(reals.get(), realBack.get(), size),
                  1.0e-13) << "size " << size;
        EXPECT_LT(F::maximumDifference(imaginaries.get(), imaginaryBack.get(),
                                       size), 1.0e-13) << "size " << size;
    }
}

TEST(FastFourierTransformTest, ConstantSamplesHaveOnlyTheZeroFrequency) {
    // Arrange
    const FastFourierTransform transform(32);
    DoubleBuffer reals(32);
    DoubleBuffer imaginaries(32);
    DoubleBuffer realCoefficients(32);
    DoubleBuffer imaginaryCoefficients(32);
    DoubleBuffer workspace(transform.getInterpolateWorkspaceSize());
    int i;
    for ( i = 0; i < 32; i++ ) {
        reals[i] = 2.5;
        imaginaries[i] = -1.0;
    }

    // Action
    transform.interpolate(reals.get(), imaginaries.get(),
                          realCoefficients.get(), imaginaryCoefficients.get(),
                          workspace.get());

    // Assert
    EXPECT_NEAR(2.5, realCoefficients[0], 1.0e-15);
    EXPECT_NEAR(-1.0, imaginaryCoefficients[0], 1.0e-15);
    EXPECT_LT(F::maximumAbsolute(realCoefficients.get() + 1, 31), 1.0e-15);
    EXPECT_LT(F::maximumAbsolute(imaginaryCoefficients.get() + 1, 31),
              1.0e-15);
}

TEST(FastFourierTransformTest, LeavesTheInputsUntouchedAndRepeatsResults) {
    // Arrange
    const FastFourierTransform transform(64);
    DoubleBuffer reals(64);
    DoubleBuffer imaginaries(64);
    DoubleBuffer realsCopy(64);
    DoubleBuffer imaginariesCopy(64);
    DoubleBuffer first(64);
    DoubleBuffer firstImaginary(64);
    DoubleBuffer second(64);
    DoubleBuffer secondImaginary(64);
    DoubleBuffer workspace(transform.getInterpolateWorkspaceSize());
    PseudoRandomSequence random(99);
    random.fill(reals.get(), 64);
    random.fill(imaginaries.get(), 64);
    memcpy(realsCopy.get(), reals.get(), sizeof(double) * 64);
    memcpy(imaginariesCopy.get(), imaginaries.get(), sizeof(double) * 64);

    // Action
    transform.interpolate(reals.get(), imaginaries.get(), first.get(),
                          firstImaginary.get(), workspace.get());
    transform.interpolate(reals.get(), imaginaries.get(), second.get(),
                          secondImaginary.get(), workspace.get());

    // Assert
    EXPECT_TRUE(F::sameBits(realsCopy.get(), reals.get(), 64));
    EXPECT_TRUE(F::sameBits(imaginariesCopy.get(), imaginaries.get(), 64));
    EXPECT_TRUE(F::sameBits(first.get(), second.get(), 64));
    EXPECT_TRUE(F::sameBits(firstImaginary.get(), secondImaginary.get(), 64));
}
