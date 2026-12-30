#ifndef __NIEDERREITER_TEST_SUPPORT__
#define __NIEDERREITER_TEST_SUPPORT__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Niederreiter31.h"

/**
Checks of the tests of Niederreiter31, written from the definitions of
[NIED1988], [BRAT1992] and the dyadic boxes of NiederreiterCore::nextInRange,
independently of the generator code

C++ port notes:
- The cpp support is a class template over the generator, shared with the
  tests of Niederreiter63, that is not ported (no 64 bit integer on Turbo
  C++ 3.0): here it is a plain class for Niederreiter31.
- Index is `unsigned long`, 64 bits wide on LP64 hosts: the sums and
  products that wrap modulo 2^32 in the cpp tests are reduced by word().
- The vectors of the cpp support are static arrays of the largest size used,
  and the failure messages (`<<`) are not kept.
*/
class NiederreiterTestSupport {
  public:
    typedef Niederreiter31 Generator;
    typedef Niederreiter31::Index Index;

    /** The value modulo 2^32, as the 32 bit unsigned Index of the cpp port */
    static Index word(Index x) {
        return x & 0xFFFFFFFFUL;
    }

    /** numberOfBits-bit radical inverse: bit k of n goes to bit numberOfBits - 1 - k */
    static Index mirroredBits(Index n, unsigned numberOfBits) {
        Index result = 0;
        unsigned k;
        for ( k = 0; k < numberOfBits; k++ ) {
            if ( (n >> k) & 1 ) {
                result |= (Index)1 << (numberOfBits - 1 - k);
            }
        }
        return result;
    }

    /** 2^numberOfBits */
    static Index rangeSize(const Generator &generator) {
        return (Index)1 << generator.getNumberOfBits();
    }

    /**
    True when the first two components lie in the dyadic box of
    getNextPointInRange: the nmsb most significant bits of component 0 are
    those of the radical inverse of msb1, and those of component 1 are rmsb2
    */
    static BOOLEAN inBox(const Index point[], unsigned numberOfBits, int nmsb, Index msb1, Index rmsb2) {
        if ( nmsb == 0 ) {
            return TRUE;
        }
        const unsigned shift = numberOfBits - (unsigned)nmsb;
        const Index mask = ((Index)1 << nmsb) - 1;
        return (point[0] >> shift) == (mirroredBits(msb1 & mask, numberOfBits) >> shift) &&
               (point[1] >> shift) == (rmsb2 >> shift) ? TRUE : FALSE;
    }

    /**
    For every box of up to nmsb = 4 bits and several start indices, in both
    directions: the point found lies in the box, equals getPoint of the index
    returned, and no index between the start and it has a point in the box
    */
    static void checkRangeSearch(const Generator &generator) {
        const unsigned bits = generator.getNumberOfBits();
        int nmsb;
        int direction;
        Index cell;
        Index start;
        Index skipped;
        unsigned c;
        for ( nmsb = 0; nmsb <= 4; nmsb++ ) {
            const Index cells = (Index)1 << (2 * nmsb);
            for ( cell = 0; cell < cells; cell += 1 + cells / 16 ) {
                const Index msb1 = cell & (((Index)1 << nmsb) - 1);
                const Index rmsb2 = nmsb ? (cell >> nmsb) << (bits - nmsb) : 0;
                for ( start = 5000; start < 200000UL; start += 48611UL ) {
                    for ( direction = -1; direction <= 1; direction += 2 ) {
                        Index index = start;
                        Generator::Point point;
                        Generator::Point expected;
                        ASSERT_TRUE(generator.getNextPointInRange(&index, direction, nmsb, msb1, rmsb2, point));
                        ASSERT_TRUE(inBox(point, bits, nmsb, msb1, rmsb2));
                        generator.getPoint(index, expected);
                        for ( c = 0; c < generator.getDimension(); c++ ) {
                            ASSERT_EQ(point[c], expected[c]);
                        }
                        const Index first = direction > 0 ? start : index + 1;
                        const Index last = direction > 0 ? index : start + 1;
                        if ( direction > 0 ) {
                            ASSERT_GE(index, start);
                        } else {
                            ASSERT_LE(index, start);
                        }
                        for ( skipped = first; skipped < last; skipped++ ) {
                            Generator::Point other;
                            generator.getPoint(skipped, other);
                            ASSERT_FALSE(inBox(other, bits, nmsb, msb1, rmsb2));
                        }
                    }
                }
            }
        }
    }

