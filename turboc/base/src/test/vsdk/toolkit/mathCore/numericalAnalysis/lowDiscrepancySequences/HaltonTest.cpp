#include <math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/CharacterizationHash.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Halton.h"

// Documented limit: dimensions 1 to 10, one prime base each
enum { MAXIMUM_DIMENSION = 10 };

static const unsigned FIRST_PRIMES[MAXIMUM_DIMENSION] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};

/**
Radical inverse from its definition [CORP1935a], [HALT1960]: the base-b digits
a_0 a_1 ... a_{K-1} of n (least significant first) mirrored about the point,
sum of a_k b^-(k + 1), as the exact fraction (sum of a_k b^(K-1-k)) / b^K

C++ port note: the cpp oracle keeps numerator and denominator in `unsigned
long long`; without a 64 bit integer they are doubles here, which hold the
same integers exactly (all below 2^53)
*/
static double
radicalInverseOracle(unsigned long n, unsigned long b) {
    unsigned long digits[32];
    int numberOfDigits = 0;
    int k;
    for ( ; n > 0; n /= b ) {
        digits[numberOfDigits] = n % b;
        numberOfDigits++;
    }
    double numerator = 0.0;
    double denominator = 1.0;
    for ( k = 0; k < numberOfDigits; k++ ) {
        numerator = numerator * (double)b + (double)digits[k];
        denominator *= (double)b;
    }
    return numerator / denominator;
}

TEST(HaltonTest, given_everyDimension_when_constructed_then_basesAreTheFirstPrimes) {
    int dimension;
    int i;
    for ( dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
        // 1. Arrange and 2. Action
        const Halton halton(dimension);

        // 3. Assert
        EXPECT_EQ(halton.getDimension(), dimension);
        for ( i = 0; i < dimension; i++ ) {
            EXPECT_EQ(halton.getBase(i), FIRST_PRIMES[i]);
        }
    }
}

/**
C++ port note: the last indices below 2^32 are counted with k (the cpp loop
ends when its 32 bit unsigned index wraps to 0, and `unsigned long` may have
64 bits)
*/
TEST(HaltonTest, given_maximumDimension_when_coordinatesRequested_then_matchRadicalInverseDefinition) {
    // 1. Arrange
    const Halton halton(MAXIMUM_DIMENSION);
    long wrong = 0;
    unsigned long index;
    unsigned long k;
    int i;

    // 2. Action
    for ( index = 0; index < 100000UL; index++ ) {
        for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            if ( halton.getCoordinate(index, i) != radicalInverseOracle(index, FIRST_PRIMES[i]) ) {
                wrong++;
            }
        }
    }
    for ( k = 0; k <= 1000UL; k++ ) {
        index = 4294967295UL - 1000UL + k;
        for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            if ( halton.getCoordinate(index, i) != radicalInverseOracle(index, FIRST_PRIMES[i]) ) {
                wrong++;
            }
        }
    }

    // 3. Assert
    EXPECT_EQ(wrong, 0L);
}

TEST(HaltonTest, given_anyIndex_when_pointRequested_then_equalsItsCoordinates) {
    // 1. Arrange
    const Halton halton(MAXIMUM_DIMENSION);
    double x[MAXIMUM_DIMENSION];
    unsigned long index;
    int i;

    for ( index = 0; index < 5000UL; index += 7 ) {
        // 2. Action
        halton.getPoint(index, x);

        // 3. Assert
        for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            ASSERT_EQ(x[i], halton.getCoordinate(index, i));
        }
    }
}

