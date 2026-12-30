#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/CharacterizationHash.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Sobol.h"

// Documented limits: 5 dimensions, 30 bits, 65 leading points dropped
enum {
    MAXIMUM_DIMENSION = 5,
    NUMBER_OF_BITS = 30,
    SKIP = 64
};

static const SobolDirectionNumbers::Value BOTH_SETS[2] = {
    SobolDirectionNumbers::RENDERPARK, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO
};

/**
Point of the sequence from the definition [SOBO1967], [BRAT1988], [JOE2003]:
for the primitive polynomial x^d + a_1 x^(d-1) + ... + a_(d-1) x + 1 of
coordinate i, m_1..m_d are the initial values of the set and
  m_j = 2 a_1 m_(j-1) xor 4 a_2 m_(j-2) xor ... xor 2^(d-1) a_(d-1) m_(j-d+1)
        xor 2^d m_(j-d) xor m_(j-d);
a coordinate of degree 0 has every m_j = 1. Coordinate i is the xor of
m_j 2^-j over the 1 bits j of the Gray code of the index seed + 65.
The polynomials and initial values are written here from [BRAT1988] and the
Algorithm 659 data (POLY, VINIT), independently of the generator's tables

C++ port note: the `long long` values of the cpp oracle are `long` (every
m_j is below 2^30, and every sum below 2^30)
*/
class SobolOracle {
  public:
    SobolOracle(int dimension, SobolDirectionNumbers set): dimension(dimension) {
        // RENDERPARK: x + 1, x^2 + x + 1, x^3 + x + 1, x^4 + x + 1, x^5 + x^2 + 1, all m_k = 1.
        // BRATLEY_FOX_JOE_KUO: all-ones coordinate, then x + 1, x^2 + x + 1,
        // x^3 + x + 1, x^3 + x^2 + 1 with VINIT rows (1), (1, 1), (1, 3, 7), (1, 1, 5).
        // interior[i][k - 1] is a_k, the coefficient of x^(d - k)
        const BOOLEAN renderPark = set == SobolDirectionNumbers::RENDERPARK ? TRUE : FALSE;
        const int degreeRenderPark[MAXIMUM_DIMENSION] = {1, 2, 3, 4, 5};
        const int interiorRenderPark[MAXIMUM_DIMENSION][4] = {{0}, {1}, {0, 1}, {0, 0, 1}, {0, 0, 1, 0}};
        const int degreeBratleyFox[MAXIMUM_DIMENSION] = {0, 1, 2, 3, 3};
        const int interiorBratleyFox[MAXIMUM_DIMENSION][4] = {{0}, {0}, {1}, {0, 1}, {1, 0}};
        const long initialBratleyFox[MAXIMUM_DIMENSION][5] = {{0}, {1}, {1, 1}, {1, 3, 7}, {1, 1, 5}};
        int i;
        int j;
        int k;
        for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            for ( j = 0; j <= NUMBER_OF_BITS; j++ ) {
                oddIntegers[i][j] = 0;
            }
        }
        for ( i = 0; i < dimension; i++ ) {
            const int d = renderPark ? degreeRenderPark[i] : degreeBratleyFox[i];
            for ( j = 1; j <= NUMBER_OF_BITS; j++ ) {
                if ( d == 0 ) {
                    oddIntegers[i][j] = 1;
                    continue;
                }
                if ( j <= d ) {
                    oddIntegers[i][j] = renderPark ? 1 : initialBratleyFox[i][j - 1];
                    continue;
                }
                long value = oddIntegers[i][j - d] ^ (oddIntegers[i][j - d] << d);
                for ( k = 1; k < d; k++ ) {
                    if ( renderPark ? interiorRenderPark[i][k - 1] : interiorBratleyFox[i][k - 1] ) {
                        value ^= oddIntegers[i][j - k] << k;
                    }
                }
                oddIntegers[i][j] = value;
            }
        }
    }

    long getM(int i, int j) const {
        return oddIntegers[i][j];
    }

    void point(long seed, double x[]) const {
        const unsigned long n = (unsigned long)seed + SKIP + 1;
        const unsigned long gray = n ^ (n >> 1);
        int i;
        int j;
        for ( i = 0; i < dimension; i++ ) {
            // Fixed point with NUMBER_OF_BITS fraction bits: m_j 2^-j = m_j 2^(B - j) / 2^B
            long sum = 0;
            for ( j = 1; j <= NUMBER_OF_BITS; j++ ) {
                if ( (gray >> (j - 1)) & 1 ) {
                    sum ^= oddIntegers[i][j] << (NUMBER_OF_BITS - j);
                }
            }
            x[i] = (double)sum / (double)(1L << NUMBER_OF_BITS);
        }
    }

    /**
    Coordinate i of the natural-order point of index g, before the Gray code
    ordering: the xor of m_j 2^-j over the 1 bits j of g, as an integer with
    NUMBER_OF_BITS fraction bits
    */
    long naturalOrderCoordinate(int i, unsigned long g) const {
        long sum = 0;
        int j;
        for ( j = 1; j <= NUMBER_OF_BITS; j++ ) {
            if ( (g >> (j - 1)) & 1 ) {
                sum ^= oddIntegers[i][j] << (NUMBER_OF_BITS - j);
            }
        }
        return sum;
    }

  private:
    int dimension;
    long oddIntegers[MAXIMUM_DIMENSION][NUMBER_OF_BITS + 1];
};

