package vsdk.toolkit.mathCore.numericalAnalysis.lowDiscrepancySequences;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.numericalAnalysis.CharacterizationHash;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatCode;
import static org.assertj.core.api.Assertions.assertThatExceptionOfType;

class SobolTest
{
    // Documented limits: 5 dimensions, 30 bits, 65 leading points dropped
    private static final int MAXIMUM_DIMENSION = 5;
    private static final int NUMBER_OF_BITS = 30;
    private static final int SKIP = 64;

    private static final SobolDirectionNumbers[] BOTH_SETS = {
        SobolDirectionNumbers.RENDERPARK, SobolDirectionNumbers.BRATLEY_FOX_JOE_KUO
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
    Algorithm 659 data (POLY, VINIT), independently of the generator's tables.
    The values m_j are kept in oddIntegers
    */
    private static final class SobolOracle
    {
        private final int dimension;
        private final long[][] oddIntegers = new long[MAXIMUM_DIMENSION][NUMBER_OF_BITS + 1];

        SobolOracle(int dimension, SobolDirectionNumbers set)
        {
            this.dimension = dimension;
            // RENDERPARK: x + 1, x^2 + x + 1, x^3 + x + 1, x^4 + x + 1, x^5 + x^2 + 1, all m_k = 1.
            // BRATLEY_FOX_JOE_KUO: all-ones coordinate, then x + 1, x^2 + x + 1,
            // x^3 + x + 1, x^3 + x^2 + 1 with VINIT rows (1), (1, 1), (1, 3, 7), (1, 1, 5).
            // interior[i][k - 1] is a_k, the coefficient of x^(d - k)
            final boolean renderPark = set == SobolDirectionNumbers.RENDERPARK;
            final int[] degreeRenderPark = {1, 2, 3, 4, 5};
            final int[][] interiorRenderPark = {
                {0, 0, 0, 0}, {1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 1, 0}};
            final int[] degreeBratleyFox = {0, 1, 2, 3, 3};
            final int[][] interiorBratleyFox = {
                {0, 0, 0, 0}, {0, 0, 0, 0}, {1, 0, 0, 0}, {0, 1, 0, 0}, {1, 0, 0, 0}};
            final long[][] initialBratleyFox = {
                {0, 0, 0, 0, 0}, {1, 0, 0, 0, 0}, {1, 1, 0, 0, 0}, {1, 3, 7, 0, 0}, {1, 1, 5, 0, 0}};
            for ( int i = 0; i < dimension; i++ ) {
                final int d = renderPark ? degreeRenderPark[i] : degreeBratleyFox[i];
                for ( int j = 1; j <= NUMBER_OF_BITS; j++ ) {
                    if ( d == 0 ) {
                        oddIntegers[i][j] = 1;
                        continue;
                    }
                    if ( j <= d ) {
                        oddIntegers[i][j] = renderPark ? 1 : initialBratleyFox[i][j - 1];
                        continue;
                    }
                    long value = oddIntegers[i][j - d] ^ (oddIntegers[i][j - d] << d);
                    for ( int k = 1; k < d; k++ ) {
                        if ( (renderPark ? interiorRenderPark[i][k - 1] : interiorBratleyFox[i][k - 1]) != 0 ) {
                            value ^= oddIntegers[i][j - k] << k;
                        }
                    }
                    oddIntegers[i][j] = value;
                }
            }
        }

        long getM(int i, int j)
        {
            return oddIntegers[i][j];
        }

        void point(int seed, double[] x)
        {
            final int n = seed + SKIP + 1;
            final int gray = n ^ (n >>> 1);
            for ( int i = 0; i < dimension; i++ ) {
                // Fixed point with NUMBER_OF_BITS fraction bits: m_j 2^-j = m_j 2^(B - j) / 2^B
                long sum = 0;
                for ( int j = 1; j <= NUMBER_OF_BITS; j++ ) {
                    if ( ((gray >>> (j - 1)) & 1) != 0 ) {
                        sum ^= oddIntegers[i][j] << (NUMBER_OF_BITS - j);
                    }
                }
                x[i] = (double)sum / (double)(1L << NUMBER_OF_BITS);
            }
        }

        /**
        Coordinate i of the natural-order point of index g (unsigned), before the
        Gray code ordering: the xor of m_j 2^-j over the 1 bits j of g, as an
        integer with NUMBER_OF_BITS fraction bits
        */
        long naturalOrderCoordinate(int i, int g)
        {
            long sum = 0;
            for ( int j = 1; j <= NUMBER_OF_BITS; j++ ) {
                if ( ((g >>> (j - 1)) & 1) != 0 ) {
                    sum ^= oddIntegers[i][j] << (NUMBER_OF_BITS - j);
                }
            }
            return sum;
        }
    }

    /**
    Two seeds whose indices seed + 65 have Gray codes that differ only in bit
    j - 1: a base index of 128 (Gray code 192) and the index whose Gray code is
    192 xor 2^(j - 1), j = 1 .. 7. Both seeds are nonnegative. seed1 and seed2
    are one-element output holders
    */
    private static void seedsDifferingInGrayBit(int j, int[] seed1, int[] seed2)
    {
        final int baseIndex = 128;
        final int grayCode = (baseIndex ^ (baseIndex >>> 1)) ^ (1 << (j - 1));
        // Inverse Gray code: prefix xor of the bits from the top
        int index = 0;
        for ( int g = grayCode; g != 0; g >>>= 1 ) {
            index ^= g;
        }
        seed1[0] = baseIndex - SKIP - 1;
        seed2[0] = index - SKIP - 1;
    }

    // Coordinate in [0, 1) as an integer with NUMBER_OF_BITS fraction bits (exact)
    private static long toInteger(double x)
    {
        return (long)(x * (double)(1L << NUMBER_OF_BITS));
    }

    @Test
    void given_everyDimensionAndSet_when_constructed_then_gettersDescribeTheSequence()
    {
        for ( SobolDirectionNumbers set : BOTH_SETS ) {
            for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
                // 1. Arrange and 2. Action
                final Sobol sobol = new Sobol(dimension, set);

                // 3. Assert
                assertThat(sobol.getDimension()).isEqualTo(dimension);
                assertThat(sobol.getDirectionNumberSet()).isEqualTo(set);
                assertThat(sobol.getSkip()).isEqualTo(SKIP);
                assertThat(sobol.getMaximumSeed()).isEqualTo((1 << NUMBER_OF_BITS) - 1 - SKIP - 1);
            }
        }
    }

