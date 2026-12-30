#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/CharacterizationHash.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Faure.h"

// Documented limits of Faure: dimensions 1 to 10, indices seed + skip + 1 up to 2^31 - 1
enum { MAXIMUM_DIMENSION = 10 };
static const long MAXIMUM_INDEX = 2147483647L;

/**
Independent oracle for the Faure sequences, written from the definitions with
exact integer arithmetic modulo the base p:
- original Faure [FAUR1982]: generator matrix of coordinate i is
  C_i[j][k] = binomial(k, j) * i^(k - j) mod p for k >= j, 0 below the diagonal;
- generalized Faure [TEZU1995, pp. 179-180]: C_i = P^i (P^i)^T mod p, with P
  the lower triangular Pascal matrix, that is
  C_i[m][n] = sum over q <= min(m, n) of binomial(m, q) binomial(n, q) i^(m + n - 2q).
The digits a_k of the index n give the digits y_j = sum over k of C_i[j][k] a_k mod p
of coordinate i, and the point is sum over j of y_j p^-(j + 1), evaluated with
the same Horner order as the generator, so equal digits give bit-identical doubles.

C++ port notes: the entries are below p <= 11, so they are kept as int (the
products below 11^3) and the generator matrices are allocated on the heap
(dimension x 31 x 31 entries); the `long long` of the cpp oracle are long
where the values pass 16 bits; point writes into an array instead of
returning a vector
*/
class FaureOracle {
  public:
    FaureOracle(BOOLEAN generalized, int dimension):
        generalized(generalized), dimension(dimension), base(smallestPrimeAtLeast(dimension)),
        skip(integerPower(base, 4) - 1), numberOfDigits(digitsInBase(MAXIMUM_INDEX, base)), generator(0) {
        int m;
        int q;
        int i;
        int j;
        int k;
        for ( m = 0; m < MAXIMUM_DIGITS; m++ ) {
            for ( q = 0; q < MAXIMUM_DIGITS; q++ ) {
                binomial[m][q] = 0;
            }
        }
        for ( m = 0; m < numberOfDigits; m++ ) {
            binomial[m][0] = 1;
            for ( q = 1; q <= m; q++ ) {
                binomial[m][q] = (binomial[m - 1][q - 1] + binomial[m - 1][q]) % base;
            }
        }
        generator = new int[dimension * numberOfDigits * numberOfDigits];
        for ( i = 0; i < dimension; i++ ) {
            for ( j = 0; j < numberOfDigits; j++ ) {
                for ( k = 0; k < numberOfDigits; k++ ) {
                    generator[(i * numberOfDigits + j) * numberOfDigits + k] = entry(i, j, k);
                }
            }
        }
    }

    ~FaureOracle() {
        delete[] generator;
    }

    int getBase() const {
        return base;
    }

    long getSkip() const {
        return skip;
    }

    /**
    Point number `seed` of the sequence as the generator numbers it: the
    generator drops the first `skip` + 1 elements (index = seed + skip + 1).
    Indices go up to MAXIMUM_INDEX, so they have at most as many digits as it
    */
    void point(long seed, double x[]) const {
        int digits[MAXIMUM_DIGITS];
        long remaining = seed + skip + 1;
        int i;
        int j;
        int k;
        for ( k = 0; k < numberOfDigits; k++ ) {
            digits[k] = (int)(remaining % base);
            remaining /= base;
        }
        for ( i = 0; i < dimension; i++ ) {
            double horner = 0.0;
            for ( j = numberOfDigits - 1; j >= 0; j-- ) {
                const int *row = generator + (i * numberOfDigits + j) * numberOfDigits;
                int y = 0;
                for ( k = 0; k < numberOfDigits; k++ ) {
                    y = (y + row[k] * digits[k]) % base;
                }
                horner = horner / base + (double)y;
            }
            x[i] = horner / base;
        }
    }

  private:
    enum { MAXIMUM_DIGITS = 31 };

    BOOLEAN generalized;
    int dimension;
    int base;
    long skip;
    int numberOfDigits;
    int binomial[MAXIMUM_DIGITS][MAXIMUM_DIGITS];
    int *generator;

    // Not copyable: owns the generator matrices
    FaureOracle(const FaureOracle &other);
    FaureOracle &operator=(const FaureOracle &other);

    int powerModBase(int b, int e) const {
        int r = 1;
        int t;
        for ( t = 0; t < e; t++ ) {
            r = (r * b) % base;
        }
        return r;
    }