/**
Two seeds whose indices seed + 65 have Gray codes that differ only in bit
j - 1: a base index of 128 (Gray code 192) and the index whose Gray code is
192 xor 2^(j - 1), j = 1 .. 7. Both seeds are nonnegative
*/
static void
seedsDifferingInGrayBit(int j, long *seed1, long *seed2) {
    const unsigned long baseIndex = 128;
    const unsigned long grayCode = (baseIndex ^ (baseIndex >> 1)) ^ (1UL << (j - 1));
    // Inverse Gray code: prefix xor of the bits from the top
    unsigned long index = 0;
    unsigned long g;
    for ( g = grayCode; g != 0; g >>= 1 ) {
        index ^= g;
    }
    *seed1 = (long)baseIndex - SKIP - 1;
    *seed2 = (long)index - SKIP - 1;
}

// Coordinate in [0, 1) as an integer with NUMBER_OF_BITS fraction bits (exact)
static long
toInteger(double x) {
    return (long)(x * (double)(1L << NUMBER_OF_BITS));
}

/** The point of seed against the oracle; FALSE (and the failure reported) when one coordinate differs */
static BOOLEAN
checkSeed(const Sobol &sobol, const SobolOracle &oracle, long seed) {
    double x[MAXIMUM_DIMENSION];
    double expected[MAXIMUM_DIMENSION];
    int i;

    // 2. Action
    sobol.getPoint(seed, x);
    oracle.point(seed, expected);

    // 3. Assert
    for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        if ( !EXPECT_EQ(x[i], expected[i]) ) {
            printf("set %d seed %ld coordinate %d\n", (int)sobol.getDirectionNumberSet(), seed, i);
            return FALSE;
        }
    }
    return TRUE;
}

TEST(SobolTest, given_everyDimensionAndSet_when_constructed_then_gettersDescribeTheSequence) {
    int s;
    int dimension;
    for ( s = 0; s < 2; s++ ) {
        const SobolDirectionNumbers set = BOTH_SETS[s];
        for ( dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange and 2. Action
            const Sobol sobol(dimension, set);

            // 3. Assert
            EXPECT_EQ(sobol.getDimension(), dimension);
            EXPECT_EQ(sobol.getDirectionNumberSet(), set);
            EXPECT_EQ(sobol.getSkip(), (int)SKIP);
            EXPECT_EQ(sobol.getMaximumSeed(), (1L << NUMBER_OF_BITS) - 1 - SKIP - 1);
        }
    }
}

