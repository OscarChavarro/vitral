#include <gtest/gtest.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/OurPermutation.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicTestFunctions.h"

TEST(OurPermutationTest, HasEverySizeFrom4To4096) {
    int size;

    for ( size = 4; size <= 4096; size *= 2 ) {
        // Action & Assert
        EXPECT_TRUE(OurPermutation::getPermutation(size) != NULL);
    }
    EXPECT_EQ(4, OurPermutation::MINIMUM_SIZE);
    EXPECT_EQ(4096, OurPermutation::MAXIMUM_SIZE);
}

TEST(OurPermutationTest, HasNoOtherSizes) {
    // Arrange
    const int sizes[] = {-4, 0, 1, 2, 6, 12, 8192};
    int i;

    for ( i = 0; i < 7; i++ ) {
        // Action & Assert
        EXPECT_TRUE(OurPermutation::getPermutation(sizes[i]) == NULL);
    }
}

TEST(OurPermutationTest, KeepsTheSmallestOriginalTables) {
    // Action
    const int *four = OurPermutation::getPermutation(4);
    const int *eight = OurPermutation::getPermutation(8);
    const int expectedFour[] = {0, 3, 2, 1};
    const int expectedEight[] = {0, 7, 4, 3, 2, 5, 6, 1};
    int i;

    // Assert
    for ( i = 0; i < 4; i++ ) {
        EXPECT_EQ(expectedFour[i], four[i]);
    }
    for ( i = 0; i < 8; i++ ) {
        EXPECT_EQ(expectedEight[i], eight[i]);
    }
}

TEST(OurPermutationTest, EveryTableIsASelfInvertingPermutation) {
    int size;
    int i;

    for ( size = 4; size <= 4096; size *= 2 ) {
        // Arrange
        const int *permutation = OurPermutation::getPermutation(size);
        bool *seen = new bool[size]();

        for ( i = 0; i < size; i++ ) {
            // Assert
            ASSERT_GE(permutation[i], 0);
            ASSERT_LT(permutation[i], size);
            EXPECT_FALSE(seen[permutation[i]]);
            seen[permutation[i]] = true;
            EXPECT_EQ(i, permutation[permutation[i]]);
        }
        delete[] seen;
    }
}

TEST(OurPermutationTest, PermuteAppliesTheTableAndUndoesItself) {
    // Arrange
    DoubleBuffer data(64);
    DoubleBuffer permuted(64);
    DoubleBuffer restored(64);
    const int *permutation = OurPermutation::getPermutation(64);
    PseudoRandomSequence(1).fill(data.get(), 64);
    int i;

    // Action
    const bool first = OurPermutation::permute(data.get(), permuted.get(), 64);
    const bool second =
        OurPermutation::permute(permuted.get(), restored.get(), 64);

    // Assert
    EXPECT_TRUE(first);
    EXPECT_TRUE(second);
    for ( i = 0; i < 64; i++ ) {
        EXPECT_EQ(data[permutation[i]], permuted[i]);
        EXPECT_EQ(data[i], restored[i]);
    }
}

TEST(OurPermutationTest, PermuteRejectsUnsupportedSizes) {
    // Arrange
    const double data[6] = {1, 2, 3, 4, 5, 6};
    double result[6] = {-1, -1, -1, -1, -1, -1};
    int i;

    // Action
    const bool permuted = OurPermutation::permute(data, result, 6);

    // Assert
    EXPECT_FALSE(permuted);
    for ( i = 0; i < 6; i++ ) {
        EXPECT_EQ(-1.0, result[i]);
    }
}