    int entry(int i, int j, int k) const {
        int c = 0;
        int q;
        int last;
        if ( !generalized ) {
            return k >= j ? (binomial[k][j] * powerModBase(i, k - j)) % base : 0;
        }
        last = j < k ? j : k;
        for ( q = 0; q <= last; q++ ) {
            c = (c + binomial[j][q] * binomial[k][q] % base * powerModBase(i, j + k - 2 * q)) % base;
        }
        return c;
    }

    static int smallestPrimeAtLeast(int n) {
        int p = n < 2 ? 2 : n;
        int d;
        for ( ;; p++ ) {
            BOOLEAN isPrime = TRUE;
            for ( d = 2; d * d <= p; d++ ) {
                if ( p % d == 0 ) {
                    isPrime = FALSE;
                }
            }
            if ( isPrime ) {
                return p;
            }
        }
    }

    static long integerPower(long b, int e) {
        long r = 1;
        int t;
        for ( t = 0; t < e; t++ ) {
            r *= b;
        }
        return r;
    }

    static int digitsInBase(long n, long b) {
        int count = 0;
        while ( n > 0 ) {
            count++;
            n /= b;
        }
        return count;
    }
};

static FaureVariant::Value
variantOf(int generalized) {
    return generalized ? FaureVariant::GENERALIZED : FaureVariant::ORIGINAL;
}

static const char *
variantName(int generalized) {
    return generalized ? "generalized" : "original";
}

/**
Returns the number of seeds in [first, first + count) whose point differs
from the oracle, and the first one of them in firstWrong (-1 when none)
*/
static long
countWrongPoints(const Faure &faure, long first, long count, long &firstWrong) {
    const int dimension = faure.getDimension();
    const FaureOracle oracle(faure.getVariant() == FaureVariant::GENERALIZED ? TRUE : FALSE, dimension);
    long wrong = 0;
    long seed;
    int i;
    firstWrong = -1;
    for ( seed = first; seed < first + count; seed++ ) {
        double x[MAXIMUM_DIMENSION];
        double expected[MAXIMUM_DIMENSION];
        BOOLEAN same = TRUE;
        faure.getPoint(seed, x);
        oracle.point(seed, expected);
        for ( i = 0; i < dimension; i++ ) {
            if ( x[i] != expected[i] ) {
                same = FALSE;
            }
        }
        if ( !same ) {
            if ( firstWrong < 0 ) {
                firstWrong = seed;
            }
            wrong++;
        }
    }
    return wrong;
}

TEST(FaureTest, given_originalFaure_when_firstPointsGenerated_then_matchModularReference) {
    // 1. Arrange
    long firstWrong;
    const Faure faure(4, FaureVariant::ORIGINAL);

    // 2. Action
    const long wrong = countWrongPoints(faure, 0, 20000L, firstWrong);

    // 3. Assert
    if ( !EXPECT_EQ(wrong, 0L) ) {
        printf("first wrong seed %ld\n", firstWrong);
    }
}

TEST(FaureTest, given_generalizedFaure_when_firstPointsGenerated_then_matchModularReference) {
    // 1. Arrange
    long firstWrong;
    const Faure faure(4, FaureVariant::GENERALIZED);

    // 2. Action
    const long wrong = countWrongPoints(faure, 0, 20000L, firstWrong);

    // 3. Assert
    if ( !EXPECT_EQ(wrong, 0L) ) {
        printf("first wrong seed %ld\n", firstWrong);
    }
}

// Fixed bug: i^(m + n - 2q) through a double power cast to int overflows
// (3^26 for dimension 4), which corrupted every point from seed ~3.9e5 on
TEST(FaureTest, given_generalizedFaure_when_seedAbove392098_then_matchModularReference) {
    // 1. Arrange
    long firstWrong;
    const Faure faure(4, FaureVariant::GENERALIZED);

    // 2. Action
    const long wrong = countWrongPoints(faure, 390000L, 5000L, firstWrong);

    // 3. Assert
    if ( !EXPECT_EQ(wrong, 0L) ) {
        printf("first wrong seed %ld\n", firstWrong);
    }
}

// Fixed bug: the generator entry was multiplied by the whole remaining index
// instead of its digit, which overflows int for indices above 2^31 / p
TEST(FaureTest, given_anyVariant_when_seedNear2pow31_then_matchModularReference) {
    int generalized;
    for ( generalized = 0; generalized <= 1; generalized++ ) {
        // 1. Arrange
        long firstWrong;
        const Faure faure(4, variantOf(generalized));
        const long last = faure.getMaximumSeed();

        // 2. Action
        const long wrong = countWrongPoints(faure, last - 2000, 2001L, firstWrong);

        // 3. Assert
        if ( !EXPECT_EQ(wrong, 0L) ) {
            printf("%s, first wrong seed %ld\n", variantName(generalized), firstWrong);
        }
    }
}

