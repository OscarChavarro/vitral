#include <gtest/gtest.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicCoefficientLayout.h"

TEST(SphericalHarmonicCoefficientLayoutTest, HoldsBandwidthSquaredCoefficients) {
    // Action
    const SphericalHarmonicCoefficientLayout layout(32);

    // Assert
    EXPECT_EQ(32, layout.getBandwidth());
    EXPECT_EQ(1024, layout.getNumberOfCoefficients());
}

TEST(SphericalHarmonicCoefficientLayoutTest, NonNegativeOrdersComeFirstInRows) {
    // Arrange
    const int bandwidth = 16;
    const SphericalHarmonicCoefficientLayout layout(bandwidth);
    int m;
    int l;

    // Action & Assert
    for ( l = 0; l < bandwidth; l++ ) {
        EXPECT_EQ(l, layout.getIndex(0, l));
    }
    EXPECT_EQ(bandwidth, layout.getIndex(1, 1));
    for ( m = 0; m < bandwidth; m++ ) {
        for ( l = m; l + 1 < bandwidth; l++ ) {
            EXPECT_EQ(layout.getIndex(m, l) + 1, layout.getIndex(m, l + 1));
        }
        if ( m + 1 < bandwidth ) {
            EXPECT_EQ(layout.getIndex(m, bandwidth - 1) + 1,
                      layout.getIndex(m + 1, m + 1));
        }
    }
    EXPECT_EQ(bandwidth * (bandwidth + 1) / 2 - 1,
              layout.getIndex(bandwidth - 1, bandwidth - 1));
}

TEST(SphericalHarmonicCoefficientLayoutTest, NegativeOrdersFollowFromTheLowest) {
    // Arrange
    const int bandwidth = 16;
    const SphericalHarmonicCoefficientLayout layout(bandwidth);
    int m;
    int l;

    // Action & Assert
    EXPECT_EQ(layout.getIndex(bandwidth - 1, bandwidth - 1) + 1,
              layout.getIndex(1 - bandwidth, bandwidth - 1));
    for ( m = 1 - bandwidth; m < 0; m++ ) {
        for ( l = -m; l + 1 < bandwidth; l++ ) {
            EXPECT_EQ(layout.getIndex(m, l) + 1, layout.getIndex(m, l + 1));
        }
        if ( m + 1 < 0 ) {
            EXPECT_EQ(layout.getIndex(m, bandwidth - 1) + 1,
                      layout.getIndex(m + 1, -(m + 1)));
        }
    }
    EXPECT_EQ(bandwidth * bandwidth - 1, layout.getIndex(-1, bandwidth - 1));
}

TEST(SphericalHarmonicCoefficientLayoutTest, IndicesFillTheArrayExactlyOnce) {
    int bandwidth;
    int m;
    int l;
    int i;

    for ( bandwidth = 1; bandwidth <= 64; bandwidth *= 2 ) {
        // Arrange
        const SphericalHarmonicCoefficientLayout layout(bandwidth);
        const int count = layout.getNumberOfCoefficients();
        int *uses = new int[count]();

        // Action
        for ( m = 1 - bandwidth; m < bandwidth; m++ ) {
            for ( l = (m < 0 ? -m : m); l < bandwidth; l++ ) {
                const int index = layout.getIndex(m, l);
                ASSERT_GE(index, 0);
                ASSERT_LT(index, count);
                uses[index]++;
            }
        }

        // Assert
        for ( i = 0; i < count; i++ ) {
            EXPECT_EQ(1, uses[i]) << "bandwidth " << bandwidth;
        }
        delete[] uses;
    }
}
