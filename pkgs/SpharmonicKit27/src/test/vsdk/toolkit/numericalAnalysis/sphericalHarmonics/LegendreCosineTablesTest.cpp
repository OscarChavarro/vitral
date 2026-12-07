#include <gtest/gtest.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/EmbeddedLegendreCosineTables.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/LegendreCosineTables.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicTestFunctions.h"

typedef LegendreCosineTables T;

static int
compareDoubles(const void *a, const void *b)
{
    const double x = *(const double *)a;
    const double y = *(const double *)b;

    if ( x < y ) {
        return -1;
    }
    if ( x > y ) {
        return 1;
    }
    return 0;
}

TEST(LegendreCosineTablesTest, SupportsPowerOfTwoBandwidthsFrom4To1024) {
    int bandwidth;

    // Action & Assert
    for ( bandwidth = 4; bandwidth <= 1024; bandwidth *= 2 ) {
        EXPECT_TRUE(T::isSupportedBandwidth(bandwidth));
    }
    EXPECT_FALSE(T::isSupportedBandwidth(-4));
    EXPECT_FALSE(T::isSupportedBandwidth(0));
    EXPECT_FALSE(T::isSupportedBandwidth(2));
    EXPECT_FALSE(T::isSupportedBandwidth(24));
    EXPECT_FALSE(T::isSupportedBandwidth(2048));
    EXPECT_EQ(4, T::MINIMUM_BANDWIDTH);
    EXPECT_EQ(1024, T::MAXIMUM_BANDWIDTH);
}

TEST(LegendreCosineTablesTest, TableSizesMatchTheEmbeddedLayout) {
    // Action & Assert: sizes of the blocks of Semi_bw32.dat
    EXPECT_EQ(272, T::getTableSize(0, 32));
    EXPECT_EQ(256, T::getTableSize(1, 32));
    EXPECT_EQ(270, T::getTableSize(2, 32));
    EXPECT_EQ(32, T::getTableSize(30, 32));
    EXPECT_EQ(16, T::getTableSize(31, 32));
    EXPECT_EQ(EmbeddedLegendreCosineTables::NUMBER_OF_VALUES,
              T::getTotalSize(32));
}

TEST(LegendreCosineTablesTest, TableStartsAccumulateTheTableSizes) {
    int m;

    // Action & Assert
    EXPECT_EQ(0, T::getTableStart(0, 16));
    for ( m = 0; m < 16; m++ ) {
        EXPECT_EQ(T::getTableStart(m, 16) + T::getTableSize(m, 16),
                  T::getTableStart(m + 1, 16));
    }
    EXPECT_EQ(T::getTableStart(16, 16), T::getTotalSize(16));
}

// The forward table of order m holds P(m, m), P(m, m + 1), ... one after the
// other, getRowSize(m, l) values each
TEST(LegendreCosineTablesTest, DegreeOffsetsWalkTheForwardTable) {
    int bandwidth;
    int m;
    int l;

    for ( bandwidth = 4; bandwidth <= 128; bandwidth *= 2 ) {
        for ( m = 0; m < bandwidth; m++ ) {
            // Action & Assert
            EXPECT_EQ(0, T::getDegreeOffset(m, m));
            for ( l = m; l + 1 < bandwidth; l++ ) {
                EXPECT_EQ(T::getDegreeOffset(m, l) + T::getRowSize(m, l),
                          T::getDegreeOffset(m, l + 1));
            }
            EXPECT_EQ(T::getTableSize(m, bandwidth),
                      T::getDegreeOffset(m, bandwidth - 1) +
                      T::getRowSize(m, bandwidth - 1));
        }
    }
}

TEST(LegendreCosineTablesTest, RowSizesCountTheNonZeroCosineCoefficients) {
    // Action & Assert: P(m, l) has the cosines of the same parity as l, up
    // to l (up to l - 1 for the Gml functions of odd m)
    EXPECT_EQ(0, T::getRowSize(3, 2));
    EXPECT_EQ(1, T::getRowSize(0, 0));
    EXPECT_EQ(1, T::getRowSize(0, 1));
    EXPECT_EQ(2, T::getRowSize(0, 2));
    EXPECT_EQ(1, T::getRowSize(1, 1));
    EXPECT_EQ(1, T::getRowSize(1, 2));
    EXPECT_EQ(2, T::getRowSize(1, 3));
}

TEST(LegendreCosineTablesTest, TransposedRowSizesAddUpToTheTableSize) {
    int bandwidth;
    int m;
    int row;

    for ( bandwidth = 4; bandwidth <= 128; bandwidth *= 2 ) {
        for ( m = 0; m < bandwidth; m++ ) {
            // Arrange
            int sum = 0;

            // Action
            for ( row = 0; row < bandwidth; row++ ) {
                sum += T::getTransposedRowSize(row, m, bandwidth);
            }

            // Assert
            EXPECT_EQ(T::getTableSize(m, bandwidth), sum);
            EXPECT_EQ(0, T::getTransposedRowSize(bandwidth, m, bandwidth));
        }
    }
}