TEST(SobolTest, given_eachSet_when_pointsGenerated_then_matchRecurrenceDefinition) {
    int s;
    long seed;
    for ( s = 0; s < 2; s++ ) {
        // 1. Arrange
        const Sobol sobol(MAXIMUM_DIMENSION, BOTH_SETS[s]);
        const SobolOracle oracle(MAXIMUM_DIMENSION, BOTH_SETS[s]);

        for ( seed = 0; seed < 100000L; seed++ ) {
            if ( !checkSeed(sobol, oracle, seed) ) {
                return;
            }
        }
        for ( seed = sobol.getMaximumSeed() - 1000; seed <= sobol.getMaximumSeed(); seed++ ) {
            if ( !checkSeed(sobol, oracle, seed) ) {
                return;
            }
        }
    }
}

/**
Points whose Gray code indices differ only in bit j - 1 differ, in each
coordinate, by the direction number m_j 2^-j (xor of the fraction bits).
RenderPark set, first coordinate: polynomial x + 1 with m_1 = 1 gives
m = 1, 3, 5, 15, 17, 51 (the Pascal triangle mod 2)
*/
TEST(SobolTest, given_renderParkSet_when_grayCodesDifferInOneBit_then_directionNumbersOfPolynomialXPlus1) {
    // 1. Arrange
    const Sobol sobol(1, SobolDirectionNumbers::RENDERPARK);
    const long expected[6] = {1, 3, 5, 15, 17, 51};
    int j;

    for ( j = 1; j <= 6; j++ ) {
        // 2. Action
        long seed1;
        long seed2;
        double x1[1];
        double x2[1];
        seedsDifferingInGrayBit(j, &seed1, &seed2);
        ASSERT_GE(seed1, 0L);
        ASSERT_GE(seed2, 0L);
        sobol.getPoint(seed1, x1);
        sobol.getPoint(seed2, x2);

        // 3. Assert
        EXPECT_EQ(toInteger(x1[0]) ^ toInteger(x2[0]), expected[j - 1] << (NUMBER_OF_BITS - j));
    }
}

/**
[BRAT1988] section 2, worked example with the polynomial x^3 + x + 1 and
m_1, m_2, m_3 = 1, 3, 7: the recurrence gives m_4 = 5 and m_5 = 7 (v_4 =
0.0101, v_5 = 0.00111 in binary). In the Bratley-Fox set that polynomial is
coordinate 4
*/
TEST(SobolTest, given_bratleyFoxSet_when_directionNumbersOfX3PlusXPlus1_then_matchWorkedExample) {
    // 1. Arrange
    const Sobol sobol(4, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO);
    const long expected[5] = {1, 3, 7, 5, 7};
    int j;

    for ( j = 1; j <= 5; j++ ) {
        // 2. Action
        long seed1;
        long seed2;
        double x1[4];
        double x2[4];
        seedsDifferingInGrayBit(j, &seed1, &seed2);
        ASSERT_GE(seed1, 0L);
        ASSERT_GE(seed2, 0L);
        sobol.getPoint(seed1, x1);
        sobol.getPoint(seed2, x2);

        // 3. Assert
        EXPECT_EQ(toInteger(x1[3]) ^ toInteger(x2[3]), expected[j - 1] << (NUMBER_OF_BITS - j));
    }
    // The oracle's recurrence gives the same numbers, for every j
    const SobolOracle oracle(4, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO);
    for ( j = 1; j <= 5; j++ ) {
        EXPECT_EQ(oracle.getM(3, j), expected[j - 1]);
    }
}

// The first coordinate of the Bratley-Fox set (every m_j = 1) is the van der
// Corput sequence of the Gray code index
TEST(SobolTest, given_bratleyFoxSet_when_firstCoordinate_then_radicalInverseOfGrayIndex) {
    // 1. Arrange
    const Sobol sobol(1, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO);
    long seed;
    int k;

    for ( seed = 0; seed < 100000L; seed++ ) {
        // 2. Action
        double x[1];
        sobol.getPoint(seed, x);

        // 3. Assert
        const unsigned long n = (unsigned long)seed + SKIP + 1;
        unsigned long gray = n ^ (n >> 1);
        double expected = 0.0;
        double f = 0.5;
        for ( k = 0; k < NUMBER_OF_BITS; k++, gray >>= 1, f *= 0.5 ) {
            expected += (gray & 1) * f;
        }
        ASSERT_EQ(x[0], expected);
    }
}

