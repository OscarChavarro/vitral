#include <gtest/gtest.h>
#include <string.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/FastFourierTransform.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/GridFourierTransform.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicTestFunctions.h"

typedef SphericalHarmonicTestFunctions F;

TEST(GridFourierTransformTest, IsValidForTheFourierTransformSizes) {
    // Action
    const GridFourierTransform valid(64);
    const GridFourierTransform invalid(48);

    // Assert
    EXPECT_TRUE(valid.isValid());
    EXPECT_EQ(64, valid.getSize());
    EXPECT_EQ(256, valid.getWorkspaceSize());
    EXPECT_FALSE(invalid.isValid());
}

TEST(GridFourierTransformTest, TransposeSwapsRowsAndColumns) {
    // Arrange
    double array[16];
    int i;
    int j;
    for ( i = 0; i < 16; i++ ) {
        array[i] = i;
    }

    // Action
    GridFourierTransform::transpose(array, 4);

    // Assert
    for ( i = 0; i < 4; i++ ) {
        for ( j = 0; j < 4; j++ ) {
            EXPECT_EQ(j * 4 + i, array[i * 4 + j]);
        }
    }
}

TEST(GridFourierTransformTest, TransposeTwiceRestoresTheArray) {
    // Arrange
    DoubleBuffer array(64 * 64);
    DoubleBuffer copy(64 * 64);
    PseudoRandomSequence(4).fill(array.get(), 64 * 64);
    memcpy(copy.get(), array.get(), sizeof(double) * 64 * 64);

    // Action
    GridFourierTransform::transpose(array.get(), 64);
    GridFourierTransform::transpose(array.get(), 64);

    // Assert
    EXPECT_TRUE(F::sameBits(copy.get(), array.get(), 64 * 64));
}

TEST(GridFourierTransformTest, ForwardTransformsEachRowAndTransposes) {
    // Arrange
    const int size = 16;
    const GridFourierTransform grid(size);
    const FastFourierTransform row(size);
    DoubleBuffer reals(size * size);
    DoubleBuffer imaginaries(size * size);
    DoubleBuffer realMatrix(size * size);
    DoubleBuffer imaginaryMatrix(size * size);
    DoubleBuffer realRow(size);
    DoubleBuffer imaginaryRow(size);
    DoubleBuffer workspace(grid.getWorkspaceSize());
    PseudoRandomSequence random(8);
    int i;
    int j;
    random.fill(reals.get(), size * size);
    random.fill(imaginaries.get(), size * size);

    // Action
    grid.forward(reals.get(), imaginaries.get(), realMatrix.get(),
                 imaginaryMatrix.get(), workspace.get());

    // Assert
    for ( i = 0; i < size; i++ ) {
        row.interpolate(reals.get() + i * size, imaginaries.get() + i * size,
                        realRow.get(), imaginaryRow.get(), workspace.get());
        for ( j = 0; j < size; j++ ) {
            EXPECT_EQ(realRow[j], realMatrix[j * size + i]);
            EXPECT_EQ(imaginaryRow[j], imaginaryMatrix[j * size + i]);
        }
    }
}

TEST(GridFourierTransformTest, ConstantRowsHaveOnlyTheZeroOrder) {
    // Arrange
    const int size = 32;
    const GridFourierTransform grid(size);
    DoubleBuffer reals(size * size);
    DoubleBuffer imaginaries(size * size);
    DoubleBuffer realMatrix(size * size);
    DoubleBuffer imaginaryMatrix(size * size);
    DoubleBuffer workspace(grid.getWorkspaceSize());
    int i;
    int j;
    for ( i = 0; i < size; i++ ) {
        for ( j = 0; j < size; j++ ) {
            reals[i * size + j] = i + 1.0;
        }
    }

    // Action
    grid.forward(reals.get(), imaginaries.get(), realMatrix.get(),
                 imaginaryMatrix.get(), workspace.get());

    // Assert
    for ( i = 0; i < size; i++ ) {
        EXPECT_NEAR(i + 1.0, realMatrix[i], 1.0e-14);
    }
    EXPECT_LT(F::maximumAbsolute(realMatrix.get() + size, size * (size - 1)),
              1.0e-13);
    EXPECT_LT(F::maximumAbsolute(imaginaryMatrix.get(), size * size), 1.0e-13);
}

TEST(GridFourierTransformTest, InverseUndoesTheTransposedForward) {
    // Arrange
    const int size = 64;
    const GridFourierTransform grid(size);
    DoubleBuffer reals(size * size);
    DoubleBuffer imaginaries(size * size);
    DoubleBuffer realMatrix(size * size);
    DoubleBuffer imaginaryMatrix(size * size);
    DoubleBuffer realBack(size * size);
    DoubleBuffer imaginaryBack(size * size);
    DoubleBuffer workspace(grid.getWorkspaceSize());
    PseudoRandomSequence random(16);
    random.fill(reals.get(), size * size);
    random.fill(imaginaries.get(), size * size);

    // Action
    grid.forward(reals.get(), imaginaries.get(), realMatrix.get(),
                 imaginaryMatrix.get(), workspace.get());
    GridFourierTransform::transpose(realMatrix.get(), size);
    GridFourierTransform::transpose(imaginaryMatrix.get(), size);
    grid.inverse(realMatrix.get(), imaginaryMatrix.get(), realBack.get(),
                 imaginaryBack.get(), workspace.get());

    // Assert
    EXPECT_LT(F::maximumDifference(reals.get(), realBack.get(), size * size),
              1.0e-14);
    EXPECT_LT(F::maximumDifference(imaginaries.get(), imaginaryBack.get(),
                                   size * size), 1.0e-14);
}