// Fixed bug (shared static matrices: a generalized initialization left stale
// entries in a later original one) cannot happen with instances; this checks
// that two instances of different variants alive together stay independent
TEST(FaureTest, given_generalizedAndOriginalInstances_when_interleaved_then_eachMatchesItsReference) {
    // 1. Arrange
    long firstWrong;
    const Faure generalized(4, FaureVariant::GENERALIZED);
    const Faure original(4, FaureVariant::ORIGINAL);
    long seed;

    // 2. Action
    long wrong = 0;
    for ( seed = 0; seed < 1000; seed += 100 ) {
        wrong += countWrongPoints(original, seed, 50, firstWrong);
        wrong += countWrongPoints(generalized, seed + 50, 50, firstWrong);
    }

    // 3. Assert
    if ( !EXPECT_EQ(wrong, 0L) ) {
        printf("first wrong seed %ld\n", firstWrong);
    }
}

TEST(FaureTest, given_everyDimension_when_pointsGenerated_then_matchModularReference) {
    int generalized;
    int dimension;
    for ( generalized = 0; generalized <= 1; generalized++ ) {
        for ( dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange
            long firstWrong;
            const Faure faure(dimension, variantOf(generalized));

            // 2. Action
            long wrong = countWrongPoints(faure, 0, 500, firstWrong);
            wrong += countWrongPoints(faure, 100000000L, 100, firstWrong);

            // 3. Assert
            if ( !EXPECT_EQ(wrong, 0L) ) {
                printf("%s dimension %d, first wrong seed %ld\n", variantName(generalized), dimension, firstWrong);
            }
        }
    }
}

// [FOX1986]: the base is the smallest prime >= dimension (2 for dimension 1),
// and the first p^4 - 1 points are skipped
TEST(FaureTest, given_everyDimension_when_constructed_then_gettersDescribeTheSequence) {
    const int expectedBase[MAXIMUM_DIMENSION + 1] = {0, 2, 2, 3, 5, 5, 7, 7, 11, 11, 11};
    int generalized;
    int dimension;
    for ( generalized = 0; generalized <= 1; generalized++ ) {
        for ( dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange and 2. Action
            const Faure faure(dimension, variantOf(generalized));
            const int p = expectedBase[dimension];

            // 3. Assert
            EXPECT_EQ(faure.getDimension(), dimension);
            EXPECT_EQ((int)faure.getVariant(), (int)variantOf(generalized));
            EXPECT_EQ(faure.getBase(), p);
            EXPECT_EQ(faure.getSkip(), p * p * p * p - 1);
            EXPECT_EQ(faure.getMaximumSeed(), MAXIMUM_INDEX - faure.getSkip() - 1);
        }
    }
}

TEST(FaureTest, given_anyVariant_when_samePointRequestedTwice_then_identical) {
    int generalized;
    int i;
    for ( generalized = 0; generalized <= 1; generalized++ ) {
        // 1. Arrange
        const Faure faure(4, variantOf(generalized));
        double first[4];
        double other[4];
        double again[4];
        faure.getPoint(123456L, first);

        // 2. Action
        faure.getPoint(7, other);
        faure.getPoint(123456L, again);

        // 3. Assert
        for ( i = 0; i < 4; i++ ) {
            EXPECT_EQ(again[i], first[i]);
        }
    }
}

TEST(FaureTest, given_dimension4_when_pointsGenerated_then_allInUnitInterval) {
    int generalized;
    long seed;
    int i;
    for ( generalized = 0; generalized <= 1; generalized++ ) {
        // 1. Arrange
        const Faure faure(4, variantOf(generalized));

        for ( seed = 0; seed < 20000L; seed++ ) {
            // 2. Action
            double x[4];
            faure.getPoint(seed, x);

            // 3. Assert
            for ( i = 0; i < 4; i++ ) {
                ASSERT_GE(x[i], 0.0);
                ASSERT_LT(x[i], 1.0);
            }
        }
    }
}