    /** Each component alone: an aligned block of 2^k points has one point in each of 2^k cells */
    static void checkComponentStratification(const Generator &generator) {
        enum { K = 10 };
        static int hits[1 << K];
        const Index n = (Index)1 << K;
        unsigned c;
        Index index;
        Index cell;
        // The skip is a multiple of n, so index 0 starts an aligned block
        ASSERT_EQ(generator.getSkip() % n, (Index)0);
        for ( c = 0; c < generator.getDimension(); c++ ) {
            for ( cell = 0; cell < n; cell++ ) {
                hits[cell] = 0;
            }
            for ( index = 0; index < n; index++ ) {
                Generator::Point point;
                generator.getPoint(index, point);
                hits[point[c] >> (generator.getNumberOfBits() - K)]++;
            }
            for ( cell = 0; cell < n; cell++ ) {
                ASSERT_EQ(hits[cell], 1);
            }
        }
    }

    /**
    The folded point lies in the standard triangle (u + v <= 2^NBITS) and
    its bit 0 is 1, so it is not on a cell boundary (folding mirrors the
    lower bits, which turns the 01 set first into 11); points whose
    coordinates have no common 1 bit above bit 0 are already in the triangle
    and keep their coordinates, with the two lowest bits set to 01
    */
    static void checkFolding(const Generator &generator, Index multiplier1, Index multiplier2) {
        const Index size = rangeSize(generator);
        Index n;
        for ( n = 0; n < 100000UL; n++ ) {
            Index u = word(n * multiplier1) & (size - 1);
            Index v = word(n * multiplier2) & (size - 1);
            const Index u01 = (u & ~(Index)3) | 1;
            const Index v01 = (v & ~(Index)3) | 1;
            const BOOLEAN alreadyInside = ((u01 & v01) & ~(Index)1) == 0 ? TRUE : FALSE;
            generator.foldSample(&u, &v);
            ASSERT_EQ(u & 1, (Index)1);
            ASSERT_EQ(v & 1, (Index)1);
            // Both below 2^31: the sum fits in 32 bits
            ASSERT_LE(u + v, size);
            if ( alreadyInside ) {
                ASSERT_EQ(u, u01);
                ASSERT_EQ(v, v01);
            }
        }
    }

    /**
    True when the first two components of the numberOfPoints points form a
    (t, m, 2)-net in base 2: every elementary interval [p 2^-d1, (p + 1) 2^-d1) x
    [q 2^-d2, (q + 1) 2^-d2) with d1 + d2 = m - t holds exactly 2^t points
    */
    static BOOLEAN isNet(const Index first[], const Index second[], Index numberOfPoints, unsigned numberOfBits,
                         unsigned m, unsigned t) {
        static int hits[4096];
        const unsigned q = m - t;
        unsigned d1;
        Index k;
        for ( d1 = 0; d1 <= q; d1++ ) {
            const unsigned d2 = q - d1;
            for ( k = 0; k < ((Index)1 << q); k++ ) {
                hits[k] = 0;
            }
            for ( k = 0; k < numberOfPoints; k++ ) {
                // A shift by the full width is undefined: 0 bits give cell 0
                const Index cell1 = d1 ? first[k] >> (numberOfBits - d1) : 0;
                const Index cell2 = d2 ? second[k] >> (numberOfBits - d2) : 0;
                hits[(cell1 << d2) | cell2]++;
            }
            for ( k = 0; k < ((Index)1 << q); k++ ) {
                if ( hits[k] != (1 << t) ) {
                    return FALSE;
                }
            }
        }
        return TRUE;
    }