/**
Sobol sequences are (t, s)-sequences in base 2: every aligned block of 2^k
points has one point in each of the 2^k cells of each 1D projection
*/
TEST(SobolTest, given_eachSetAndCoordinate_when_alignedBlockOfPoints_then_oneInEachCell) {
    static int hits[1024];
    int s;
    int i;
    int c;
    long seed;
    for ( s = 0; s < 2; s++ ) {
        // 1. Arrange
        const Sobol sobol(MAXIMUM_DIMENSION, BOTH_SETS[s]);
        const int n = 1024;
        // Index seed + SKIP + 1 multiple of n
        const long firstSeed = n - SKIP - 1;

        for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            for ( c = 0; c < n; c++ ) {
                hits[c] = 0;
            }

            // 2. Action
            for ( seed = firstSeed; seed < firstSeed + n; seed++ ) {
                double x[MAXIMUM_DIMENSION];
                sobol.getPoint(seed, x);
                hits[(int)(x[i] * n)]++;
            }

            // 3. Assert
            for ( c = 0; c < n; c++ ) {
                ASSERT_EQ(hits[c], 1);
            }
        }
    }
}

TEST(SobolTest, given_eachSet_when_pointsGenerated_then_allInUnitInterval) {
    int s;
    int i;
    long seed;
    for ( s = 0; s < 2; s++ ) {
        // 1. Arrange
        const Sobol sobol(MAXIMUM_DIMENSION, BOTH_SETS[s]);
        double x[MAXIMUM_DIMENSION];

        for ( seed = 0; seed < 100000L; seed++ ) {
            // 2. Action
            sobol.getPoint(seed, x);

            // 3. Assert
            for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                ASSERT_GE(x[i], 0.0);
                ASSERT_LT(x[i], 1.0);
            }
        }
    }
}

// Hashes of the first 200000 points from the static implementation before its immutable
// redesign (RenderPark, 2026), which always used the RenderPark set. C++ port
// note: each 64 bit constant of the cpp test as its high and low 32 bits
TEST(SobolTest, given_renderParkSet_when_pointsHashed_then_matchPreRedesignOutput) {
    const unsigned long expected[MAXIMUM_DIMENSION][2] = {
        {0xb27eb5f7UL, 0xc5c0cf46UL}, {0xeeec986dUL, 0x777c1ffeUL}, {0x2c2e2e65UL, 0x8975096eUL},
        {0xf95de14fUL, 0xf2e729b4UL}, {0xf69f1a41UL, 0x813040e7UL}
    };
    int dimension;
    int i;
    long seed;
    for ( dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
        // 1. Arrange
        const Sobol sobol(dimension, SobolDirectionNumbers::RENDERPARK);
        CharacterizationHash hash;
        double x[MAXIMUM_DIMENSION];

        // 2. Action
        for ( seed = 0; seed < 200000L; seed++ ) {
            sobol.getPoint(seed, x);
            for ( i = 0; i < dimension; i++ ) {
                hash.addDouble(x[i]);
            }
        }

        // 3. Assert
        if ( !EXPECT_TRUE(hash.matches(expected[dimension - 1][0], expected[dimension - 1][1])) ) {
            printf("dimension %d\n", dimension);
        }
    }
}

// Fixed bug: seeds up to 2^31 - 66 were accepted, but an index of 2^30 or
// more reads a direction number past the NUMBER_OF_BITS of each coordinate
TEST(SobolTest, given_maximumSeed_when_indexComputed_then_fitsNumberOfBits) {
    // 1. Arrange and 2. Action
    const Sobol sobol(1, SobolDirectionNumbers::RENDERPARK);
    const long lastIndex = sobol.getMaximumSeed() + sobol.getSkip() + 1;

    // 3. Assert
    EXPECT_EQ(lastIndex, (1L << NUMBER_OF_BITS) - 1);
}