TEST(LegendreCosineTablesTest, GeneratesTablesForEverySmallBandwidth) {
    int bandwidth;
    int m;

    for ( bandwidth = 4; bandwidth <= 128; bandwidth *= 2 ) {
        // Action
        const T tables(bandwidth);

        // Assert
        EXPECT_TRUE(tables.isValid());
        EXPECT_EQ(bandwidth, tables.getBandwidth());
        EXPECT_EQ(T::getTotalSize(bandwidth), tables.getNumberOfValues());
        for ( m = 0; m < bandwidth; m++ ) {
            EXPECT_EQ(tables.getForwardTable(0) +
                      T::getTableStart(m, bandwidth),
                      tables.getForwardTable(m));
            EXPECT_EQ(tables.getInverseTable(0) +
                      T::getTableStart(m, bandwidth),
                      tables.getInverseTable(m));
        }
    }
}

// P(0, 0) is generated as the constant 1 and P(0, 1) as sqrt(3) x, whose
// cosine series are 1 and sqrt(3) T_1
TEST(LegendreCosineTablesTest, GeneratedTablesStartWithTheFirstLegendreSeries) {
    // Action
    const T tables(32);

    // Assert
    EXPECT_NEAR(1.0, tables.getForwardTable(0)[0], 1.0e-15);
    EXPECT_NEAR(sqrt(3.0), tables.getForwardTable(0)[1], 1.0e-14);
}

TEST(LegendreCosineTablesTest, GeneratedTablesAgreeWithTheEmbeddedOnes) {
    // Arrange
    const int count = EmbeddedLegendreCosineTables::NUMBER_OF_VALUES;

    // Action
    const T tables(32);

    // Assert
    EXPECT_LT(SphericalHarmonicTestFunctions::maximumDifference(
                  tables.getForwardTable(0),
                  EmbeddedLegendreCosineTables::getForwardTables(), count),
              1.0e-12);
    EXPECT_LT(SphericalHarmonicTestFunctions::maximumDifference(
                  tables.getInverseTable(0),
                  EmbeddedLegendreCosineTables::getInverseTables(), count),
              1.0e-12);
}

TEST(LegendreCosineTablesTest, CopiesTheGivenTablesExactly) {
    // Arrange
    const int count = EmbeddedLegendreCosineTables::NUMBER_OF_VALUES;

    // Action
    const T tables(32, EmbeddedLegendreCosineTables::getForwardTables(),
                   EmbeddedLegendreCosineTables::getInverseTables());

    // Assert
    ASSERT_TRUE(tables.isValid());
    EXPECT_EQ(count, tables.getNumberOfValues());
    EXPECT_NE(EmbeddedLegendreCosineTables::getForwardTables(),
              tables.getForwardTable(0));
    EXPECT_TRUE(SphericalHarmonicTestFunctions::sameBits(
                    EmbeddedLegendreCosineTables::getForwardTables(),
                    tables.getForwardTable(0), count));
    EXPECT_TRUE(SphericalHarmonicTestFunctions::sameBits(
                    EmbeddedLegendreCosineTables::getInverseTables(),
                    tables.getInverseTable(0), count));
}

TEST(LegendreCosineTablesTest, InverseTablesRearrangeTheForwardValues) {
    int m;
    int i;

    // Arrange
    const T tables(16);

    for ( m = 0; m < 16; m++ ) {
        const int size = T::getTableSize(m, 16);
        DoubleBuffer forward(size);
        DoubleBuffer inverse(size);
        memcpy(forward.get(), tables.getForwardTable(m), sizeof(double) * size);
        memcpy(inverse.get(), tables.getInverseTable(m), sizeof(double) * size);

        // Action
        qsort(forward.get(), size, sizeof(double), compareDoubles);
        qsort(inverse.get(), size, sizeof(double), compareDoubles);

        // Assert
        for ( i = 0; i < size; i++ ) {
            EXPECT_EQ(forward[i], inverse[i]) << "order " << m;
        }
    }
}

TEST(LegendreCosineTablesTest, UnsupportedBandwidthsGiveInvalidTables) {
    // Arrange
    const int bandwidths[] = {-8, 0, 2, 3, 24, 2048};
    int i;

    for ( i = 0; i < 6; i++ ) {
        // Action
        const T generated(bandwidths[i]);
        const T copied(bandwidths[i],
                       EmbeddedLegendreCosineTables::getForwardTables(),
                       EmbeddedLegendreCosineTables::getInverseTables());

        // Assert
        EXPECT_FALSE(generated.isValid());
        EXPECT_FALSE(copied.isValid());
        EXPECT_EQ(0, generated.getNumberOfValues());
        EXPECT_TRUE(generated.getForwardTable(0) == NULL);
        EXPECT_TRUE(copied.getInverseTable(0) == NULL);
    }
}

TEST(LegendreCosineTablesTest, MissingArraysGiveInvalidTables) {
    // Action
    const T withoutForward(32, NULL,
                           EmbeddedLegendreCosineTables::getInverseTables());
    const T withoutInverse(32,
                           EmbeddedLegendreCosineTables::getForwardTables(),
                           NULL);

    // Assert
    EXPECT_FALSE(withoutForward.isValid());
    EXPECT_FALSE(withoutInverse.isValid());
}

TEST(LegendreCosineTablesTest, OrdersOutOfRangeHaveNoTable) {
    // Arrange
    const T tables(8);

    // Action & Assert
    EXPECT_TRUE(tables.getForwardTable(-1) == NULL);
    EXPECT_TRUE(tables.getForwardTable(8) == NULL);
    EXPECT_TRUE(tables.getInverseTable(-1) == NULL);
    EXPECT_TRUE(tables.getInverseTable(8) == NULL);
    EXPECT_TRUE(tables.getForwardTable(7) != NULL);
}