    /**
    [NIED1988]: a base-2 Niederreiter sequence is a (t, s)-sequence, so every
    aligned block of 2^m points, m > t, is a (t, m, s)-net. Its first two
    components use the polynomials x (identity matrix: the van der Corput
    sequence) and x + 1 (the Pascal matrix mod 2), so in 2D t = 0: checked
    for m = 1 .. 12 on the blocks starting at index 0 (the skip is a multiple
    of 2^12), at 5 2^m and at farStart
    */
    static void checkFirstTwoComponentsAreZeroMNets(const Generator &generator, Index farStart) {
        static Index first[4096];
        static Index second[4096];
        unsigned m;
        int s;
        Index index;
        ASSERT_EQ(generator.getSkip() % ((Index)1 << 12), (Index)0);
        for ( m = 1; m <= 12; m++ ) {
            const Index size = (Index)1 << m;
            const Index starts[3] = {0, 5 * size, farStart};
            for ( s = 0; s < 3; s++ ) {
                const Index start = starts[s];
                for ( index = start; index < start + size; index++ ) {
                    Generator::Point point;
                    generator.getPoint(index, point);
                    first[index - start] = point[0];
                    second[index - start] = point[1];
                }
                ASSERT_TRUE(isNet(first, second, size, generator.getNumberOfBits(), m, 0));
            }
        }
    }

    /**
    Sequential definition of a digital sequence without Gray code [BRAT1992]:
    the point of the unskipped index i is the xor of the columns c_k of the
    generator matrices over the 1 bits k of i, so going from i to i + 1,
    which flips the trailing 1 bits of i and the 0 above them, xors the
    columns of those bits. The columns are read once through single-bit
    unskipped indices (the skip is a power of 2, its bit s apart):
    c_s = P(0), c_k = P(2^k) xor P(0) for k < s, c_k = P(2^k - skip) for k > s.
    The walk starts from the xor of the columns of start + skip, and every
    point is compared with the random access getPoint
    */
    static void checkSequentialDefinition(const Generator &generator, Index start, Index count) {
        enum { MAXIMUM_BITS = 32 };
        const unsigned bits = generator.getNumberOfBits();
        const Index skip = generator.getSkip();
        Index columns[MAXIMUM_BITS][4];
        Index state[4];
        Generator::Point origin;
        unsigned k;
        unsigned c;
        Index n;
        ASSERT_EQ(skip & (skip - 1), (Index)0);
        ASSERT_LE(bits, (unsigned)MAXIMUM_BITS);
        generator.getPoint(0, origin);
        for ( k = 0; k < bits; k++ ) {
            const Index bit = (Index)1 << k;
            Generator::Point point;
            if ( bit < skip ) {
                generator.getPoint(bit, point);
                for ( c = 0; c < 4; c++ ) {
                    columns[k][c] = point[c] ^ origin[c];
                }
            } else {
                generator.getPoint(bit - skip, point);
                for ( c = 0; c < 4; c++ ) {
                    columns[k][c] = point[c];
                }
            }
        }

        for ( c = 0; c < 4; c++ ) {
            state[c] = 0;
        }
        const Index first = start + skip;
        for ( k = 0; k < bits; k++ ) {
            if ( (first >> k) & 1 ) {
                for ( c = 0; c < 4; c++ ) {
                    state[c] ^= columns[k][c];
                }
            }
        }
        for ( n = start; n < start + count; n++ ) {
            Generator::Point point;
            generator.getPoint(n, point);
            for ( c = 0; c < 4; c++ ) {
                ASSERT_EQ(point[c], state[c]);
            }
            const Index i = n + skip;
            for ( k = 0; k < bits; k++ ) {
                for ( c = 0; c < 4; c++ ) {
                    state[c] ^= columns[k][c];
                }
                if ( ((i >> k) & 1) == 0 ) {
                    break;
                }
            }
        }
    }