TEST(SobolTest, given_invalidDimension_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(FALSE);
    Logger::setWithFatalExceptions(TRUE);
    int s;

    // 2. Action and 3. Assert
    for ( s = 0; s < 2; s++ ) {
        EXPECT_THROW(Sobol(0, BOTH_SETS[s]), VSDKFatalException);
        EXPECT_THROW(Sobol(MAXIMUM_DIMENSION + 1, BOTH_SETS[s]), VSDKFatalException);
    }
}

/**
C++ port note: EXPECT_NO_THROW of the cpp test is a try block that records
whether the call throws (without exceptions, on Turbo C++ 3.0, the call just
runs)
*/
TEST(SobolTest, given_seedOutsideRange_when_pointRequested_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(FALSE);
    Logger::setWithFatalExceptions(TRUE);
    const Sobol sobol(2, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO);
    double x[2];
    BOOLEAN thrown = FALSE;

    // 2. Action and 3. Assert
    EXPECT_THROW(sobol.getPoint(-1, x), VSDKFatalException);
    try {
        sobol.getPoint(sobol.getMaximumSeed(), x);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const VSDKFatalException & ) {
        thrown = TRUE;
    }
#endif
    EXPECT_FALSE(thrown);
    EXPECT_THROW(sobol.getPoint(sobol.getMaximumSeed() + 1, x), VSDKFatalException);
}

