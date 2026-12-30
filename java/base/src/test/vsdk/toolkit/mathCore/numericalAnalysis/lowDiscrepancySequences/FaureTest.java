package vsdk.toolkit.mathCore.numericalAnalysis.lowDiscrepancySequences;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.numericalAnalysis.CharacterizationHash;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatCode;
import static org.assertj.core.api.Assertions.assertThatExceptionOfType;

class FaureTest
{
    // Documented limits of Faure: dimensions 1 to 10, indices seed + skip + 1 up to 2^31 - 1
    private static final int MAXIMUM_DIMENSION = 10;
    private static final long MAXIMUM_INDEX = 2147483647;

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
    */
    private static final class FaureOracle
    {
        private final boolean generalized;
        private final int dimension;
        private final int base;
        private final long skip;
        private final int numberOfDigits;
        private final long[][] binomial;
        private final long[][][] generator;

        FaureOracle(boolean generalized, int dimension)
        {
            this.generalized = generalized;
            this.dimension = dimension;
            base = smallestPrimeAtLeast(dimension);
            skip = integerPower(base, 4) - 1;
            numberOfDigits = digitsInBase(MAXIMUM_INDEX, base);
            binomial = new long[numberOfDigits][numberOfDigits];
            generator = new long[dimension][][];
            for ( int m = 0; m < numberOfDigits; m++ ) {
                binomial[m][0] = 1;
                for ( int q = 1; q <= m; q++ ) {
                    binomial[m][q] = (binomial[m - 1][q - 1] + binomial[m - 1][q]) % base;
                }
            }
            for ( int i = 0; i < dimension; i++ ) {
                generator[i] = new long[numberOfDigits][numberOfDigits];
                for ( int j = 0; j < numberOfDigits; j++ ) {
                    for ( int k = 0; k < numberOfDigits; k++ ) {
                        generator[i][j][k] = entry(i, j, k);
                    }
                }
            }
        }

        int getBase()
        {
            return base;
        }

        long getSkip()
        {
            return skip;
        }

        /**
        Point number `seed` of the sequence as the generator numbers it: the
        generator drops the first `skip` + 1 elements (index = seed + skip + 1).
        Indices go up to MAXIMUM_INDEX, so they have at most as many digits as it
        */
        double[] point(long seed)
        {
            final long[] digits = new long[numberOfDigits];
            long remaining = seed + skip + 1;
            for ( int k = 0; k < numberOfDigits; k++ ) {
                digits[k] = remaining % base;
                remaining /= base;
            }
            final double[] x = new double[dimension];
            for ( int i = 0; i < dimension; i++ ) {
                double horner = 0.0;
                for ( int j = numberOfDigits - 1; j >= 0; j-- ) {
                    long y = 0;
                    for ( int k = 0; k < numberOfDigits; k++ ) {
                        y = (y + generator[i][j][k] * digits[k]) % base;
                    }
                    horner = horner / base + (double)y;
                }
                x[i] = horner / base;
            }
            return x;
        }

        private long powerModBase(long b, int e)
        {
            long r = 1;
            for ( int t = 0; t < e; t++ ) {
                r = (r * b) % base;
            }
            return r;
        }

        private long entry(int i, int j, int k)
        {
            if ( !generalized ) {
                return k >= j ? (binomial[k][j] * powerModBase(i, k - j)) % base : 0;
            }
            long c = 0;
            final int last = j < k ? j : k;
            for ( int q = 0; q <= last; q++ ) {
                c = (c + binomial[j][q] * binomial[k][q] % base * powerModBase(i, j + k - 2 * q)) % base;
            }
            return c;
        }

        private static int smallestPrimeAtLeast(int n)
        {
            int p = n < 2 ? 2 : n;
            for ( ;; p++ ) {
                boolean isPrime = true;
                for ( int d = 2; d * d <= p; d++ ) {
                    if ( p % d == 0 ) {
                        isPrime = false;
                    }
                }
                if ( isPrime ) {
                    return p;
                }
            }
        }