    @Test
    void given_eachSet_when_pointsGenerated_then_matchRecurrenceDefinition()
    {
        for ( SobolDirectionNumbers set : BOTH_SETS ) {
            // 1. Arrange
            final Sobol sobol = new Sobol(MAXIMUM_DIMENSION, set);
            final SobolOracle oracle = new SobolOracle(MAXIMUM_DIMENSION, set);
            final List<Integer> seeds = new ArrayList<>();
            for ( int seed = 0; seed < 100000; seed++ ) {
                seeds.add(seed);
            }
            for ( int seed = sobol.getMaximumSeed() - 1000; seed <= sobol.getMaximumSeed(); seed++ ) {
                seeds.add(seed);
            }

            for ( int seed : seeds ) {
                // 2. Action
                final double[] x = new double[MAXIMUM_DIMENSION];
                final double[] expected = new double[MAXIMUM_DIMENSION];
                sobol.getPoint(seed, x);
                oracle.point(seed, expected);

                // 3. Assert
                for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                    assertThat(x[i]).as("set %s seed %d coordinate %d", set, seed, i).isEqualTo(expected[i]);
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
    @Test
    void given_renderParkSet_when_grayCodesDifferInOneBit_then_directionNumbersOfPolynomialXPlus1()
    {
        // 1. Arrange
        final Sobol sobol = new Sobol(1, SobolDirectionNumbers.RENDERPARK);
        final long[] expected = {1, 3, 5, 15, 17, 51};

        for ( int j = 1; j <= 6; j++ ) {
            // 2. Action
            final int[] seed1 = new int[1];
            final int[] seed2 = new int[1];
            seedsDifferingInGrayBit(j, seed1, seed2);
            assertThat(seed1[0]).isGreaterThanOrEqualTo(0);
            assertThat(seed2[0]).isGreaterThanOrEqualTo(0);
            final double[] x1 = new double[1];
            final double[] x2 = new double[1];
            sobol.getPoint(seed1[0], x1);
            sobol.getPoint(seed2[0], x2);

            // 3. Assert
            assertThat(toInteger(x1[0]) ^ toInteger(x2[0])).as("m_%d", j)
                .isEqualTo(expected[j - 1] << (NUMBER_OF_BITS - j));
        }
    }

    /**
    [BRAT1988] section 2, worked example with the polynomial x^3 + x + 1 and
    m_1, m_2, m_3 = 1, 3, 7: the recurrence gives m_4 = 5 and m_5 = 7 (v_4 =
    0.0101, v_5 = 0.00111 in binary). In the Bratley-Fox set that polynomial is
    coordinate 4
    */
    @Test
    void given_bratleyFoxSet_when_directionNumbersOfX3PlusXPlus1_then_matchWorkedExample()
    {
        // 1. Arrange
        final Sobol sobol = new Sobol(4, SobolDirectionNumbers.BRATLEY_FOX_JOE_KUO);
        final long[] expected = {1, 3, 7, 5, 7};

        for ( int j = 1; j <= 5; j++ ) {
            // 2. Action
            final int[] seed1 = new int[1];
            final int[] seed2 = new int[1];
            seedsDifferingInGrayBit(j, seed1, seed2);
            assertThat(seed1[0]).isGreaterThanOrEqualTo(0);
            assertThat(seed2[0]).isGreaterThanOrEqualTo(0);
            final double[] x1 = new double[4];
            final double[] x2 = new double[4];
            sobol.getPoint(seed1[0], x1);
            sobol.getPoint(seed2[0], x2);

            // 3. Assert
            assertThat(toInteger(x1[3]) ^ toInteger(x2[3])).as("m_%d", j)
                .isEqualTo(expected[j - 1] << (NUMBER_OF_BITS - j));
        }
        // The oracle's recurrence gives the same numbers, for every j
        final SobolOracle oracle = new SobolOracle(4, SobolDirectionNumbers.BRATLEY_FOX_JOE_KUO);
        for ( int j = 1; j <= 5; j++ ) {
            assertThat(oracle.getM(3, j)).as("m_%d", j).isEqualTo(expected[j - 1]);
        }
    }

    // The first coordinate of the Bratley-Fox set (every m_j = 1) is the van der
    // Corput sequence of the Gray code index
    @Test
    void given_bratleyFoxSet_when_firstCoordinate_then_radicalInverseOfGrayIndex()
    {
        // 1. Arrange
        final Sobol sobol = new Sobol(1, SobolDirectionNumbers.BRATLEY_FOX_JOE_KUO);

        for ( int seed = 0; seed < 100000; seed++ ) {
            // 2. Action
            final double[] x = new double[1];
            sobol.getPoint(seed, x);

            // 3. Assert
            final int n = seed + SKIP + 1;
            int gray = n ^ (n >>> 1);
            double expected = 0.0;
            double f = 0.5;
            for ( int k = 0; k < NUMBER_OF_BITS; k++, gray >>>= 1, f *= 0.5 ) {
                expected += (gray & 1) * f;
            }
            assertThat(x[0]).as("seed %d", seed).isEqualTo(expected);
        }
    }

    /**
    Sobol sequences are (t, s)-sequences in base 2: every aligned block of 2^k
    points has one point in each of the 2^k cells of each 1D projection
    */
    @Test
    void given_eachSetAndCoordinate_when_alignedBlockOfPoints_then_oneInEachCell()
    {
        for ( SobolDirectionNumbers set : BOTH_SETS ) {
            // 1. Arrange
            final Sobol sobol = new Sobol(MAXIMUM_DIMENSION, set);
            final int n = 1024;
            // Index seed + SKIP + 1 multiple of n
            final int firstSeed = n - SKIP - 1;

            for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                final int[] hits = new int[n];

                // 2. Action
                for ( int seed = firstSeed; seed < firstSeed + n; seed++ ) {
                    final double[] x = new double[MAXIMUM_DIMENSION];
                    sobol.getPoint(seed, x);
                    hits[(int)(x[i] * n)]++;
                }

                // 3. Assert
                for ( int c = 0; c < n; c++ ) {
                    assertThat(hits[c]).as("set %s coordinate %d cell %d", set, i, c).isEqualTo(1);
                }
            }
        }
    }

    @Test
    void given_eachSet_when_pointsGenerated_then_allInUnitInterval()
    {
        for ( SobolDirectionNumbers set : BOTH_SETS ) {
            // 1. Arrange
            final Sobol sobol = new Sobol(MAXIMUM_DIMENSION, set);
            final double[] x = new double[MAXIMUM_DIMENSION];

            for ( int seed = 0; seed < 100000; seed++ ) {
                // 2. Action
                sobol.getPoint(seed, x);

                // 3. Assert
                for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                    assertThat(x[i]).isGreaterThanOrEqualTo(0.0);
                    assertThat(x[i]).isLessThan(1.0);
                }
            }
        }
    }

    // Hashes of the first 200000 points from the static implementation before its immutable
    // redesign (RenderPark, 2026), which always used the RenderPark set
    @Test
    void given_renderParkSet_when_pointsHashed_then_matchPreRedesignOutput()
    {
        final long[] expected = {
            0xb27eb5f7c5c0cf46L, 0xeeec986d777c1ffeL, 0x2c2e2e658975096eL, 0xf95de14ff2e729b4L, 0xf69f1a41813040e7L
        };
        for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange
            final Sobol sobol = new Sobol(dimension, SobolDirectionNumbers.RENDERPARK);
            final CharacterizationHash hash = new CharacterizationHash();
            final double[] x = new double[MAXIMUM_DIMENSION];

            // 2. Action
            for ( int seed = 0; seed < 200000; seed++ ) {
                sobol.getPoint(seed, x);
                for ( int i = 0; i < dimension; i++ ) {
                    hash.addDouble(x[i]);
                }
            }

            // 3. Assert
            assertThat(hash.getHash()).as("dimension %d", dimension).isEqualTo(expected[dimension - 1]);
        }
    }

