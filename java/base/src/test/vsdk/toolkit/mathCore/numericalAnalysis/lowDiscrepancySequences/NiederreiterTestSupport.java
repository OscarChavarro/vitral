package vsdk.toolkit.mathCore.numericalAnalysis.lowDiscrepancySequences;

import java.util.ArrayList;
import java.util.List;

import static org.assertj.core.api.Assertions.assertThat;

/**
Checks shared by the tests of Niederreiter31 and Niederreiter63, written
from the definitions of [NIED1988], [BRAT1992] and the dyadic boxes of
NiederreiterCore nextInRange, independently of the generator code.

Port note: the cpp class is a template over the generator. Here the
generator is seen through the Generator interface, which widens its Index
to a long read as unsigned: Niederreiter31 indices and components (cpp
`unsigned`) are zero-extended, Niederreiter63 ones are kept as they are.
Every value the checks build stays below 2^32 for Niederreiter31 where cpp
would wrap modulo 2^32, so the widened arithmetic gives the same values.
*/
final class NiederreiterTestSupport
{
    /** A Niederreiter generator, its Index widened to an unsigned long */
    interface Generator
    {
        int getDimension();

        int getNumberOfBits();

        long getSkip();

        void getPoint(long index, long[] point);

        boolean getNextPointInRange(long[] index, int direction, int nmsb, long msb1, long rmsb2, long[] point);

        void foldSample(long[] xi1, long[] xi2);
    }

    private NiederreiterTestSupport()
    {
    }

    /** The 31-bit generator: its int indices and components zero-extended */
    static Generator of(Niederreiter31 generator)
    {
        return new Generator()
        {
            @Override
            public int getDimension()
            {
                return generator.getDimension();
            }

            @Override
            public int getNumberOfBits()
            {
                return generator.getNumberOfBits();
            }

            @Override
            public long getSkip()
            {
                return Integer.toUnsignedLong(generator.getSkip());
            }

            @Override
            public void getPoint(long index, long[] point)
            {
                final int[] narrowPoint = new int[point.length];
                generator.getPoint((int)index, narrowPoint);
                widen(narrowPoint, point);
            }

            @Override
            public boolean getNextPointInRange(long[] index, int direction, int nmsb, long msb1, long rmsb2,
                long[] point)
            {
                final int[] narrowIndex = {(int)index[0]};
                final int[] narrowPoint = narrow(point);
                final boolean found = generator.getNextPointInRange(narrowIndex, direction, nmsb, (int)msb1,
                    (int)rmsb2, narrowPoint);
                index[0] = Integer.toUnsignedLong(narrowIndex[0]);
                widen(narrowPoint, point);
                return found;
            }

            @Override
            public void foldSample(long[] xi1, long[] xi2)
            {
                final int[] narrow1 = {(int)xi1[0]};
                final int[] narrow2 = {(int)xi2[0]};
                generator.foldSample(narrow1, narrow2);
                xi1[0] = Integer.toUnsignedLong(narrow1[0]);
                xi2[0] = Integer.toUnsignedLong(narrow2[0]);
            }
        };
    }

    /** The 63-bit generator, as it is */
    static Generator of(Niederreiter63 generator)
    {
        return new Generator()
        {
            @Override
            public int getDimension()
            {
                return generator.getDimension();
            }

            @Override
            public int getNumberOfBits()
            {
                return generator.getNumberOfBits();
            }

            @Override
            public long getSkip()
            {
                return generator.getSkip();
            }

            @Override
            public void getPoint(long index, long[] point)
            {
                generator.getPoint(index, point);
            }

            @Override
            public boolean getNextPointInRange(long[] index, int direction, int nmsb, long msb1, long rmsb2,
                long[] point)
            {
                return generator.getNextPointInRange(index, direction, nmsb, msb1, rmsb2, point);
            }

            @Override
            public void foldSample(long[] xi1, long[] xi2)
            {
                generator.foldSample(xi1, xi2);
            }
        };
    }

    private static int[] narrow(long[] values)
    {
        final int[] result = new int[values.length];
        for ( int k = 0; k < values.length; k++ ) {
            result[k] = (int)values[k];
        }
        return result;
    }

    private static void widen(int[] values, long[] result)
    {
        for ( int k = 0; k < values.length; k++ ) {
            result[k] = Integer.toUnsignedLong(values[k]);
        }
    }