        private static long integerPower(long b, int e)
        {
            long r = 1;
            for ( int t = 0; t < e; t++ ) {
                r *= b;
            }
            return r;
        }

        private static int digitsInBase(long n, long b)
        {
            int count = 0;
            while ( n > 0 ) {
                count++;
                n /= b;
            }
            return count;
        }
    }

    private static FaureVariant variantOf(int generalized)
    {
        return generalized != 0 ? FaureVariant.GENERALIZED : FaureVariant.ORIGINAL;
    }

    /**
    Returns the number of seeds in [first, first + count) whose point differs
    from the oracle, and the first one of them in firstWrong[0] (-1 when none)
    */
    private static int countWrongPoints(Faure faure, long first, long count, long[] firstWrong)
    {
        final int dimension = faure.getDimension();
        final FaureOracle oracle = new FaureOracle(faure.getVariant() == FaureVariant.GENERALIZED, dimension);
        int wrong = 0;
        firstWrong[0] = -1;
        for ( long seed = first; seed < first + count; seed++ ) {
            final double[] x = new double[MAXIMUM_DIMENSION];
            faure.getPoint((int)seed, x);
            final double[] expected = oracle.point(seed);
            boolean same = true;
            for ( int i = 0; i < dimension; i++ ) {
                if ( x[i] != expected[i] ) {
                    same = false;
                }
            }
            if ( !same ) {
                if ( firstWrong[0] < 0 ) {
                    firstWrong[0] = seed;
                }
                wrong++;
            }
        }
        return wrong;
    }

    @Test
    void given_originalFaure_when_firstPointsGenerated_then_matchModularReference()
    {
        // 1. Arrange
        final long[] firstWrong = new long[1];
        final Faure faure = new Faure(4, FaureVariant.ORIGINAL);

        // 2. Action
        final int wrong = countWrongPoints(faure, 0, 20000, firstWrong);

        // 3. Assert
        assertThat(wrong).as("first wrong seed %d", firstWrong[0]).isZero();
    }

    @Test
    void given_generalizedFaure_when_firstPointsGenerated_then_matchModularReference()
    {
        // 1. Arrange
        final long[] firstWrong = new long[1];
        final Faure faure = new Faure(4, FaureVariant.GENERALIZED);

        // 2. Action
        final int wrong = countWrongPoints(faure, 0, 20000, firstWrong);

        // 3. Assert
        assertThat(wrong).as("first wrong seed %d", firstWrong[0]).isZero();
    }

    // Fixed bug: i^(m + n - 2q) through a double power cast to int overflows
    // (3^26 for dimension 4), which corrupted every point from seed ~3.9e5 on
    @Test
    void given_generalizedFaure_when_seedAbove392098_then_matchModularReference()
    {
        // 1. Arrange
        final long[] firstWrong = new long[1];
        final Faure faure = new Faure(4, FaureVariant.GENERALIZED);

        // 2. Action
        final int wrong = countWrongPoints(faure, 390000, 5000, firstWrong);

        // 3. Assert
        assertThat(wrong).as("first wrong seed %d", firstWrong[0]).isZero();
    }

    // Fixed bug: the generator entry was multiplied by the whole remaining index
    // instead of its digit, which overflows int for indices above 2^31 / p
    @Test
    void given_anyVariant_when_seedNear2pow31_then_matchModularReference()
    {
        for ( int generalized = 0; generalized <= 1; generalized++ ) {
            // 1. Arrange
            final long[] firstWrong = new long[1];
            final Faure faure = new Faure(4, variantOf(generalized));
            final long last = faure.getMaximumSeed();

            // 2. Action
            final int wrong = countWrongPoints(faure, last - 2000, 2001, firstWrong);

            // 3. Assert
            assertThat(wrong).as("%s, first wrong seed %d", generalized != 0 ? "generalized" : "original",
                firstWrong[0]).isZero();
        }
    }

