#include <gtest/gtest.h>
#include <math.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/ChebyshevSupermoduli.h"

TEST(ChebyshevSupermoduliTest, HasEveryLevelFrom2To4096) {
    int levelSize;

    for ( levelSize = 2; levelSize <= 4096; levelSize *= 2 ) {
        // Action & Assert
        EXPECT_TRUE(ChebyshevSupermoduli::getSupermoduli(levelSize) != NULL)
            << "level " << levelSize;
    }
    EXPECT_EQ(4096, ChebyshevSupermoduli::MAXIMUM_LEVEL_SIZE);
}

TEST(ChebyshevSupermoduliTest, HasNoOtherLevels) {
    // Arrange
    const int sizes[] = {-2, 0, 1, 3, 6, 100, 8192};
    int i;

    for ( i = 0; i < 7; i++ ) {
        // Action & Assert
        EXPECT_TRUE(ChebyshevSupermoduli::getSupermoduli(sizes[i]) == NULL);
    }
}

TEST(ChebyshevSupermoduliTest, ConsecutivePairsHaveOppositeValues) {
    int levelSize;
    int i;

    for ( levelSize = 2; levelSize <= 4096; levelSize *= 2 ) {
        // Arrange
        const double *moduli = ChebyshevSupermoduli::getSupermoduli(levelSize);

        for ( i = 0; i < levelSize; i += 2 ) {
            // Assert
            EXPECT_NEAR(-moduli[i], moduli[i + 1], 1.0e-14);
        }
    }
}

TEST(ChebyshevSupermoduliTest, ValuesAreCosines) {
    int levelSize;
    int i;

    for ( levelSize = 2; levelSize <= 4096; levelSize *= 2 ) {
        // Arrange
        const double *moduli = ChebyshevSupermoduli::getSupermoduli(levelSize);

        for ( i = 0; i < levelSize; i++ ) {
            // Assert
            EXPECT_LE(fabs(moduli[i]), 1.0);
        }
    }
}

TEST(ChebyshevSupermoduliTest, FirstLevelIsTheCosineOfAQuarterTurn) {
    // Action
    const double *moduli = ChebyshevSupermoduli::getSupermoduli(2);

    // Assert
    EXPECT_NEAR(-sqrt(0.5), moduli[0], 1.0e-15);
    EXPECT_NEAR(sqrt(0.5), moduli[1], 1.0e-15);
}