    // Fixed bug: seeds up to 2^31 - 66 were accepted, but an index of 2^30 or
    // more reads a direction number past the NUMBER_OF_BITS of each coordinate
    @Test
    void given_maximumSeed_when_indexComputed_then_fitsNumberOfBits()
    {
        // 1. Arrange and 2. Action
        final Sobol sobol = new Sobol(1, SobolDirectionNumbers.RENDERPARK);
        final long lastIndex = (long)sobol.getMaximumSeed() + sobol.getSkip() + 1;

        // 3. Assert
        assertThat(lastIndex).isEqualTo((1L << NUMBER_OF_BITS) - 1);
    }

    @Test
    void given_invalidDimension_when_constructed_then_fatalError()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);

        // 2. Action and 3. Assert
        for ( SobolDirectionNumbers set : BOTH_SETS ) {
            assertThatExceptionOfType(VSDKFatalException.class).isThrownBy(() -> new Sobol(0, set));
            assertThatExceptionOfType(VSDKFatalException.class)
                .isThrownBy(() -> new Sobol(MAXIMUM_DIMENSION + 1, set));
        }
    }

    @Test
    void given_seedOutsideRange_when_pointRequested_then_fatalError()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);
        final Sobol sobol = new Sobol(2, SobolDirectionNumbers.BRATLEY_FOX_JOE_KUO);
        final double[] x = new double[2];

        // 2. Action and 3. Assert
        assertThatExceptionOfType(VSDKFatalException.class).isThrownBy(() -> sobol.getPoint(-1, x));
        assertThatCode(() -> sobol.getPoint(sobol.getMaximumSeed(), x)).doesNotThrowAnyException();
        assertThatExceptionOfType(VSDKFatalException.class)
            .isThrownBy(() -> sobol.getPoint(sobol.getMaximumSeed() + 1, x));
    }

    /**
    True when the 2^m points, coordinates as integers with NUMBER_OF_BITS
    fraction bits (pairs as long[2]), form a (t, m, 2)-net in base 2: every
    elementary interval [p 2^-d1, (p + 1) 2^-d1) x [q 2^-d2, (q + 1) 2^-d2)
    with d1 + d2 = m - t holds exactly 2^t points
    */
    private static boolean isNet(List<long[]> points, int numberOfBits, int m, int t)
    {
        final int q = m - t;
        for ( int d1 = 0; d1 <= q; d1++ ) {
            final int d2 = q - d1;
            final int[] hits = new int[1 << q];
            for ( long[] p : points ) {
                hits[(int)(((p[0] >> (numberOfBits - d1)) << d2) | (p[1] >> (numberOfBits - d2)))]++;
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
    Coordinates 0 and 1 of the aligned blocks of 2^m points, m = 1 .. 10, whose
    indices seed + 65 are j 2^m .. (j + 1) 2^m - 1: the first block past the
    skipped points, the next one, and one near 2^29
    */
    private static List<List<long[]>> alignedBlocksOfFirstTwoCoordinates(Sobol sobol, List<Integer> mOfBlock)
    {
        final List<List<long[]>> blocks = new ArrayList<>();
        for ( int m = 1; m <= 10; m++ ) {
            final long size = 1L << m;
            final long firstAligned = (SKIP + 1 + size - 1) / size * size;
            final long[] starts = {firstAligned, firstAligned + size, (1L << 29) + 3 * size};
            for ( long start : starts ) {
                final List<long[]> points = new ArrayList<>();
                for ( long index = start; index < start + size; index++ ) {
                    final double[] x = new double[2];
                    sobol.getPoint((int)(index - SKIP - 1), x);
                    points.add(new long[] {toInteger(x[0]), toInteger(x[1])});
                }
                blocks.add(points);
                mOfBlock.add(m);
            }
        }
        return blocks;
    }

    /**
    Antonov-Saleev [ANTO1979], [BRAT1988]: in Gray code order, consecutive
    points differ in one direction number, the one of the lowest 0 bit c of
    the index n = seed + 65 (n and n + 1 have Gray codes that differ in bit c):
    x(n + 1) = x(n) xor m_c 2^-c
    */
    @Test
    void given_consecutiveSeeds_when_pointsCompared_then_differByOneDirectionNumber()
    {
        for ( SobolDirectionNumbers set : BOTH_SETS ) {
            // 1. Arrange
            final Sobol sobol = new Sobol(MAXIMUM_DIMENSION, set);
            final SobolOracle oracle = new SobolOracle(MAXIMUM_DIMENSION, set);
            final List<Integer> seeds = new ArrayList<>();
            for ( int seed = 0; seed < 70000; seed++ ) {
                seeds.add(seed);
            }
            for ( int seed = sobol.getMaximumSeed() - 1000; seed < sobol.getMaximumSeed(); seed++ ) {
                seeds.add(seed);
            }

            for ( int seed : seeds ) {
                // 2. Action
                final double[] x = new double[MAXIMUM_DIMENSION];
                final double[] next = new double[MAXIMUM_DIMENSION];
                sobol.getPoint(seed, x);
                sobol.getPoint(seed + 1, next);

                // 3. Assert
                final int n = seed + SKIP + 1;
                int c = 1;
                while ( ((n >>> (c - 1)) & 1) != 0 ) {
                    c++;
                }
                for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                    assertThat(toInteger(next[i]) ^ toInteger(x[i])).as("set %s seed %d coordinate %d", set, seed, i)
                        .isEqualTo(oracle.getM(i, c) << (NUMBER_OF_BITS - c));
                }
            }
        }
    }

    /**
    The Gray code g(n) = n xor (n >> 1) maps the aligned block of indices
    j 2^m .. (j + 1) 2^m - 1 onto the aligned block of g(j): the Gray code
    order only permutes the points of each block of the natural order
    */
    @Test
    void given_alignedBlock_when_grayCodeOrdered_then_sameSetAsNaturalOrderBlock()
    {
        for ( SobolDirectionNumbers set : BOTH_SETS ) {
            // 1. Arrange
            final Sobol sobol = new Sobol(MAXIMUM_DIMENSION, set);
            final SobolOracle oracle = new SobolOracle(MAXIMUM_DIMENSION, set);
            final int m = 9;
            final int size = 1 << m;
            final int[] blocks = {1, 2, 77777};

            for ( int j : blocks ) {
                final List<long[]> grayOrder = new ArrayList<>();
                final List<long[]> naturalOrder = new ArrayList<>();
                final int grayBlock = j ^ (j >>> 1);

                // 2. Action
                for ( int r = 0; r < size; r++ ) {
                    final double[] x = new double[MAXIMUM_DIMENSION];
                    sobol.getPoint(j * size + r - SKIP - 1, x);
                    final long[] gray = new long[MAXIMUM_DIMENSION];
                    final long[] natural = new long[MAXIMUM_DIMENSION];
                    for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                        gray[i] = toInteger(x[i]);
                        natural[i] = oracle.naturalOrderCoordinate(i, grayBlock * size + r);
                    }
                    grayOrder.add(gray);
                    naturalOrder.add(natural);
                }
                grayOrder.sort(Arrays::compare);
                naturalOrder.sort(Arrays::compare);

                // 3. Assert
                assertThat(grayOrder).as("set %s block %d", set, j).containsExactlyElementsOf(naturalOrder);
            }
        }
    }

    /**
    The first two coordinates of the Bratley-Fox set are the van der Corput
    sequence (every m_j = 1) and the one of x + 1 (the Pascal matrix mod 2),
    the 2D Faure sequence in base 2: every aligned block of 2^m points is a
    (0, m, 2)-net, t = 0 being the smallest possible
    */
    @Test
    void given_bratleyFoxSet_when_alignedBlocksOfFirstTwoCoordinates_then_zeroMNets()
    {
        // 1. Arrange
        final Sobol sobol = new Sobol(2, SobolDirectionNumbers.BRATLEY_FOX_JOE_KUO);
        final List<Integer> mOfBlock = new ArrayList<>();

        // 2. Action
        final List<List<long[]>> blocks = alignedBlocksOfFirstTwoCoordinates(sobol, mOfBlock);

        // 3. Assert
        for ( int b = 0; b < blocks.size(); b++ ) {
            assertThat(isNet(blocks.get(b), NUMBER_OF_BITS, mOfBlock.get(b), 0))
                .as("block %d m %d", b, mOfBlock.get(b)).isTrue();
        }
    }

    /**
    The first two coordinates of the RenderPark set use x + 1 and x^2 + x + 1
    with every initial m_k = 1: measured on aligned blocks of 2^m points,
    m = 1 .. 10, the smallest t for which all of them are (t, m, 2)-nets is
    t = 1 (the Sobol' bound for these degrees, (1 - 1) + (2 - 1)); some blocks
    are not (0, m, 2)-nets
    */
    @Test
    void given_renderParkSet_when_alignedBlocksOfFirstTwoCoordinates_then_oneMNetsButNotAllZeroMNets()
    {
        // 1. Arrange
        final Sobol sobol = new Sobol(2, SobolDirectionNumbers.RENDERPARK);
        final List<Integer> mOfBlock = new ArrayList<>();

        // 2. Action
        final List<List<long[]>> blocks = alignedBlocksOfFirstTwoCoordinates(sobol, mOfBlock);

        // 3. Assert
        int zeroNets = 0;
        for ( int b = 0; b < blocks.size(); b++ ) {
            assertThat(isNet(blocks.get(b), NUMBER_OF_BITS, mOfBlock.get(b), 1))
                .as("block %d m %d", b, mOfBlock.get(b)).isTrue();
            zeroNets += isNet(blocks.get(b), NUMBER_OF_BITS, mOfBlock.get(b), 0) ? 1 : 0;
        }
        assertThat(zeroNets).isLessThan(blocks.size());
    }

    // When fatal errors neither exit nor throw, an invalid dimension gives the 1D sequence
    @Test
    void given_invalidDimension_when_fatalErrorReturns_then_dimensionOne()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);
        final int[] dimensions = {-1, 0, MAXIMUM_DIMENSION + 1};

        try {
            for ( SobolDirectionNumbers set : BOTH_SETS ) {
                final SobolOracle oracle = new SobolOracle(1, set);
                for ( int dimension : dimensions ) {
                    // 2. Action
                    final Sobol sobol = new Sobol(dimension, set);
                    final double[] x = new double[1];
                    final double[] expected = new double[1];
                    sobol.getPoint(4321, x);
                    oracle.point(4321, expected);

                    // 3. Assert
                    assertThat(sobol.getDimension()).as("dimension %d", dimension).isEqualTo(1);
                    assertThat(x[0]).as("dimension %d", dimension).isEqualTo(expected[0]);
                }
            }
        }
        finally {
            Logger.setWithFatalExceptions(true);
        }
    }

    // When fatal errors neither exit nor throw, a seed outside [0, getMaximumSeed()] leaves the point unchanged
    @Test
    void given_seedOutsideRange_when_fatalErrorReturns_then_pointUnchanged()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);
        final Sobol sobol = new Sobol(2, SobolDirectionNumbers.RENDERPARK);
        final double[] x = {-1.0, -2.0};

        // 2. Action
        try {
            sobol.getPoint(-1, x);
            sobol.getPoint(sobol.getMaximumSeed() + 1, x);
        }
        finally {
            Logger.setWithFatalExceptions(true);
        }

        // 3. Assert
        assertThat(x[0]).isEqualTo(-1.0);
        assertThat(x[1]).isEqualTo(-2.0);
    }
}