    // Fixed bug (shared static matrices: a generalized initialization left stale
    // entries in a later original one) cannot happen with instances; this checks
    // that two instances of different variants alive together stay independent
    @Test
    void given_generalizedAndOriginalInstances_when_interleaved_then_eachMatchesItsReference()
    {
        // 1. Arrange
        final long[] firstWrong = new long[1];
        final Faure generalized = new Faure(4, FaureVariant.GENERALIZED);
        final Faure original = new Faure(4, FaureVariant.ORIGINAL);

        // 2. Action
        int wrong = 0;
        for ( long seed = 0; seed < 1000; seed += 100 ) {
            wrong += countWrongPoints(original, seed, 50, firstWrong);
            wrong += countWrongPoints(generalized, seed + 50, 50, firstWrong);
        }

        // 3. Assert
        assertThat(wrong).as("first wrong seed %d", firstWrong[0]).isZero();
    }

    @Test
    void given_everyDimension_when_pointsGenerated_then_matchModularReference()
    {
        for ( int generalized = 0; generalized <= 1; generalized++ ) {
            for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
                // 1. Arrange
                final long[] firstWrong = new long[1];
                final Faure faure = new Faure(dimension, variantOf(generalized));

                // 2. Action
                int wrong = countWrongPoints(faure, 0, 500, firstWrong);
                wrong += countWrongPoints(faure, 100000000, 100, firstWrong);

                // 3. Assert
                assertThat(wrong).as("%s dimension %d, first wrong seed %d",
                    generalized != 0 ? "generalized" : "original", dimension, firstWrong[0]).isZero();
            }
        }
    }

    // [FOX1986]: the base is the smallest prime >= dimension (2 for dimension 1),
    // and the first p^4 - 1 points are skipped
    @Test
    void given_everyDimension_when_constructed_then_gettersDescribeTheSequence()
    {
        final int[] expectedBase = {0, 2, 2, 3, 5, 5, 7, 7, 11, 11, 11};
        for ( int generalized = 0; generalized <= 1; generalized++ ) {
            for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
                // 1. Arrange and 2. Action
                final Faure faure = new Faure(dimension, variantOf(generalized));
                final int p = expectedBase[dimension];

                // 3. Assert
                assertThat(faure.getDimension()).isEqualTo(dimension);
                assertThat(faure.getVariant()).isEqualTo(variantOf(generalized));
                assertThat(faure.getBase()).isEqualTo(p);
                assertThat(faure.getSkip()).isEqualTo(p * p * p * p - 1);
                assertThat((long)faure.getMaximumSeed()).isEqualTo(MAXIMUM_INDEX - faure.getSkip() - 1);
            }
        }
    }

    @Test
    void given_anyVariant_when_samePointRequestedTwice_then_identical()
    {
        for ( int generalized = 0; generalized <= 1; generalized++ ) {
            // 1. Arrange
            final Faure faure = new Faure(4, variantOf(generalized));
            final double[] first = new double[4];
            final double[] other = new double[4];
            final double[] again = new double[4];
            faure.getPoint(123456, first);

            // 2. Action
            faure.getPoint(7, other);
            faure.getPoint(123456, again);

            // 3. Assert
            for ( int i = 0; i < 4; i++ ) {
                assertThat(again[i]).isEqualTo(first[i]);
            }
        }
    }

    @Test
    void given_dimension4_when_pointsGenerated_then_allInUnitInterval()
    {
        for ( int generalized = 0; generalized <= 1; generalized++ ) {
            // 1. Arrange
            final Faure faure = new Faure(4, variantOf(generalized));

            for ( int seed = 0; seed < 20000; seed++ ) {
                // 2. Action
                final double[] x = new double[4];
                faure.getPoint(seed, x);

                // 3. Assert
                for ( int i = 0; i < 4; i++ ) {
                    assertThat(x[i]).isGreaterThanOrEqualTo(0.0);
                    assertThat(x[i]).isLessThan(1.0);
                }
            }
        }
    }

    /**
    Faure sequences are (0, s)-sequences in base p [FAUR1982], [NIED1992 §4.1]:
    every block of p^m consecutive points starting at a multiple of p^m is a
    (0, m, s)-net, so for every pair of coordinates and every split m = d1 + d2,
    each elementary interval of size p^-d1 x p^-d2 holds exactly one point
    */
    @Test
    void given_everyDimension_when_alignedBlockOfPoints_then_eachElementaryIntervalHitOnce()
    {
        for ( int generalized = 0; generalized <= 1; generalized++ ) {
            for ( int dimension = 2; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
                // 1. Arrange
                final Faure faure = new Faure(dimension, variantOf(generalized));
                final int p = faure.getBase();
                // Largest block of at most 2048 points
                int m = 0;
                int n = 1;
                while ( n * p <= 2048 ) {
                    n *= p;
                    m++;
                }
                // Index = seed + skip + 1: first seed whose index is a multiple of n
                final long firstIndex = ((faure.getSkip() + 1L + n - 1) / n) * n;
                final int firstSeed = (int)(firstIndex - faure.getSkip() - 1);
                final List<double[]> points = new ArrayList<>();
                for ( int seed = firstSeed; seed < firstSeed + n; seed++ ) {
                    final double[] x = new double[MAXIMUM_DIMENSION];
                    faure.getPoint(seed, x);
                    final double[] point = new double[dimension];
                    System.arraycopy(x, 0, point, 0, dimension);
                    points.add(point);
                }

                // 2. Action and 3. Assert
                for ( int a = 0; a < dimension; a++ ) {
                    for ( int b = a + 1; b < dimension; b++ ) {
                        for ( int d1 = 0; d1 <= m; d1++ ) {
                            int cellsA = 1;
                            for ( int t = 0; t < d1; t++ ) {
                                cellsA *= p;
                            }
                            final int cellsB = n / cellsA;
                            final int[] hits = new int[n];
                            for ( int k = 0; k < n; k++ ) {
                                final int ca = (int)(points.get(k)[a] * cellsA);
                                final int cb = (int)(points.get(k)[b] * cellsB);
                                hits[ca * cellsB + cb]++;
                            }
                            for ( int c = 0; c < n; c++ ) {
                                assertThat(hits[c]).as("%s dimension %d base %d coordinates %d,%d split %d+%d cell %d",
                                    generalized != 0 ? "generalized" : "original", dimension, p, a, b, d1, m - d1, c)
                                    .isEqualTo(1);
                            }
                        }
                    }
                }
            }
        }
    }

    /**
    Hashes of the first 20000 points of every dimension, taken from the static
    implementation after the fixes of its two overflow bugs, before the immutable redesign (RenderPark, 2026)
    */
    @Test
    void given_everyDimension_when_first20000PointsHashed_then_matchPreRedesignOutput()
    {
        final long[][] expected = {
            {0x66ddaddcf36ec70aL, 0x9c58c4b40ba837b3L, 0x0ab24157b8073c29L, 0xf757734e9ce16032L, 0x212cdab26aafdde4L,
             0x9c201a35d25877bbL, 0x1e406ba19c0d3e36L, 0x5652af61d2a0a8f5L, 0x9e3d6263d7aa9958L, 0x2e93ee35938f995fL},
            {0x66ddaddcf36ec70aL, 0x3e546d67ae3d5776L, 0x426748ea3acc8159L, 0x98a2d83c9be8231bL, 0x0eb821dca866d20bL,
             0x6f0bab9383ffc41eL, 0x65f59c4b8d7094eeL, 0x041c58a2874bd8e3L, 0xfa9fe8d7f5f46ccfL, 0xd67b513bd6af6fb0L}
        };
        for ( int generalized = 0; generalized <= 1; generalized++ ) {
            for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
                // 1. Arrange
                final Faure faure = new Faure(dimension, variantOf(generalized));
                final CharacterizationHash hash = new CharacterizationHash();

                // 2. Action
                for ( int seed = 0; seed < 20000; seed++ ) {
                    final double[] x = new double[MAXIMUM_DIMENSION];
                    faure.getPoint(seed, x);
                    for ( int i = 0; i < dimension; i++ ) {
                        hash.addDouble(x[i]);
                    }
                }

                // 3. Assert
                assertThat(hash.getHash()).as("%s dimension %d", generalized != 0 ? "generalized" : "original",
                    dimension).isEqualTo(expected[generalized][dimension - 1]);
            }
        }
    }

    @Test
    void given_invalidDimension_when_constructed_then_fatalError()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);

        // 2. Action and 3. Assert
        assertThatExceptionOfType(VSDKFatalException.class).isThrownBy(() -> new Faure(0, FaureVariant.ORIGINAL));
        assertThatExceptionOfType(VSDKFatalException.class).isThrownBy(() -> new Faure(0, FaureVariant.GENERALIZED));
        assertThatExceptionOfType(VSDKFatalException.class)
            .isThrownBy(() -> new Faure(MAXIMUM_DIMENSION + 1, FaureVariant.ORIGINAL));
        assertThatExceptionOfType(VSDKFatalException.class)
            .isThrownBy(() -> new Faure(MAXIMUM_DIMENSION + 1, FaureVariant.GENERALIZED));
    }

    @Test
    void given_seedOutsideRange_when_pointRequested_then_fatalError()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);
        final Faure faure = new Faure(4, FaureVariant.ORIGINAL);
        final int last = faure.getMaximumSeed();
        final double[] x = new double[4];

        // 2. Action and 3. Assert
        assertThatExceptionOfType(VSDKFatalException.class).isThrownBy(() -> faure.getPoint(-1, x));
        assertThatCode(() -> faure.getPoint(last, x)).doesNotThrowAnyException();
        assertThatExceptionOfType(VSDKFatalException.class).isThrownBy(() -> faure.getPoint(last + 1, x));
    }

    // When fatal errors neither exit nor throw, an invalid dimension gives the 1D sequence in base 2
    @Test
    void given_invalidDimension_when_fatalErrorReturns_then_dimensionOneInBaseTwo()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);
        final int[] dimensions = {-1, 0, MAXIMUM_DIMENSION + 1};

        try {
            for ( int generalized = 0; generalized <= 1; generalized++ ) {
                final FaureOracle oracle = new FaureOracle(generalized != 0, 1);
                for ( int dimension : dimensions ) {
                    // 2. Action
                    final Faure faure = new Faure(dimension, variantOf(generalized));
                    final double[] x = new double[1];
                    faure.getPoint(999, x);

                    // 3. Assert
                    assertThat(faure.getDimension()).as("dimension %d", dimension).isEqualTo(1);
                    assertThat(faure.getBase()).as("dimension %d", dimension).isEqualTo(2);
                    assertThat(faure.getSkip()).as("dimension %d", dimension).isEqualTo(15);
                    assertThat(x[0]).as("dimension %d", dimension).isEqualTo(oracle.point(999)[0]);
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
        final Faure faure = new Faure(2, FaureVariant.GENERALIZED);
        final double[] x = {-1.0, -2.0};

        // 2. Action
        try {
            faure.getPoint(-1, x);
            faure.getPoint(faure.getMaximumSeed() + 1, x);
        }
        finally {
            Logger.setWithFatalExceptions(true);
        }

        // 3. Assert
        assertThat(x[0]).isEqualTo(-1.0);
        assertThat(x[1]).isEqualTo(-2.0);
    }
}