/**
Faure sequences are (0, s)-sequences in base p [FAUR1982], [NIED1992 §4.1]:
every block of p^m consecutive points starting at a multiple of p^m is a
(0, m, s)-net, so for every pair of coordinates and every split m = d1 + d2,
each elementary interval of size p^-d1 x p^-d2 holds exactly one point

C++ port note: the points are kept as one heap array per coordinate (the
vector of points of the cpp test would need one block of 160 KB)
*/
TEST(FaureTest, given_everyDimension_when_alignedBlockOfPoints_then_eachElementaryIntervalHitOnce) {
    int generalized;
    int dimension;
    for ( generalized = 0; generalized <= 1; generalized++ ) {
        for ( dimension = 2; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange
            const Faure faure(dimension, variantOf(generalized));
            const int p = faure.getBase();
            double *coordinates[MAXIMUM_DIMENSION];
            int *hits;
            BOOLEAN failed = FALSE;
            int i;
            int a;
            int b;
            int d1;
            int t;
            int k;
            int c;
            long seed;
            // Largest block of at most 2048 points
            int m = 0;
            int n = 1;
            while ( n * p <= 2048 ) {
                n *= p;
                m++;
            }
            // Index = seed + skip + 1: first seed whose index is a multiple of n
            const long firstIndex = (((long)faure.getSkip() + 1L + n - 1) / n) * n;
            const long firstSeed = firstIndex - faure.getSkip() - 1;
            for ( i = 0; i < dimension; i++ ) {
                coordinates[i] = new double[n];
            }
            hits = new int[n];
            for ( seed = firstSeed; seed < firstSeed + n; seed++ ) {
                double x[MAXIMUM_DIMENSION];
                faure.getPoint(seed, x);
                for ( i = 0; i < dimension; i++ ) {
                    coordinates[i][seed - firstSeed] = x[i];
                }
            }

            // 2. Action and 3. Assert
            for ( a = 0; a < dimension && !failed; a++ ) {
                for ( b = a + 1; b < dimension && !failed; b++ ) {
                    for ( d1 = 0; d1 <= m && !failed; d1++ ) {
                        int cellsA = 1;
                        for ( t = 0; t < d1; t++ ) {
                            cellsA *= p;
                        }
                        const int cellsB = n / cellsA;
                        for ( c = 0; c < n; c++ ) {
                            hits[c] = 0;
                        }
                        for ( k = 0; k < n; k++ ) {
                            const int ca = (int)(coordinates[a][k] * cellsA);
                            const int cb = (int)(coordinates[b][k] * cellsB);
                            hits[ca * cellsB + cb]++;
                        }
                        for ( c = 0; c < n && !failed; c++ ) {
                            if ( !EXPECT_EQ(hits[c], 1) ) {
                                printf("%s dimension %d base %d coordinates %d,%d split %d+%d cell %d\n",
                                    variantName(generalized), dimension, p, a, b, d1, m - d1, c);
                                failed = TRUE;
                            }
                        }
                    }
                }
            }
            for ( i = 0; i < dimension; i++ ) {
                delete[] coordinates[i];
            }
            delete[] hits;
            if ( failed ) {
                return;
            }
        }
    }
}

/**
Hashes of the first 20000 points of every dimension, taken from the static
implementation after the fixes of its two overflow bugs, before the immutable
redesign (RenderPark, 2026); the 64 bit constants of the cpp test are given
by their high and low 32 bit halves
*/
TEST(FaureTest, given_everyDimension_when_first20000PointsHashed_then_matchPreRedesignOutput) {
    const unsigned long expected[2][MAXIMUM_DIMENSION][2] = {
        {{0x66ddaddcUL, 0xf36ec70aUL}, {0x9c58c4b4UL, 0x0ba837b3UL}, {0x0ab24157UL, 0xb8073c29UL},
         {0xf757734eUL, 0x9ce16032UL}, {0x212cdab2UL, 0x6aafdde4UL}, {0x9c201a35UL, 0xd25877bbUL},
         {0x1e406ba1UL, 0x9c0d3e36UL}, {0x5652af61UL, 0xd2a0a8f5UL}, {0x9e3d6263UL, 0xd7aa9958UL},
         {0x2e93ee35UL, 0x938f995fUL}},
        {{0x66ddaddcUL, 0xf36ec70aUL}, {0x3e546d67UL, 0xae3d5776UL}, {0x426748eaUL, 0x3acc8159UL},
         {0x98a2d83cUL, 0x9be8231bUL}, {0x0eb821dcUL, 0xa866d20bUL}, {0x6f0bab93UL, 0x83ffc41eUL},
         {0x65f59c4bUL, 0x8d7094eeUL}, {0x041c58a2UL, 0x874bd8e3UL}, {0xfa9fe8d7UL, 0xf5f46ccfUL},
         {0xd67b513bUL, 0xd6af6fb0UL}}
    };
    int generalized;
    int dimension;
    long seed;
    int i;
    for ( generalized = 0; generalized <= 1; generalized++ ) {
        for ( dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange
            const Faure faure(dimension, variantOf(generalized));
            CharacterizationHash hash;

            // 2. Action
            for ( seed = 0; seed < 20000L; seed++ ) {
                double x[MAXIMUM_DIMENSION];
                faure.getPoint(seed, x);
                for ( i = 0; i < dimension; i++ ) {
                    hash.addDouble(x[i]);
                }
            }

            // 3. Assert
            if ( !EXPECT_TRUE(hash.matches(expected[generalized][dimension - 1][0],
                                           expected[generalized][dimension - 1][1])) ) {
                printf("%s dimension %d: hash 0x%08lx%08lx\n", variantName(generalized), dimension,
                    hash.getHigh(), hash.getLow());
            }
        }
    }
}

