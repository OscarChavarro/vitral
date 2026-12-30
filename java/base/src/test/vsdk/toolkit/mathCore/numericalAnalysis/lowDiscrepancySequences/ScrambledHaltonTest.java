package vsdk.toolkit.mathCore.numericalAnalysis.lowDiscrepancySequences;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.logging.Logger;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatExceptionOfType;

/**
Port note: indices are cpp `unsigned` values kept in an int and read as
unsigned (see ScrambledHalton), so 4294967295u - 1000u is the int -1001.
*/
class ScrambledHaltonTest
{
    // Documented limit: dimensions 1 to 10, one prime base each
    private static final int MAXIMUM_DIMENSION = 10;

    private static final int[] FIRST_PRIMES = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};

    /**
    Folded radical inverse: digit a_m of the index in base b becomes
    (a_m + m) mod b before mirroring, for the K digits m = 0 .. K - 1 that the
    largest index 2^32 - 1 has in base b (zeros past the most significant digit
    of the index included). The point is the exact fraction
    (sum of folded a_m b^(K-1-m)) / b^K, rounded once
    */
    private static double foldedRadicalInverseOracle(long n, long b)
    {
        // K: smallest power of b above 2^32 - 1
        int digits = 0;
        long power = 1;
        while ( power <= 4294967295L ) {
            power *= b;
            digits++;
        }
        final long[] digitsOfIndex = new long[digits];
        for ( int m = 0; m < digits; m++, n /= b ) {
            digitsOfIndex[m] = n % b;
        }
        long numerator = 0;
        for ( int m = 0; m < digits; m++ ) {
            numerator = numerator * b + (digitsOfIndex[m] + (long)m) % b;
        }
        return (double)numerator / (double)power;
    }

    @Test
    void given_everyDimension_when_constructed_then_dimensionKept()
    {
        for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange and 2. Action
            final ScrambledHalton scrambledHalton = new ScrambledHalton(dimension);

            // 3. Assert
            assertThat(scrambledHalton.getDimension()).isEqualTo(dimension);
        }
    }

    @Test
    void given_maximumDimension_when_pointsGenerated_then_matchFoldedRadicalInverse()
    {
        // 1. Arrange
        final ScrambledHalton scrambledHalton = new ScrambledHalton(MAXIMUM_DIMENSION);
        final double[] x = new double[MAXIMUM_DIMENSION];

        final List<Integer> indices = new ArrayList<>();
        for ( int index = 0; index < 100000; index++ ) {
            indices.add(index);
        }
        for ( int index = (int)(4294967295L - 1000L); index != 0; index++ ) {
            indices.add(index);
        }

        for ( int index : indices ) {
            // 2. Action
            scrambledHalton.getPoint(index, x);

            // 3. Assert
            for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                assertThat(x[i]).as("index %s coordinate %d", Integer.toUnsignedString(index), i)
                    .isEqualTo(foldedRadicalInverseOracle(Integer.toUnsignedLong(index), FIRST_PRIMES[i]));
                assertThat(x[i]).isGreaterThanOrEqualTo(0.0);
                assertThat(x[i]).isLessThan(1.0);
            }
        }
    }

    /**
    A digit permutation per position, applied to a fixed number of digits, keeps
    the first b^k points one in each interval [c b^-k, (c + 1) b^-k): each is a
    distinct multiple of b^-k plus the same shift, below b^-k, from the folded
    zeros of the positions k and above
    */
    @Test
    void given_everyCoordinate_when_firstPowerOfBasePoints_then_oneInEachCell()
    {
        // 1. Arrange
        final ScrambledHalton scrambledHalton = new ScrambledHalton(MAXIMUM_DIMENSION);

        for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            final int b = FIRST_PRIMES[i];
            int cells = 1;
            while ( cells * b <= 4096 ) {
                cells *= b;
            }
            final int[] hits = new int[cells];

            // 2. Action
            for ( int index = 0; index < cells; index++ ) {
                final double[] x = new double[MAXIMUM_DIMENSION];
                scrambledHalton.getPoint(index, x);
                hits[(int)(x[i] * cells)]++;
            }

            // 3. Assert
            for ( int c = 0; c < cells; c++ ) {
                assertThat(hits[c]).as("base %d cell %d", b, c).isEqualTo(1);
            }
        }
    }

    // The folding must not stop at the most significant nonzero digit: in base
    // 2 the indices 0 and 2 (digits 0 and 01, folded 0 and 00) would both give
    // 0
    @Test
    void given_base2_when_indices0And2_then_differentPoints()
    {
        // 1. Arrange
        final ScrambledHalton scrambledHalton = new ScrambledHalton(1);
        final double[] x0 = new double[1];
        final double[] x2 = new double[1];

        // 2. Action
        scrambledHalton.getPoint(0, x0);
        scrambledHalton.getPoint(2, x2);

        // 3. Assert
        assertThat(x0[0]).isNotEqualTo(x2[0]);
        assertThat(x0[0]).isGreaterThan(0.0);
    }

    @Test
    void given_invalidDimension_when_constructed_then_fatalError()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);

        // 2. Action and 3. Assert
        assertThatExceptionOfType(VSDKFatalException.class).isThrownBy(() -> new ScrambledHalton(0));
        assertThatExceptionOfType(VSDKFatalException.class)
            .isThrownBy(() -> new ScrambledHalton(MAXIMUM_DIMENSION + 1));
    }

    @Test
    void given_dimensionBelowMaximum_when_pointRequested_then_onlyDimensionCoordinatesWritten()
    {
        for ( int dimension = 1; dimension < MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange
            final ScrambledHalton scrambledHalton = new ScrambledHalton(dimension);
            final double[] x = new double[MAXIMUM_DIMENSION];
            for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                x[i] = -1.0;
            }

            // 2. Action
            scrambledHalton.getPoint(12345, x);

            // 3. Assert
            for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                assertThat(x[i]).as("dimension %d coordinate %d", dimension, i)
                    .isEqualTo(i < dimension ? foldedRadicalInverseOracle(12345, FIRST_PRIMES[i]) : -1.0);
            }
        }
    }

    // When fatal errors neither exit nor throw, an invalid dimension gives the 1D sequence in base 2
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
                final ScrambledHalton scrambledHalton = new ScrambledHalton(dimension);
                final double[] x = new double[1];
                scrambledHalton.getPoint(777, x);

                // 3. Assert
                assertThat(scrambledHalton.getDimension()).as("dimension %d", dimension).isEqualTo(1);
                assertThat(x[0]).as("dimension %d", dimension).isEqualTo(foldedRadicalInverseOracle(777, 2));
            }
        }
        finally {
            Logger.setWithFatalExceptions(true);
        }
    }
}