// Van der Corput property: the first b^k points are the b^k multiples of
// b^-k in [0, 1), one each (rounded to the nearest multiple: the doubles are
// those fractions up to rounding)
TEST(HaltonTest, given_everyBase_when_firstPowerOfBasePoints_then_oneInEachCell) {
    // 1. Arrange
    const Halton halton(MAXIMUM_DIMENSION);
    static int hits[4096];
    unsigned long index;
    unsigned long c;
    int i;

    for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        const unsigned long b = halton.getBase(i);
        unsigned long cells = 1;
        while ( cells * b <= 4096 ) {
            cells *= b;
        }
        for ( c = 0; c < cells; c++ ) {
            hits[c] = 0;
        }

        // 2. Action
        for ( index = 0; index < cells; index++ ) {
            hits[(unsigned long)floor(halton.getCoordinate(index, i) * cells + 0.5)]++;
        }

        // 3. Assert
        for ( c = 0; c < cells; c++ ) {
            ASSERT_EQ(hits[c], 1);
        }
    }
}

/**
Hash of the 4D points for the indices below 2^20 and the last ones below
2^31 - 1, from the static implementation before the immutable redesign.
C++ port note: the 64 bit constant of the cpp test as its high and low 32 bits
*/
TEST(HaltonTest, given_dimension4_when_pointsHashed_then_matchPreRedesignOutput) {
    // 1. Arrange
    const Halton halton(4);
    CharacterizationHash hash;
    double x[4];
    unsigned long index;
    int i;

    // 2. Action
    for ( index = 0; index < (1UL << 20); index++ ) {
        halton.getPoint(index, x);
        for ( i = 0; i < 4; i++ ) {
            hash.addDouble(x[i]);
        }
    }
    for ( index = 2147483647UL - 1000UL; index <= 2147483646UL; index++ ) {
        halton.getPoint(index, x);
        for ( i = 0; i < 4; i++ ) {
            hash.addDouble(x[i]);
        }
    }

    // 3. Assert: 0xef2e33785d02e294
    EXPECT_TRUE(hash.matches(0x6a3d3095UL, 0x9fa67f42UL));
}

TEST(HaltonTest, given_invalidDimension_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(FALSE);
    Logger::setWithFatalExceptions(TRUE);

    // 2. Action and 3. Assert
    EXPECT_THROW(Halton(0), VSDKFatalException);
    EXPECT_THROW(Halton(MAXIMUM_DIMENSION + 1), VSDKFatalException);
}

/**
Edge indices, from the definition: index 0 is the origin; index b^k has the
single digit 1 at position k, so it gives b^-(k+1); the largest index
2^32 - 1 has 32 binary digits 1, so in base 2 it gives 1 - 2^-32, and
every coordinate stays below 1

C++ port note: the `unsigned long long` power of the cpp test is a double
(an exact integer below 2^37)
*/
TEST(HaltonTest, given_edgeIndices_when_coordinatesRequested_then_matchRadicalInverseDefinition) {
    // 1. Arrange
    const Halton halton(MAXIMUM_DIMENSION);
    const unsigned long largest = 4294967295UL;
    double power;
    int i;

    for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        const unsigned b = FIRST_PRIMES[i];

        // 2. Action and 3. Assert
        EXPECT_EQ(halton.getCoordinate(0, i), 0.0);
        // b^(k+1) < 2^37 is an exact double, so 1 / b^(k+1) is rounded once
        for ( power = 1.0; power <= (double)largest; power *= b ) {
            if ( !EXPECT_EQ(halton.getCoordinate((unsigned long)power, i), 1.0 / (power * b)) ) {
                printf("base %u index %.0f\n", b, power);
            }
        }
        EXPECT_LT(halton.getCoordinate(largest, i), 1.0);
    }
    EXPECT_EQ(halton.getCoordinate(largest, 0), 1.0 - 1.0 / 4294967296.0);
}