    /**
    The generator matrix of component 1 (polynomial x + 1) is the Pascal
    matrix mod 2 [NIED1988], [BRAT1992]: bit k of the unskipped index i
    contributes binomial(k, j) mod 2 to the digit j of the component, the
    digit j being bit numberOfBits - 1 - j
    */
    static void checkSecondComponentIsPascalMatrixProduct(const Generator &generator, Index multiplier) {
        enum { MAXIMUM_BITS = 32 };
        const unsigned bits = generator.getNumberOfBits();
        int binomialMod2[MAXIMUM_BITS][MAXIMUM_BITS];
        Index column[MAXIMUM_BITS];
        unsigned k;
        unsigned j;
        Index n;
        ASSERT_LE(bits, (unsigned)MAXIMUM_BITS);
        for ( k = 0; k < bits; k++ ) {
            for ( j = 0; j < bits; j++ ) {
                binomialMod2[k][j] = 0;
            }
        }
        for ( k = 0; k < bits; k++ ) {
            binomialMod2[k][0] = 1;
            for ( j = 1; j <= k; j++ ) {
                binomialMod2[k][j] = (binomialMod2[k - 1][j - 1] + binomialMod2[k - 1][j]) % 2;
            }
        }
        // Column k: the digits binomial(k, j) mod 2 of bit k of the index
        for ( k = 0; k < bits; k++ ) {
            column[k] = 0;
            for ( j = 0; j <= k; j++ ) {
                if ( binomialMod2[k][j] ) {
                    column[k] |= (Index)1 << (bits - 1 - j);
                }
            }
        }
        for ( n = 0; n < 100000UL; n++ ) {
            // Below 2^(bits - 1), so that the unskipped index fits in bits bits
            const Index index = n < 1000 ? n : word(n * multiplier) & ((rangeSize(generator) >> 1) - 1);
            const Index i = index + generator.getSkip();
            Index expected = 0;
            Generator::Point point;
            for ( k = 0; k < bits; k++ ) {
                if ( (i >> k) & 1 ) {
                    expected ^= column[k];
                }
            }
            generator.getPoint(index, point);
            ASSERT_EQ(point[1], expected);
        }
    }

    /**
    Folding keeps the dyadic stratification: at every level k = 1 .. 6, all
    points of one cell of the 2^k x 2^k grid fold into one same cell, and
    over the 4^k cells each cell (p, q) of the triangle receives 2 cells
    when p + q < 2^k - 1 (below the anti-diagonal), 1 cell when
    p + q = 2^k - 1 (on it, half inside the triangle) and none above it:
    the fold maps the square two to one onto the triangle
    */
    static void checkFoldingKeepsStratification(const Generator &generator, Index lowBitsMultiplier) {
        static int received[64 * 64];
        const unsigned bits = generator.getNumberOfBits();
        unsigned k;
        Index p;
        Index q;
        Index sample;
        for ( k = 1; k <= 6; k++ ) {
            const Index cells = (Index)1 << k;
            const Index lowMask = ((Index)1 << (bits - k)) - 1;
            for ( p = 0; p < cells * cells; p++ ) {
                received[p] = 0;
            }
            for ( p = 0; p < cells; p++ ) {
                for ( q = 0; q < cells; q++ ) {
                    Index target = 0;
                    for ( sample = 0; sample < 4; sample++ ) {
                        Index u = (p << (bits - k)) | (word(sample * lowBitsMultiplier + p) & lowMask);
                        Index v = (q << (bits - k)) | (word(sample * lowBitsMultiplier * 3 + q) & lowMask);
                        generator.foldSample(&u, &v);
                        const Index cell = ((u >> (bits - k)) << k) | (v >> (bits - k));
                        if ( sample == 0 ) {
                            target = cell;
                        }
                        ASSERT_EQ(cell, target);
                    }
                    received[target]++;
                }
            }
            for ( p = 0; p < cells; p++ ) {
                for ( q = 0; q < cells; q++ ) {
                    const int expected = p + q < cells - 1 ? 2 : (p + q == cells - 1 ? 1 : 0);
                    ASSERT_EQ(received[p * cells + q], expected);
                }
            }
        }
    }

    /**
    Past the end of the index range the search fails and leaves index and
    point as they were: upwards from the last index, downwards from index 0
    through a box with no point among the indices below
    */
    static void checkOverflow(const Generator &generator) {
        Generator::Point point = {11, 22, 33, 44};
        const Index last = rangeSize(generator) - generator.getSkip() - 2;
        Index index = last;
        BOOLEAN failed = FALSE;
        Index cell;
        EXPECT_FALSE(generator.getNextPointInRange(&index, +1, 1, 0, 0, point));
        EXPECT_EQ(index, last);
        EXPECT_EQ(point[0], (Index)11);
        EXPECT_EQ(point[3], (Index)44);

        for ( cell = 0; cell < 256 && !failed; cell++ ) {
            const Index rmsb2 = cell << (generator.getNumberOfBits() - 8);
            index = 0;
            if ( !generator.getNextPointInRange(&index, -1, 8, 0, rmsb2, point) ) {
                failed = TRUE;
                EXPECT_EQ(index, (Index)0);
                EXPECT_EQ(point[1], (Index)22);
            }
        }
        EXPECT_TRUE(failed);
    }
};

#endif