/**
True when the 2^m points, coordinates as integers with NUMBER_OF_BITS
fraction bits, form a (t, m, 2)-net in base 2: every elementary interval
[p 2^-d1, (p + 1) 2^-d1) x [q 2^-d2, (q + 1) 2^-d2) with d1 + d2 = m - t
holds exactly 2^t points

C++ port note: the vector of pairs of the cpp test is two arrays of
numberOfPoints coordinates
*/
static BOOLEAN
isNet(const long first[], const long second[], long numberOfPoints, int numberOfBits, int m, int t) {
    static int hits[1024];
    const int q = m - t;
    int d1;
    long k;
    for ( d1 = 0; d1 <= q; d1++ ) {
        const int d2 = q - d1;
        for ( k = 0; k < (1L << q); k++ ) {
            hits[k] = 0;
        }
        for ( k = 0; k < numberOfPoints; k++ ) {
            hits[((first[k] >> (numberOfBits - d1)) << d2) | (second[k] >> (numberOfBits - d2))]++;
        }
        for ( k = 0; k < (1L << q); k++ ) {
            if ( hits[k] != (1 << t) ) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

/**
Coordinates 0 and 1 of the aligned blocks of 2^m points, m = 1 .. 10, whose
indices seed + 65 are j 2^m .. (j + 1) 2^m - 1: the first block past the
skipped points, the next one, and one near 2^29. Calls check(m, first,
second, 2^m) for each block, in that order, and counts the blocks that pass
with t = 0 and with t = 1

C++ port note: the cpp test keeps the 30 blocks in vectors; here each block
is checked as soon as it is generated
*/
static void
checkAlignedBlocksOfFirstTwoCoordinates(const Sobol &sobol, int &numberOfBlocks, int &zeroNets, int &oneNets) {
    static long first[1024];
    static long second[1024];
    int m;
    int s;
    long index;
    numberOfBlocks = 0;
    zeroNets = 0;
    oneNets = 0;
    for ( m = 1; m <= 10; m++ ) {
        const long size = 1L << m;
        const long firstAligned = (SKIP + 1 + size - 1) / size * size;
        const long starts[3] = {firstAligned, firstAligned + size, (1L << 29) + 3 * size};
        for ( s = 0; s < 3; s++ ) {
            const long start = starts[s];
            for ( index = start; index < start + size; index++ ) {
                double x[2];
                sobol.getPoint(index - SKIP - 1, x);
                first[index - start] = toInteger(x[0]);
                second[index - start] = toInteger(x[1]);
            }
            numberOfBlocks++;
            if ( isNet(first, second, size, NUMBER_OF_BITS, m, 0) ) {
                zeroNets++;
            }
            if ( isNet(first, second, size, NUMBER_OF_BITS, m, 1) ) {
                oneNets++;
            }
        }
    }
}

/** Lexicographic order of two points of MAXIMUM_DIMENSION integer coordinates, for qsort */
static int
comparePoints(const void *a, const void *b) {
    const long *p = (const long *)a;
    const long *q = (const long *)b;
    int i;
    for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        if ( p[i] != q[i] ) {
            return p[i] < q[i] ? -1 : 1;
        }
    }
    return 0;
}

/**
Antonov-Saleev [ANTO1979], [BRAT1988]: in Gray code order, consecutive
points differ in one direction number, the one of the lowest 0 bit c of
the index n = seed + 65 (n and n + 1 have Gray codes that differ in bit c):
x(n + 1) = x(n) xor m_c 2^-c
*/
static BOOLEAN
checkConsecutiveSeeds(const Sobol &sobol, const SobolOracle &oracle, long seed) {
    double x[MAXIMUM_DIMENSION];
    double next[MAXIMUM_DIMENSION];
    int i;

    // 2. Action
    sobol.getPoint(seed, x);
    sobol.getPoint(seed + 1, next);

    // 3. Assert
    const unsigned long n = (unsigned long)seed + SKIP + 1;
    int c = 1;
    while ( (n >> (c - 1)) & 1 ) {
        c++;
    }
    for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        if ( !EXPECT_EQ(toInteger(next[i]) ^ toInteger(x[i]), oracle.getM(i, c) << (NUMBER_OF_BITS - c)) ) {
            printf("set %d seed %ld coordinate %d\n", (int)sobol.getDirectionNumberSet(), seed, i);
            return FALSE;
        }
    }
    return TRUE;
}

TEST(SobolTest, given_consecutiveSeeds_when_pointsCompared_then_differByOneDirectionNumber) {
    int s;
    long seed;
    for ( s = 0; s < 2; s++ ) {
        // 1. Arrange
        const Sobol sobol(MAXIMUM_DIMENSION, BOTH_SETS[s]);
        const SobolOracle oracle(MAXIMUM_DIMENSION, BOTH_SETS[s]);

        for ( seed = 0; seed < 70000L; seed++ ) {
            if ( !checkConsecutiveSeeds(sobol, oracle, seed) ) {
                return;
            }
        }
        for ( seed = sobol.getMaximumSeed() - 1000; seed < sobol.getMaximumSeed(); seed++ ) {
            if ( !checkConsecutiveSeeds(sobol, oracle, seed) ) {
                return;
            }
        }
    }
}

/**
The Gray code g(n) = n xor (n >> 1) maps the aligned block of indices
j 2^m .. (j + 1) 2^m - 1 onto the aligned block of g(j): the Gray code
order only permutes the points of each block of the natural order

C++ port note: the points are sorted with qsort (std::sort in the cpp test)
*/
TEST(SobolTest, given_alignedBlock_when_grayCodeOrdered_then_sameSetAsNaturalOrderBlock) {
    enum { M = 9, SIZE = 1 << M };
    static long grayOrder[SIZE][MAXIMUM_DIMENSION];
    static long naturalOrder[SIZE][MAXIMUM_DIMENSION];
    const unsigned long blocks[3] = {1, 2, 77777};
    int s;
    int b;
    unsigned long r;
    int i;
    for ( s = 0; s < 2; s++ ) {
        // 1. Arrange
        const Sobol sobol(MAXIMUM_DIMENSION, BOTH_SETS[s]);
        const SobolOracle oracle(MAXIMUM_DIMENSION, BOTH_SETS[s]);

        for ( b = 0; b < 3; b++ ) {
            const unsigned long j = blocks[b];
            const unsigned long grayBlock = j ^ (j >> 1);

            // 2. Action
            for ( r = 0; r < (unsigned long)SIZE; r++ ) {
                double x[MAXIMUM_DIMENSION];
                sobol.getPoint((long)(j * SIZE + r) - SKIP - 1, x);
                for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                    grayOrder[r][i] = toInteger(x[i]);
                    naturalOrder[r][i] = oracle.naturalOrderCoordinate(i, grayBlock * SIZE + r);
                }
            }
            qsort(grayOrder, SIZE, sizeof(grayOrder[0]), comparePoints);
            qsort(naturalOrder, SIZE, sizeof(naturalOrder[0]), comparePoints);

            // 3. Assert
            if ( !EXPECT_EQ(memcmp(grayOrder, naturalOrder, sizeof(grayOrder)), 0) ) {
                printf("set %d block %lu\n", s, j);
            }
        }
    }
}