    /** numberOfBits-bit radical inverse: bit k of n goes to bit numberOfBits - 1 - k */
    static long mirroredBits(long n, int numberOfBits)
    {
        long result = 0;
        for ( int k = 0; k < numberOfBits; k++ ) {
            if ( ((n >>> k) & 1) != 0 ) {
                result |= 1L << (numberOfBits - 1 - k);
            }
        }
        return result;
    }

    /** 2^numberOfBits (2^63 is Long.MIN_VALUE read as unsigned) */
    static long rangeSize(Generator generator)
    {
        return 1L << generator.getNumberOfBits();
    }

    /**
    True when the first two components lie in the dyadic box of
    getNextPointInRange: the nmsb most significant bits of component 0 are
    those of the radical inverse of msb1, and those of component 1 are rmsb2
    */
    static boolean inBox(long[] point, int numberOfBits, int nmsb, long msb1, long rmsb2)
    {
        if ( nmsb == 0 ) {
            return true;
        }
        final int shift = numberOfBits - nmsb;
        final long mask = (1L << nmsb) - 1;
        return (point[0] >>> shift) == (mirroredBits(msb1 & mask, numberOfBits) >>> shift) &&
            (point[1] >>> shift) == (rmsb2 >>> shift);
    }

    /**
    For every box of up to nmsb = 4 bits and several start indices, in both
    directions: the point found lies in the box, equals getPoint of the index
    returned, and no index between the start and it has a point in the box
    */
    static void checkRangeSearch(Generator generator)
    {
        final int bits = generator.getNumberOfBits();
        for ( int nmsb = 0; nmsb <= 4; nmsb++ ) {
            final long cells = 1L << (2 * nmsb);
            for ( long cell = 0; cell < cells; cell += 1 + cells / 16 ) {
                final long msb1 = cell & ((1L << nmsb) - 1);
                final long rmsb2 = nmsb != 0 ? (cell >>> nmsb) << (bits - nmsb) : 0;
                for ( long start = 5000; start < 200000; start += 48611 ) {
                    for ( int direction = -1; direction <= 1; direction += 2 ) {
                        final long[] index = {start};
                        final long[] point = new long[4];
                        assertThat(generator.getNextPointInRange(index, direction, nmsb, msb1, rmsb2, point)).isTrue();
                        assertThat(inBox(point, bits, nmsb, msb1, rmsb2)).as("nmsb %d cell %d", nmsb, cell).isTrue();
                        final long[] expected = new long[4];
                        generator.getPoint(index[0], expected);
                        for ( int c = 0; c < generator.getDimension(); c++ ) {
                            assertThat(point[c]).isEqualTo(expected[c]);
                        }
                        final long first = direction > 0 ? start : index[0] + 1;
                        final long last = direction > 0 ? index[0] : start + 1;
                        if ( direction > 0 ) {
                            assertThat(Long.compareUnsigned(index[0], start)).isGreaterThanOrEqualTo(0);
                        }
                        else {
                            assertThat(Long.compareUnsigned(index[0], start)).isLessThanOrEqualTo(0);
                        }
                        for ( long skipped = first; Long.compareUnsigned(skipped, last) < 0; skipped++ ) {
                            final long[] other = new long[4];
                            generator.getPoint(skipped, other);
                            assertThat(inBox(other, bits, nmsb, msb1, rmsb2))
                                .as("index %d in the box was skipped, nmsb %d cell %d start %d direction %d",
                                    skipped, nmsb, cell, start, direction)
                                .isFalse();
                        }
                    }
                }
            }
        }
    }

