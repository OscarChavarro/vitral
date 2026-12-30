package vsdk.toolkit.mathCore.numericalAnalysis.lowDiscrepancySequences;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.numericalAnalysis.CharacterizationHash;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatExceptionOfType;

/**
Port note: indices are cpp `unsigned` values kept in an int and read as
unsigned (see Halton), so 4294967295u - 1000u is the int -1001.
*/
class HaltonTest
{
    // Documented limit: dimensions 1 to 10, one prime base each
    private static final int MAXIMUM_DIMENSION = 10;

    private static final int[] FIRST_PRIMES = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};

    /**
    Radical inverse from its definition [CORP1935a], [HALT1960]: the base-b digits
    a_0 a_1 ... a_{K-1} of n (least significant first) mirrored about the point,
    sum of a_k b^-(k + 1), as the exact fraction (sum of a_k b^(K-1-k)) / b^K
    */
    private static double radicalInverseOracle(long n, long b)
    {
        final List<Long> digits = new ArrayList<>();
        for ( ; n > 0; n /= b ) {
            digits.add(n % b);
        }
        long numerator = 0;
        long denominator = 1;
        for ( long digit : digits ) {
            numerator = numerator * b + digit;
            denominator *= b;
        }
        return (double)numerator / (double)denominator;
    }

    @Test
    void given_everyDimension_when_constructed_then_basesAreTheFirstPrimes()
    {
        for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange and 2. Action
            final Halton halton = new Halton(dimension);

            // 3. Assert
            assertThat(halton.getDimension()).isEqualTo(dimension);
            for ( int i = 0; i < dimension; i++ ) {
                assertThat(halton.getBase(i)).isEqualTo(FIRST_PRIMES[i]);
            }
        }
    }

    @Test
    void given_maximumDimension_when_coordinatesRequested_then_matchRadicalInverseDefinition()
    {
        // 1. Arrange
        final Halton halton = new Halton(MAXIMUM_DIMENSION);
        int wrong = 0;

        // 2. Action
        for ( int index = 0; index < 100000; index++ ) {
            for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                if ( halton.getCoordinate(index, i) !=
                     radicalInverseOracle(Integer.toUnsignedLong(index), FIRST_PRIMES[i]) ) {
                    wrong++;
                }
            }
        }
        for ( int index = (int)(4294967295L - 1000L); index != 0; index++ ) {
            for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                if ( halton.getCoordinate(index, i) !=
                     radicalInverseOracle(Integer.toUnsignedLong(index), FIRST_PRIMES[i]) ) {
                    wrong++;
                }
            }
        }

        // 3. Assert
        assertThat(wrong).isZero();
    }

    @Test
    void given_anyIndex_when_pointRequested_then_equalsItsCoordinates()
    {
        // 1. Arrange
        final Halton halton = new Halton(MAXIMUM_DIMENSION);
        final double[] x = new double[MAXIMUM_DIMENSION];

        for ( int index = 0; index < 5000; index += 7 ) {
            // 2. Action
            halton.getPoint(index, x);

            // 3. Assert
            for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                assertThat(x[i]).as("index %d coordinate %d", index, i).isEqualTo(halton.getCoordinate(index, i));
            }
        }
    }

    // Van der Corput property: the first b^k points are the b^k multiples of
    // b^-k in [0, 1), one each (rounded to the nearest multiple: the doubles are
    // those fractions up to rounding)
    @Test
    void given_everyBase_when_firstPowerOfBasePoints_then_oneInEachCell()
    {
        // 1. Arrange
        final Halton halton = new Halton(MAXIMUM_DIMENSION);

        for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            final int b = halton.getBase(i);
            int cells = 1;
            while ( cells * b <= 4096 ) {
                cells *= b;
            }
            final int[] hits = new int[cells];

            // 2. Action
            for ( int index = 0; index < cells; index++ ) {
                hits[(int)Math.floor(halton.getCoordinate(index, i) * cells + 0.5)]++;
            }

            // 3. Assert
            for ( int c = 0; c < cells; c++ ) {
                assertThat(hits[c]).as("base %d cell %d", b, c).isEqualTo(1);
            }
        }
    }

    /**
    Hash of the 4D points for the indices below 2^20 and the last ones below
    2^31 - 1, from the static implementation before the immutable redesign
    */
    @Test
    void given_dimension4_when_pointsHashed_then_matchPreRedesignOutput()
    {
        // 1. Arrange
        final Halton halton = new Halton(4);
        final CharacterizationHash hash = new CharacterizationHash();
        final double[] x = new double[4];

        // 2. Action
        for ( int index = 0; index < (1 << 20); index++ ) {
            halton.getPoint(index, x);
            for ( int i = 0; i < 4; i++ ) {
                hash.addDouble(x[i]);
            }
        }
        for ( int index = 2147483647 - 1000; index <= 2147483646; index++ ) {
            halton.getPoint(index, x);
            for ( int i = 0; i < 4; i++ ) {
                hash.addDouble(x[i]);
            }
        }

        // 3. Assert
        assertThat(hash.getHash()).isEqualTo(0x6a3d30959fa67f42L);
    }

    @Test
    void given_invalidDimension_when_constructed_then_fatalError()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);

        // 2. Action and 3. Assert
        assertThatExceptionOfType(VSDKFatalException.class).isThrownBy(() -> new Halton(0));
        assertThatExceptionOfType(VSDKFatalException.class).isThrownBy(() -> new Halton(MAXIMUM_DIMENSION + 1));
    }

    /**
    Edge indices, from the definition: index 0 is the origin; index b^k has the
    single digit 1 at position k, so it gives b^-(k+1); the largest index
    2^32 - 1 has 32 binary digits 1, so in base 2 it gives 1 - 2^-32, and
    every coordinate stays below 1
    */
    @Test
    void given_edgeIndices_when_coordinatesRequested_then_matchRadicalInverseDefinition()
    {
        // 1. Arrange
        final Halton halton = new Halton(MAXIMUM_DIMENSION);
        final long largest = 4294967295L;

        for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            final int b = FIRST_PRIMES[i];

            // 2. Action and 3. Assert
            assertThat(halton.getCoordinate(0, i)).as("base %d", b).isEqualTo(0.0);
            // b^(k+1) < 2^37 is an exact double, so 1 / b^(k+1) is rounded once
            for ( long power = 1; power <= largest; power *= b ) {
                assertThat(halton.getCoordinate((int)power, i)).as("base %d index %d", b, power)
                    .isEqualTo(1.0 / (double)(power * b));
            }
            assertThat(halton.getCoordinate((int)largest, i)).as("base %d", b).isLessThan(1.0);
        }
        assertThat(halton.getCoordinate((int)largest, 0)).isEqualTo(1.0 - 1.0 / 4294967296.0);
    }

    /**
    Van der Corput stratification of any aligned block: the b^k indices
    j b^k .. (j + 1) b^k - 1 share the digits from position k up, so their
    coordinates are the b^k multiples of b^-k plus one same offset below b^-k
    */
    @Test
    void given_everyBase_when_alignedBlockOfPowerOfBasePoints_then_oneInEachCell()
    {
        // 1. Arrange
        final Halton halton = new Halton(MAXIMUM_DIMENSION);

        for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            final int b = halton.getBase(i);
            int cells = 1;
            while ( cells * b <= 4096 ) {
                cells *= b;
            }
            final int first = 123457 * cells;
            final int[] hits = new int[cells];

            // 2. Action
            for ( int index = first; index < first + cells; index++ ) {
                // The coordinate is h / b^K rounded once: a cell boundary is either
                // hit exactly (up to rounding) or missed by at least b^-K cells
                hits[(int)Math.floor(halton.getCoordinate(index, i) * cells + 1.0e-9)]++;
            }

            // 3. Assert
            for ( int c = 0; c < cells; c++ ) {
                assertThat(hits[c]).as("base %d cell %d", b, c).isEqualTo(1);
            }
        }
    }

    /**
    [HALT1960]: the first 2^a 3^b points of the 2D sequence (bases 2 and 3) put
    one point in each box [p 2^-a, (p + 1) 2^-a) x [q 3^-b, (q + 1) 3^-b): the
    box of index n is given by n mod 2^a and n mod 3^b (Chinese remainder theorem)
    */
    @Test
    void given_firstTwoCoordinates_when_firstProductOfPowersPoints_then_oneInEachBox()
    {
        // 1. Arrange
        final Halton halton = new Halton(2);

        for ( int a = 0; a <= 5; a++ ) {
            for ( int b = 0; b <= 3; b++ ) {
                final int cells2 = 1 << a;
                int cells3 = 1;
                for ( int k = 0; k < b; k++ ) {
                    cells3 *= 3;
                }
                final int[] hits = new int[cells2 * cells3];

                // 2. Action
                for ( int index = 0; index < cells2 * cells3; index++ ) {
                    final double[] x = new double[2];
                    halton.getPoint(index, x);
                    final int p = (int)Math.floor(x[0] * cells2);
                    final int q = (int)Math.floor(x[1] * cells3 + 1.0e-9);
                    hits[p * cells3 + q]++;
                }

                // 3. Assert
                for ( int c = 0; c < cells2 * cells3; c++ ) {
                    assertThat(hits[c]).as("2^%d x 3^%d box %d", a, b, c).isEqualTo(1);
                }
            }
        }
    }

    @Test
    void given_dimensionBelowMaximum_when_pointRequested_then_onlyDimensionCoordinatesWritten()
    {
        for ( int dimension = 1; dimension < MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange
            final Halton halton = new Halton(dimension);
            final double[] x = new double[MAXIMUM_DIMENSION];
            for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                x[i] = -1.0;
            }

            // 2. Action
            halton.getPoint(12345, x);

            // 3. Assert
            for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                assertThat(x[i]).as("dimension %d coordinate %d", dimension, i)
                    .isEqualTo(i < dimension ? radicalInverseOracle(12345, FIRST_PRIMES[i]) : -1.0);
            }
        }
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
            for ( int dimension : dimensions ) {
                // 2. Action
                final Halton halton = new Halton(dimension);

                // 3. Assert
                assertThat(halton.getDimension()).as("dimension %d", dimension).isEqualTo(1);
            }
        }
        finally {
            Logger.setWithFatalExceptions(true);
        }
    }
}