/**
Van der Corput stratification of any aligned block: the b^k indices
j b^k .. (j + 1) b^k - 1 share the digits from position k up, so their
coordinates are the b^k multiples of b^-k plus one same offset below b^-k
*/
TEST(HaltonTest, given_everyBase_when_alignedBlockOfPowerOfBasePoints_then_oneInEachCell) {
    // 1. Arrange
    const Halton halton(MAXIMUM_DIMENSION);
    static int hits[4096];
    unsigned long index;
    unsigned long c;
    int i;

    for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        const unsigned long b = halton.getBase(i);
        unsigned long cells = 1;
        while ( cells * b <= 4096 ) {
            cells *= b;
        }
        const unsigned long first = 123457UL * cells;
        for ( c = 0; c < cells; c++ ) {
            hits[c] = 0;
        }

        // 2. Action
        for ( index = first; index < first + cells; index++ ) {
            // The coordinate is h / b^K rounded once: a cell boundary is either
            // hit exactly (up to rounding) or missed by at least b^-K cells
            hits[(unsigned long)floor(halton.getCoordinate(index, i) * cells + 1.0e-9)]++;
        }

        // 3. Assert
        for ( c = 0; c < cells; c++ ) {
            ASSERT_EQ(hits[c], 1);
        }
    }
}

/**
[HALT1960]: the first 2^a 3^b points of the 2D sequence (bases 2 and 3) put
one point in each box [p 2^-a, (p + 1) 2^-a) x [q 3^-b, (q + 1) 3^-b): the
box of index n is given by n mod 2^a and n mod 3^b (Chinese remainder theorem)
*/
TEST(HaltonTest, given_firstTwoCoordinates_when_firstProductOfPowersPoints_then_oneInEachBox) {
    // 1. Arrange
    const Halton halton(2);
    static int hits[32 * 27];
    unsigned a;
    unsigned b;
    unsigned k;
    unsigned long index;
    unsigned long c;

    for ( a = 0; a <= 5; a++ ) {
        for ( b = 0; b <= 3; b++ ) {
            const unsigned long cells2 = 1UL << a;
            unsigned long cells3 = 1;
            for ( k = 0; k < b; k++ ) {
                cells3 *= 3;
            }
            for ( c = 0; c < cells2 * cells3; c++ ) {
                hits[c] = 0;
            }

            // 2. Action
            for ( index = 0; index < cells2 * cells3; index++ ) {
                double x[2];
                halton.getPoint(index, x);
                const unsigned long p = (unsigned long)floor(x[0] * cells2);
                const unsigned long q = (unsigned long)floor(x[1] * cells3 + 1.0e-9);
                hits[p * cells3 + q]++;
            }

            // 3. Assert
            for ( c = 0; c < cells2 * cells3; c++ ) {
                ASSERT_EQ(hits[c], 1);
            }
        }
    }
}

TEST(HaltonTest, given_dimensionBelowMaximum_when_pointRequested_then_onlyDimensionCoordinatesWritten) {
    int dimension;
    int i;
    for ( dimension = 1; dimension < MAXIMUM_DIMENSION; dimension++ ) {
        // 1. Arrange
        const Halton halton(dimension);
        double x[MAXIMUM_DIMENSION];
        for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            x[i] = -1.0;
        }

        // 2. Action
        halton.getPoint(12345, x);

        // 3. Assert
        for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            if ( i < dimension ) {
                EXPECT_EQ(x[i], radicalInverseOracle(12345, FIRST_PRIMES[i]));
            } else {
                EXPECT_EQ(x[i], -1.0);
            }
        }
    }
}

// When fatal errors neither exit nor throw, an invalid dimension gives the 1D sequence
TEST(HaltonTest, given_invalidDimension_when_fatalErrorReturns_then_dimensionOne) {
    // 1. Arrange
    Logger::setWithSystemExit(FALSE);
    Logger::setWithFatalExceptions(FALSE);
    const int dimensions[3] = {-1, 0, MAXIMUM_DIMENSION + 1};
    int d;

    for ( d = 0; d < 3; d++ ) {
        // 2. Action
        const Halton halton(dimensions[d]);

        // 3. Assert
        EXPECT_EQ(halton.getDimension(), 1);
    }
    Logger::setWithFatalExceptions(TRUE);
}

VITRAL_TEST_MAIN()
