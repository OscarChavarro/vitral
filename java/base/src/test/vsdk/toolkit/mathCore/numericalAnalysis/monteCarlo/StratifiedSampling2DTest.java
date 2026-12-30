package vsdk.toolkit.mathCore.numericalAnalysis.monteCarlo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.numericalAnalysis.pseudoRandomNumberGeneration.Rand48;
import vsdk.toolkit.mathCore.numericalAnalysis.pseudoRandomNumberGeneration.SplitMix64Sequence;

import static org.assertj.core.api.Assertions.assertThat;

/**
The samples are checked against a replay of the uniform numbers they draw: a
second sequence started like the one given, or erand48 on a copy of the shared
Rand48 state.
*/
class StratifiedSampling2DTest
{
    /**
    Draws numberOfSamples samples of a grid of columns x rows from sequence s,
    and checks each against the cell it must fall in and the replay of its two
    uniform numbers
    */
    private static void checkGrid(int numberOfSamples, int columns, int rows, int s)
    {
        final StratifiedSampling2D sampler = new StratifiedSampling2D(numberOfSamples);
        final SplitMix64Sequence sequence = new SplitMix64Sequence();
        final SplitMix64Sequence replay = new SplitMix64Sequence();
        sequence.startSequence(s);
        replay.startSequence(s);

        for ( int k = 0; k < numberOfSamples; k++ ) {
            final double[] x1 = {-1.0};
            final double[] x2 = {-1.0};
            final int column = k % columns;
            final int row = k / columns;

            sampler.sample(x1, x2, sequence);

            final double u1 = replay.nextUnitInterval();
            final double u2 = replay.nextUnitInterval();
            assertThat(x1[0]).isEqualTo((column + u1) / (double)columns);
            assertThat(x2[0]).isEqualTo((row + u2) / (double)rows);
            assertThat((int)Math.floor(x1[0] * columns)).isEqualTo(column);
            assertThat((int)Math.floor(x2[0] * rows)).isEqualTo(row);
        }
    }

    @Test
    void given_squareCount_when_sampled_then_oneSamplePerCellRowByRow()
    {
        // 1. Arrange, 2. Action and 3. Assert
        checkGrid(16, 4, 4, 3);
        checkGrid(1, 1, 1, 4);
    }

    @Test
    void given_compositeCount_when_sampled_then_largestDivisorUpToRootColumns()
    {
        // 1. Arrange, 2. Action and 3. Assert: 12 = 4 x 3, 8 = 2 x 4, 6 = 3 x 2
        checkGrid(12, 4, 3, 5);
        checkGrid(8, 2, 4, 6);
        checkGrid(6, 3, 2, 7);
    }

    @Test
    void given_primeCount_when_sampled_then_oneColumnOfRows()
    {
        // 1. Arrange, 2. Action and 3. Assert
        checkGrid(7, 1, 7, 8);
        checkGrid(13, 1, 13, 9);
    }

    @Test
    void given_cellsUsed_when_sampledAgain_then_uniformOverSquare()
    {
        // 1. Arrange
        final StratifiedSampling2D sampler = new StratifiedSampling2D(4);
        final SplitMix64Sequence sequence = new SplitMix64Sequence();
        final SplitMix64Sequence replay = new SplitMix64Sequence();
        final double[] x1 = new double[1];
        final double[] x2 = new double[1];
        sequence.startSequence(10);
        replay.startSequence(10);
        for ( int k = 0; k < 4; k++ ) {
            sampler.sample(x1, x2, sequence);
            replay.nextUnitInterval();
            replay.nextUnitInterval();
        }

        for ( int k = 0; k < 5; k++ ) {
            // 2. Action
            sampler.sample(x1, x2, sequence);

            // 3. Assert
            assertThat(x1[0]).isEqualTo(replay.nextUnitInterval());
            assertThat(x2[0]).isEqualTo(replay.nextUnitInterval());
        }
    }

    @Test
    void given_nonPositiveCount_when_sampled_then_uniformOverSquare()
    {
        final int[] counts = {0, -3};
        for ( int c = 0; c < 2; c++ ) {
            // 1. Arrange
            final StratifiedSampling2D sampler = new StratifiedSampling2D(counts[c]);
            final SplitMix64Sequence sequence = new SplitMix64Sequence();
            final SplitMix64Sequence replay = new SplitMix64Sequence();
            final double[] x1 = new double[1];
            final double[] x2 = new double[1];
            sequence.startSequence(11);
            replay.startSequence(11);

            for ( int k = 0; k < 3; k++ ) {
                // 2. Action
                sampler.sample(x1, x2, sequence);

                // 3. Assert
                assertThat(x1[0]).isEqualTo(replay.nextUnitInterval());
                assertThat(x2[0]).isEqualTo(replay.nextUnitInterval());
            }
        }
    }

    @Test
    void given_noSequence_when_sampled_then_drawsFromSharedRand48State()
    {
        // 1. Arrange
        final short[] replay = {(short)0x1111, (short)0x2222, (short)0x3333};
        final StratifiedSampling2D sampler = new StratifiedSampling2D(9);
        final double[] x1 = new double[1];
        final double[] x2 = new double[1];
        Rand48.seed48(new short[] {(short)0x1111, (short)0x2222, (short)0x3333});

        for ( int k = 0; k < 12; k++ ) {
            // 2. Action
            sampler.sample(x1, x2);

            // 3. Assert: 3 x 3 cells, then uniform
            final double u1 = Rand48.erand48(replay);
            final double u2 = Rand48.erand48(replay);
            if ( k < 9 ) {
                assertThat(x1[0]).isEqualTo((k % 3 + u1) / 3.0);
                assertThat(x2[0]).isEqualTo((k / 3 + u2) / 3.0);
            }
            else {
                assertThat(x1[0]).isEqualTo(u1);
                assertThat(x2[0]).isEqualTo(u2);
            }
        }
        assertThat(Rand48.drand48()).isEqualTo(Rand48.erand48(replay));
    }
}
