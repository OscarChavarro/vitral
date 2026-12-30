package vsdk.toolkit.mathCore.numericalAnalysis.pseudoRandomNumberGeneration;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
The expected values were computed with the 64-bit reference code of the
SplitMix64 output function [STEE2014] (Stafford's Mix13 [STAF2011]): value k
of sequence s is mix(s * 2^32 + k) >> 11, given here as its 21 high and 32
low bits, divided by 2^53.

Port note: the cpp unsigned constants are longs, and the sequence 0xDEADBEEF
is the int with the same 32 bits.
*/
class SplitMix64SequenceTest
{
    private static double unitValue(long high21, long low32)
    {
        return ((double)high21 * 4294967296.0 + (double)low32) / 9007199254740992.0;
    }

    @Test
    void given_sequences_when_firstValues_then_matchReferenceMixer()
    {
        // 1. Arrange
        final int[] sequences = {0x00000000, 0x00000001, 0xDEADBEEF};
        final long[][][] expected = {
            {{0x000000L, 0x00000000L}, {0x0AD242L, 0xC3A20160L}, {0x1B7A47L, 0x12E74562L}},
            {{0x1B0416L, 0xFD22161FL}, {0x020DC2L, 0x364447EDL}, {0x1E58D2L, 0x49CFBFDAL}},
            {{0x1B6DBFL, 0x72FCDBDDL}, {0x0BB19FL, 0x429498FDL}, {0x139F23L, 0x333038B4L}}
        };

        for ( int s = 0; s < 3; s++ ) {
            final SplitMix64Sequence sequence = new SplitMix64Sequence();
            sequence.startSequence(sequences[s]);
            for ( int k = 0; k < 3; k++ ) {
                // 2. Action
                final double value = sequence.nextUnitInterval();

                // 3. Assert
                assertThat(value).isEqualTo(unitValue(expected[s][k][0], expected[s][k][1]));
            }
        }
    }

    @Test
    void given_newSequence_when_firstValue_then_sequenceZero()
    {
        // 1. Arrange
        final SplitMix64Sequence fresh = new SplitMix64Sequence();
        final SplitMix64Sequence started = new SplitMix64Sequence();
        started.startSequence(0);

        for ( int k = 0; k < 10; k++ ) {
            // 2. Action and 3. Assert
            assertThat(fresh.nextUnitInterval()).isEqualTo(started.nextUnitInterval());
        }
    }

    @Test
    void given_sequence_when_100000Values_then_lastMatchesReferenceMixer()
    {
        // 1. Arrange
        final SplitMix64Sequence sequence = new SplitMix64Sequence();
        double value = -1.0;
        double minimum = 1.0;
        double maximum = 0.0;
        sequence.startSequence(12345);

        // 2. Action
        for ( int k = 0; k < 100000; k++ ) {
            value = sequence.nextUnitInterval();
            if ( value < minimum ) {
                minimum = value;
            }
            if ( value > maximum ) {
                maximum = value;
            }
        }

        // 3. Assert
        assertThat(value).isEqualTo(unitValue(0x0A8048L, 0x3EF1E24CL));
        assertThat(minimum).isGreaterThanOrEqualTo(0.0);
        assertThat(maximum).isLessThan(1.0);
    }

    @Test
    void given_restartedSequence_when_values_then_repeated()
    {
        // 1. Arrange
        final SplitMix64Sequence sequence = new SplitMix64Sequence();
        final double[] first = new double[5];
        sequence.startSequence(77);
        for ( int k = 0; k < 5; k++ ) {
            first[k] = sequence.nextUnitInterval();
        }

        // 2. Action
        sequence.startSequence(77);

        // 3. Assert
        for ( int k = 0; k < 5; k++ ) {
            assertThat(sequence.nextUnitInterval()).isEqualTo(first[k]);
        }
    }
}
