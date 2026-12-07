#include <gtest/gtest.h>
#include <math.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/EmbeddedLegendreCosineTables.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/LegendreCosineTables.h"

TEST(EmbeddedLegendreCosineTablesTest, DescribesTheBandwidth32Tables) {
    // Action & Assert
    EXPECT_EQ(32, EmbeddedLegendreCosineTables::BANDWIDTH);
    EXPECT_EQ(LegendreCosineTables::getTotalSize(32),
              EmbeddedLegendreCosineTables::NUMBER_OF_VALUES);
    EXPECT_TRUE(EmbeddedLegendreCosineTables::getForwardTables() != NULL);
    EXPECT_TRUE(EmbeddedLegendreCosineTables::getInverseTables() != NULL);
}

TEST(EmbeddedLegendreCosineTablesTest, KeepsTheValuesOfTheOriginalDataFiles) {
    // Action
    const double *forward = EmbeddedLegendreCosineTables::getForwardTables();
    const double *inverse = EmbeddedLegendreCosineTables::getInverseTables();
    const int last = EmbeddedLegendreCosineTables::NUMBER_OF_VALUES - 1;

    // Assert: first values of Semi_bw32.dat and InvSemi_bw32.dat
    EXPECT_EQ(1.0, forward[0]);
    EXPECT_EQ(1.7320508075688763, forward[1]);
    EXPECT_EQ(0.55901699437494567, forward[2]);
    EXPECT_EQ(1.0, inverse[0]);
    EXPECT_TRUE(forward[last] != 0.0);
    EXPECT_TRUE(inverse[last] != 0.0);
}

TEST(EmbeddedLegendreCosineTablesTest, AllValuesAreFinite) {
    int i;

    // Arrange
    const double *forward = EmbeddedLegendreCosineTables::getForwardTables();
    const double *inverse = EmbeddedLegendreCosineTables::getInverseTables();

    for ( i = 0; i < EmbeddedLegendreCosineTables::NUMBER_OF_VALUES; i++ ) {
        // Action & Assert
        EXPECT_TRUE(isfinite(forward[i])) << "forward " << i;
        EXPECT_TRUE(isfinite(inverse[i])) << "inverse " << i;
    }
}