    /** Each component alone: an aligned block of 2^k points has one point in each of 2^k cells */
    static void checkComponentStratification(Generator generator)
    {
        final int k = 10;
        final long n = 1L << k;
        // The skip is a multiple of n, so index 0 starts an aligned block
        assertThat(Long.remainderUnsigned(generator.getSkip(), n)).isZero();
        for ( int c = 0; c < generator.getDimension(); c++ ) {
            final int[] hits = new int[(int)n];
            for ( long index = 0; index < n; index++ ) {
                final long[] point = new long[4];
                generator.getPoint(index, point);
                hits[(int)(point[c] >>> (generator.getNumberOfBits() - k))]++;
            }
            for ( int cell = 0; cell < n; cell++ ) {
                assertThat(hits[cell]).as("component %d cell %d", c, cell).isEqualTo(1);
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
    static void checkFolding(Generator generator, long multiplier1, long multiplier2)
    {
        final long size = rangeSize(generator);
        for ( long n = 0; n < 100000; n++ ) {
            final long[] u = {(n * multiplier1) & (size - 1)};
            final long[] v = {(n * multiplier2) & (size - 1)};
            final long u01 = (u[0] & ~3L) | 1;
            final long v01 = (v[0] & ~3L) | 1;
            final boolean alreadyInside = ((u01 & v01) & ~1L) == 0;
            generator.foldSample(u, v);
            assertThat(u[0] & 1).isEqualTo(1L);
            assertThat(v[0] & 1).isEqualTo(1L);
            // u and v are below 2^63, so their sum does not overflow an unsigned long
            assertThat(Long.compareUnsigned(u[0] + v[0], size)).as("n %d", n).isLessThanOrEqualTo(0);
            if ( alreadyInside ) {
                assertThat(u[0]).isEqualTo(u01);
                assertThat(v[0]).isEqualTo(v01);
            }
        }
    }

    /**
    True when the first two components of the points form a (t, m, 2)-net in
    base 2: every elementary interval [p 2^-d1, (p + 1) 2^-d1) x
    [q 2^-d2, (q + 1) 2^-d2) with d1 + d2 = m - t holds exactly 2^t points
    */
    static boolean isNet(List<long[]> points, int numberOfBits, int m, int t)
    {
        final int q = m - t;
        for ( int d1 = 0; d1 <= q; d1++ ) {
            final int d2 = q - d1;
            final int[] hits = new int[1 << q];
            for ( long[] p : points ) {
                // A shift by the full width is undefined in cpp: 0 bits give cell 0
                final long cell1 = d1 != 0 ? p[0] >>> (numberOfBits - d1) : 0;
                final long cell2 = d2 != 0 ? p[1] >>> (numberOfBits - d2) : 0;
                hits[(int)((cell1 << d2) | cell2)]++;
            }
            for ( int count : hits ) {
                if ( count != (1 << t) ) {
                    return false;
                }
            }
        }
        return true;
    }

    /**
    [NIED1988]: a base-2 Niederreiter sequence is a (t, s)-sequence, so every
    aligned block of 2^m points, m > t, is a (t, m, s)-net. Its first two
    components use the polynomials x (identity matrix: the van der Corput
    sequence) and x + 1 (the Pascal matrix mod 2), so in 2D t = 0: checked
    for m = 1 .. 12 on the blocks starting at index 0 (the skip is a multiple
    of 2^12), at 5 2^m and at farStart
    */
    static void checkFirstTwoComponentsAreZeroMNets(Generator generator, long farStart)
    {
        assertThat(Long.remainderUnsigned(generator.getSkip(), 1L << 12)).isZero();
        for ( int m = 1; m <= 12; m++ ) {
            final long size = 1L << m;
            final long[] starts = {0, 5 * size, farStart};
            for ( long start : starts ) {
                final List<long[]> points = new ArrayList<>();
                for ( long index = start; index < start + size; index++ ) {
                    final long[] point = new long[4];
                    generator.getPoint(index, point);
                    points.add(new long[] {point[0], point[1]});
                }
                assertThat(isNet(points, generator.getNumberOfBits(), m, 0)).as("m %d start %d", m, start).isTrue();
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
    static void checkSequentialDefinition(Generator generator, long start, long count)
    {
        final int bits = generator.getNumberOfBits();
        final long skip = generator.getSkip();
        assertThat(skip & (skip - 1)).isZero();
        final long[][] columns = new long[bits][4];
        final long[] origin = new long[4];
        generator.getPoint(0, origin);
        for ( int k = 0; k < bits; k++ ) {
            final long bit = 1L << k;
            final long[] point = new long[4];
            if ( Long.compareUnsigned(bit, skip) < 0 ) {
                generator.getPoint(bit, point);
                for ( int c = 0; c < 4; c++ ) {
                    columns[k][c] = point[c] ^ origin[c];
                }
            }
            else {
                generator.getPoint(bit - skip, point);
                for ( int c = 0; c < 4; c++ ) {
                    columns[k][c] = point[c];
                }
            }
        }

        final long[] state = new long[4];
        final long first = start + skip;
        for ( int k = 0; k < bits; k++ ) {
            if ( ((first >>> k) & 1) != 0 ) {
                for ( int c = 0; c < 4; c++ ) {
                    state[c] ^= columns[k][c];
                }
            }
        }
        for ( long n = start; Long.compareUnsigned(n, start + count) < 0; n++ ) {
            final long[] point = new long[4];
            generator.getPoint(n, point);
            for ( int c = 0; c < 4; c++ ) {
                assertThat(point[c]).as("index %d component %d", n, c).isEqualTo(state[c]);
            }
            final long i = n + skip;
            for ( int k = 0; k < bits; k++ ) {
                for ( int c = 0; c < 4; c++ ) {
                    state[c] ^= columns[k][c];
                }
                if ( ((i >>> k) & 1) == 0 ) {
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
    static void checkSecondComponentIsPascalMatrixProduct(Generator generator, long multiplier)
    {
        final int bits = generator.getNumberOfBits();
        final int[][] pascal = new int[bits][bits];
        for ( int k = 0; k < bits; k++ ) {
            pascal[k][0] = 1;
            for ( int j = 1; j <= k; j++ ) {
                pascal[k][j] = (pascal[k - 1][j - 1] + pascal[k - 1][j]) % 2;
            }
        }
        // Column k: the digits binomial(k, j) mod 2 of bit k of the index
        final long[] column = new long[bits];
        for ( int k = 0; k < bits; k++ ) {
            for ( int j = 0; j <= k; j++ ) {
                if ( pascal[k][j] != 0 ) {
                    column[k] |= 1L << (bits - 1 - j);
                }
            }
        }
        for ( long n = 0; n < 100000; n++ ) {
            // Below 2^(bits - 1), so that the unskipped index fits in bits bits
            final long index = n < 1000 ? n : (n * multiplier) & ((rangeSize(generator) >>> 1) - 1);
            final long i = index + generator.getSkip();
            long expected = 0;
            for ( int k = 0; k < bits; k++ ) {
                if ( ((i >>> k) & 1) != 0 ) {
                    expected ^= column[k];
                }
            }
            final long[] point = new long[4];
            generator.getPoint(index, point);
            assertThat(point[1]).as("index %d", index).isEqualTo(expected);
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
    static void checkFoldingKeepsStratification(Generator generator, long lowBitsMultiplier)
    {
        final int bits = generator.getNumberOfBits();
        for ( int k = 1; k <= 6; k++ ) {
            final long cells = 1L << k;
            final long lowMask = (1L << (bits - k)) - 1;
            final int[] received = new int[(int)(cells * cells)];
            for ( long p = 0; p < cells; p++ ) {
                for ( long q = 0; q < cells; q++ ) {
                    long target = 0;
                    for ( long sample = 0; sample < 4; sample++ ) {
                        final long[] u = {(p << (bits - k)) | ((sample * lowBitsMultiplier + p) & lowMask)};
                        final long[] v = {(q << (bits - k)) | ((sample * lowBitsMultiplier * 3 + q) & lowMask)};
                        generator.foldSample(u, v);
                        final long cell = ((u[0] >>> (bits - k)) << k) | (v[0] >>> (bits - k));
                        if ( sample == 0 ) {
                            target = cell;
                        }
                        assertThat(cell).as("level %d cell %d,%d sample %d", k, p, q, sample).isEqualTo(target);
                    }
                    received[(int)target]++;
                }
            }
            for ( long p = 0; p < cells; p++ ) {
                for ( long q = 0; q < cells; q++ ) {
                    final int expected = p + q < cells - 1 ? 2 : (p + q == cells - 1 ? 1 : 0);
                    assertThat(received[(int)(p * cells + q)]).as("level %d cell %d,%d", k, p, q).isEqualTo(expected);
                }
            }
        }
    }

    /**
    Past the end of the index range the search fails and leaves index and
    point as they were: upwards from the last index, downwards from index 0
    through a box with no point among the indices below
    */
    static void checkOverflow(Generator generator)
    {
        final long[] point = {11, 22, 33, 44};
        final long last = rangeSize(generator) - generator.getSkip() - 2;
        final long[] index = {last};
        assertThat(generator.getNextPointInRange(index, +1, 1, 0, 0, point)).isFalse();
        assertThat(index[0]).isEqualTo(last);
        assertThat(point[0]).isEqualTo(11L);
        assertThat(point[3]).isEqualTo(44L);

        boolean failed = false;
        for ( long cell = 0; cell < 256 && !failed; cell++ ) {
            final long rmsb2 = cell << (generator.getNumberOfBits() - 8);
            index[0] = 0;
            if ( !generator.getNextPointInRange(index, -1, 8, 0, rmsb2, point) ) {
                failed = true;
                assertThat(index[0]).isZero();
                assertThat(point[1]).isEqualTo(22L);
            }
        }
        assertThat(failed).isTrue();
    }
}
