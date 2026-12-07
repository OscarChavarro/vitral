#include <gtest/gtest.h>
#include <math.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/RootsOfUnity.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicTestFunctions.h"

static int
reverseBits(int value, int numberOfBits)
{
    int reversed = 0;
    int bit;

    for ( bit = 0; bit < numberOfBits; bit++ ) {
        reversed = (reversed << 1) | ((value >> bit) & 1);
    }
    return reversed;
}

TEST(RootsOfUnityTest, HoldsTheRootsOfOrder4096) {
    // Action
    const double *roots = RootsOfUnity::getBitReversedRoots();

    // Assert
    EXPECT_TRUE(roots != NULL);
    EXPECT_EQ(4096, RootsOfUnity::MAXIMUM_ORDER);
}

TEST(RootsOfUnityTest, AllRootsLieOnTheUnitCircle) {
    // Arrange
    const double *roots = RootsOfUnity::getBitReversedRoots();
    int k;

    for ( k = 0; k < RootsOfUnity::MAXIMUM_ORDER; k++ ) {
        // Action
        const double modulus = hypot(roots[2 * k], roots[2 * k + 1]);

        // Assert
        EXPECT_NEAR(1.0, modulus, 1.0e-15);
    }
}

TEST(RootsOfUnityTest, StartsWithTheFourthRootsInBitReversedOrder) {
    // Action
    const double *roots = RootsOfUnity::getBitReversedRoots();

    // Assert: 1, -1, i, -i
    EXPECT_EQ(1.0, roots[0]);
    EXPECT_EQ(0.0, roots[1]);
    EXPECT_EQ(-1.0, roots[2]);
    EXPECT_EQ(0.0, roots[3]);
    EXPECT_EQ(0.0, roots[4]);
    EXPECT_EQ(1.0, roots[5]);
    EXPECT_EQ(0.0, roots[6]);
    EXPECT_EQ(-1.0, roots[7]);
}

// Root k is exp(2 pi i reverse(k) / 4096), so the first n roots are the nth
// roots of unity in bit reversed order, for any power of two n
TEST(RootsOfUnityTest, RootKHasTheBitReversedExponentOfK) {
    // Arrange
    const double *roots = RootsOfUnity::getBitReversedRoots();
    const double pi = SphericalHarmonicTestFunctions::PI;
    int k;

    for ( k = 0; k < RootsOfUnity::MAXIMUM_ORDER; k++ ) {
        // Action
        const double angle = 2 * pi * reverseBits(k, 12) / 4096;

        // Assert
        EXPECT_NEAR(cos(angle), roots[2 * k], 2.0e-15) << "root " << k;
        EXPECT_NEAR(sin(angle), roots[2 * k + 1], 2.0e-15) << "root " << k;
    }
}
