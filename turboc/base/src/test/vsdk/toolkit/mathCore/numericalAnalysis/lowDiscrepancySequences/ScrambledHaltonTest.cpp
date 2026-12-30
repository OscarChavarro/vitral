#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/ScrambledHalton.h"

// Documented limit: dimensions 1 to 10, one prime base each
enum { MAXIMUM_DIMENSION = 10 };

static const unsigned FIRST_PRIMES[MAXIMUM_DIMENSION] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};

/**
Folded radical inverse: digit a_m of the index in base b becomes
(a_m + m) mod b before mirroring, for the K digits m = 0 .. K - 1 that the
largest index 2^32 - 1 has in base b (zeros past the most significant digit
of the index included). The point is the exact fraction
(sum of folded a_m b^(K-1-m)) / b^K, rounded once

C++ port note: the cpp oracle keeps the power and the numerator in `unsigned
long long`; without a 64 bit integer they are doubles here, which hold the
same integers exactly (all below 2^53)
*/
static double
foldedRadicalInverseOracle(unsigned long n, unsigned long b) {
    // K: smallest power of b above 2^32 - 1
    int digits = 0;
    double power = 1.0;
    unsigned long digitsOfIndex[32];
    int m;
    while ( power <= 4294967295.0 ) {
        power *= (double)b;
        digits++;
    }
    for ( m = 0; m < digits; m++, n /= b ) {
        digitsOfIndex[m] = n % b;
    }
    double numerator = 0.0;
    for ( m = 0; m < digits; m++ ) {
        numerator = numerator * (double)b + (double)((digitsOfIndex[m] + (unsigned long)m) % b);
    }
    return numerator / power;
}

/** The checks of one index; FALSE (and the failure reported) when one fails */
static BOOLEAN
checkFoldedIndex(const ScrambledHalton &scrambledHalton, unsigned long index) {
    double x[MAXIMUM_DIMENSION];
    int i;

    // 2. Action
    scrambledHalton.getPoint(index, x);

    // 3. Assert
    for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        if ( !EXPECT_EQ(x[i], foldedRadicalInverseOracle(index, FIRST_PRIMES[i])) ||
             !EXPECT_GE(x[i], 0.0) || !EXPECT_LT(x[i], 1.0) ) {
            printf("index %lu coordinate %d\n", index, i);
            return FALSE;
        }
    }
    return TRUE;
}

TEST(ScrambledHaltonTest, given_everyDimension_when_constructed_then_dimensionKept) {
    int dimension;
    for ( dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
        // 1. Arrange and 2. Action
        const ScrambledHalton scrambledHalton(dimension);

        // 3. Assert
        EXPECT_EQ(scrambledHalton.getDimension(), dimension);
    }
}

/**
C++ port note: the last indices below 2^32 are counted with k (the cpp loop
ends when its 32 bit unsigned index wraps to 0, and `unsigned long` may have
64 bits)
*/
TEST(ScrambledHaltonTest, given_maximumDimension_when_pointsGenerated_then_matchFoldedRadicalInverse) {
    // 1. Arrange
    const ScrambledHalton scrambledHalton(MAXIMUM_DIMENSION);
    unsigned long index;
    unsigned long k;

    for ( index = 0; index < 100000UL; index++ ) {
        if ( !checkFoldedIndex(scrambledHalton, index) ) {
            return;
        }
    }
    for ( k = 0; k <= 1000UL; k++ ) {
        if ( !checkFoldedIndex(scrambledHalton, 4294967295UL - 1000UL + k) ) {
            return;
        }
    }
}

/**
A digit permutation per position, applied to a fixed number of digits, keeps
the first b^k points one in each interval [c b^-k, (c + 1) b^-k): each is a
distinct multiple of b^-k plus the same shift, below b^-k, from the folded
zeros of the positions k and above
*/
TEST(ScrambledHaltonTest, given_everyCoordinate_when_firstPowerOfBasePoints_then_oneInEachCell) {
    // 1. Arrange
    const ScrambledHalton scrambledHalton(MAXIMUM_DIMENSION);
    static int hits[4096];
    unsigned long index;
    unsigned long c;
    int i;

    for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        const unsigned long b = FIRST_PRIMES[i];
        unsigned long cells = 1;
        while ( cells * b <= 4096 ) {
            cells *= b;
        }
        for ( c = 0; c < cells; c++ ) {
            hits[c] = 0;
        }

        // 2. Action
        for ( index = 0; index < cells; index++ ) {
            double x[MAXIMUM_DIMENSION];
            scrambledHalton.getPoint(index, x);
            hits[(unsigned long)(x[i] * cells)]++;
        }

        // 3. Assert
        for ( c = 0; c < cells; c++ ) {
            ASSERT_EQ(hits[c], 1);
        }
    }
}

// The folding must not stop at the most significant nonzero digit: in base
// 2 the indices 0 and 2 (digits 0 and 01, folded 0 and 00) would both give
// 0
TEST(ScrambledHaltonTest, given_base2_when_indices0And2_then_differentPoints) {
    // 1. Arrange
    const ScrambledHalton scrambledHalton(1);
    double x0[1];
    double x2[1];

    // 2. Action
    scrambledHalton.getPoint(0, x0);
    scrambledHalton.getPoint(2, x2);

    // 3. Assert
    EXPECT_NE(x0[0], x2[0]);
    EXPECT_GT(x0[0], 0.0);
}

TEST(ScrambledHaltonTest, given_invalidDimension_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(FALSE);
    Logger::setWithFatalExceptions(TRUE);

    // 2. Action and 3. Assert
    EXPECT_THROW(ScrambledHalton(0), VSDKFatalException);
    EXPECT_THROW(ScrambledHalton(MAXIMUM_DIMENSION + 1), VSDKFatalException);
}

TEST(ScrambledHaltonTest, given_dimensionBelowMaximum_when_pointRequested_then_onlyDimensionCoordinatesWritten) {
    int dimension;
    int i;
    for ( dimension = 1; dimension < MAXIMUM_DIMENSION; dimension++ ) {
        // 1. Arrange
        const ScrambledHalton scrambledHalton(dimension);
        double x[MAXIMUM_DIMENSION];
        for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            x[i] = -1.0;
        }

        // 2. Action
        scrambledHalton.getPoint(12345, x);

        // 3. Assert
        for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            if ( i < dimension ) {
                EXPECT_EQ(x[i], foldedRadicalInverseOracle(12345, FIRST_PRIMES[i]));
            } else {
                EXPECT_EQ(x[i], -1.0);
            }
        }
    }
}

// When fatal errors neither exit nor throw, an invalid dimension gives the 1D sequence in base 2
TEST(ScrambledHaltonTest, given_invalidDimension_when_fatalErrorReturns_then_dimensionOne) {
    // 1. Arrange
    Logger::setWithSystemExit(FALSE);
    Logger::setWithFatalExceptions(FALSE);
    const int dimensions[3] = {-1, 0, MAXIMUM_DIMENSION + 1};
    int d;

    for ( d = 0; d < 3; d++ ) {
        // 2. Action
        const ScrambledHalton scrambledHalton(dimensions[d]);
        double x[1];
        scrambledHalton.getPoint(777, x);

        // 3. Assert
        EXPECT_EQ(scrambledHalton.getDimension(), 1);
        EXPECT_EQ(x[0], foldedRadicalInverseOracle(777, 2));
    }
    Logger::setWithFatalExceptions(TRUE);
}

VITRAL_TEST_MAIN()