TEST(FaureTest, given_invalidDimension_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(FALSE);
    Logger::setWithFatalExceptions(TRUE);

    // 2. Action and 3. Assert
    EXPECT_THROW(Faure(0, FaureVariant::ORIGINAL), VSDKFatalException);
    EXPECT_THROW(Faure(0, FaureVariant::GENERALIZED), VSDKFatalException);
    EXPECT_THROW(Faure(MAXIMUM_DIMENSION + 1, FaureVariant::ORIGINAL), VSDKFatalException);
    EXPECT_THROW(Faure(MAXIMUM_DIMENSION + 1, FaureVariant::GENERALIZED), VSDKFatalException);
}

/**
C++ port note: EXPECT_NO_THROW of the cpp test is a try block that records
whether the call throws (without exceptions, on Turbo C++ 3.0, the call just
runs)
*/
TEST(FaureTest, given_seedOutsideRange_when_pointRequested_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(FALSE);
    Logger::setWithFatalExceptions(TRUE);
    const Faure faure(4, FaureVariant::ORIGINAL);
    const long last = faure.getMaximumSeed();
    double x[4];
    BOOLEAN thrown = FALSE;

    // 2. Action and 3. Assert
    EXPECT_THROW(faure.getPoint(-1, x), VSDKFatalException);
    try {
        faure.getPoint(last, x);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const VSDKFatalException & ) {
        thrown = TRUE;
    }
#endif
    EXPECT_FALSE(thrown);
    EXPECT_THROW(faure.getPoint(last + 1, x), VSDKFatalException);
}

// When fatal errors neither exit nor throw, an invalid dimension gives the 1D sequence in base 2
TEST(FaureTest, given_invalidDimension_when_fatalErrorReturns_then_dimensionOneInBaseTwo) {
    // 1. Arrange
    Logger::setWithSystemExit(FALSE);
    Logger::setWithFatalExceptions(FALSE);
    const int dimensions[3] = {-1, 0, MAXIMUM_DIMENSION + 1};
    int generalized;
    int d;

    for ( generalized = 0; generalized <= 1; generalized++ ) {
        const FaureOracle oracle(generalized != 0 ? TRUE : FALSE, 1);
        for ( d = 0; d < 3; d++ ) {
            // 2. Action
            const Faure faure(dimensions[d], variantOf(generalized));
            double x[1];
            double expected[1];
            faure.getPoint(999, x);
            oracle.point(999, expected);

            // 3. Assert
            EXPECT_EQ(faure.getDimension(), 1);
            EXPECT_EQ(faure.getBase(), 2);
            EXPECT_EQ(faure.getSkip(), 15);
            EXPECT_EQ(x[0], expected[0]);
        }
    }
    Logger::setWithFatalExceptions(TRUE);
}

// When fatal errors neither exit nor throw, a seed outside [0, getMaximumSeed()] leaves the point unchanged
TEST(FaureTest, given_seedOutsideRange_when_fatalErrorReturns_then_pointUnchanged) {
    // 1. Arrange
    Logger::setWithSystemExit(FALSE);
    Logger::setWithFatalExceptions(FALSE);
    const Faure faure(2, FaureVariant::GENERALIZED);
    double x[2] = {-1.0, -2.0};

    // 2. Action
    faure.getPoint(-1, x);
    faure.getPoint(faure.getMaximumSeed() + 1, x);
    Logger::setWithFatalExceptions(TRUE);

    // 3. Assert
    EXPECT_EQ(x[0], -1.0);
    EXPECT_EQ(x[1], -2.0);
}

VITRAL_TEST_MAIN()