/**
The first two coordinates of the Bratley-Fox set are the van der Corput
sequence (every m_j = 1) and the one of x + 1 (the Pascal matrix mod 2),
the 2D Faure sequence in base 2: every aligned block of 2^m points is a
(0, m, 2)-net, t = 0 being the smallest possible
*/
TEST(SobolTest, given_bratleyFoxSet_when_alignedBlocksOfFirstTwoCoordinates_then_zeroMNets) {
    // 1. Arrange
    const Sobol sobol(2, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO);
    int numberOfBlocks;
    int zeroNets;
    int oneNets;

    // 2. Action
    checkAlignedBlocksOfFirstTwoCoordinates(sobol, numberOfBlocks, zeroNets, oneNets);

    // 3. Assert
    EXPECT_EQ(numberOfBlocks, 30);
    EXPECT_EQ(zeroNets, numberOfBlocks);
}

/**
The first two coordinates of the RenderPark set use x + 1 and x^2 + x + 1
with every initial m_k = 1: measured on aligned blocks of 2^m points,
m = 1 .. 10, the smallest t for which all of them are (t, m, 2)-nets is
t = 1 (the Sobol' bound for these degrees, (1 - 1) + (2 - 1)); some blocks
are not (0, m, 2)-nets
*/
TEST(SobolTest, given_renderParkSet_when_alignedBlocksOfFirstTwoCoordinates_then_oneMNetsButNotAllZeroMNets) {
    // 1. Arrange
    const Sobol sobol(2, SobolDirectionNumbers::RENDERPARK);
    int numberOfBlocks;
    int zeroNets;
    int oneNets;

    // 2. Action
    checkAlignedBlocksOfFirstTwoCoordinates(sobol, numberOfBlocks, zeroNets, oneNets);

    // 3. Assert
    EXPECT_EQ(numberOfBlocks, 30);
    EXPECT_EQ(oneNets, numberOfBlocks);
    EXPECT_LT(zeroNets, numberOfBlocks);
}

// When fatal errors neither exit nor throw, an invalid dimension gives the 1D sequence
TEST(SobolTest, given_invalidDimension_when_fatalErrorReturns_then_dimensionOne) {
    // 1. Arrange
    Logger::setWithSystemExit(FALSE);
    Logger::setWithFatalExceptions(FALSE);
    const int dimensions[3] = {-1, 0, MAXIMUM_DIMENSION + 1};
    int s;
    int d;

    for ( s = 0; s < 2; s++ ) {
        const SobolOracle oracle(1, BOTH_SETS[s]);
        for ( d = 0; d < 3; d++ ) {
            // 2. Action
            const Sobol sobol(dimensions[d], BOTH_SETS[s]);
            double x[1];
            double expected[1];
            sobol.getPoint(4321, x);
            oracle.point(4321, expected);

            // 3. Assert
            EXPECT_EQ(sobol.getDimension(), 1);
            EXPECT_EQ(x[0], expected[0]);
        }
    }
    Logger::setWithFatalExceptions(TRUE);
}

// When fatal errors neither exit nor throw, a seed outside [0, getMaximumSeed()] leaves the point unchanged
TEST(SobolTest, given_seedOutsideRange_when_fatalErrorReturns_then_pointUnchanged) {
    // 1. Arrange
    Logger::setWithSystemExit(FALSE);
    Logger::setWithFatalExceptions(FALSE);
    const Sobol sobol(2, SobolDirectionNumbers::RENDERPARK);
    double x[2] = {-1.0, -2.0};

    // 2. Action
    sobol.getPoint(-1, x);
    sobol.getPoint(sobol.getMaximumSeed() + 1, x);
    Logger::setWithFatalExceptions(TRUE);

    // 3. Assert
    EXPECT_EQ(x[0], -1.0);
    EXPECT_EQ(x[1], -2.0);
}

VITRAL_TEST_MAIN()
