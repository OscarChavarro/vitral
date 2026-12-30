package vsdk.toolkit.mathCore.numericalAnalysis.pseudoRandomNumberGeneration;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
The expected values were taken from the GNU C library (drand48, erand48,
lrand48, srand48 and seed48 of glibc 2.39 on x86_64). A 48-bit state
{w0, w1, w2} is the integer w0 + w1 2^16 + w2 2^32, and drand48 gives it
divided by 2^48. Every test sets the shared state first, since the tests
share it.

Port note: the cpp unsigned short words are ints here, given to Rand48 as
shorts (words).
*/
class Rand48Test
{
    private static final double TWO_TO_16 = 65536.0;
    private static final double TWO_TO_48 = 281474976710656.0;

    private static short[] words(int w0, int w1, int w2)
    {
        return new short[] {(short)w0, (short)w1, (short)w2};
    }

    private static double stateValue(short[] words)
    {
        return (((words[2] & 0xFFFF) * TWO_TO_16 + (words[1] & 0xFFFF)) * TWO_TO_16 + (words[0] & 0xFFFF)) / TWO_TO_48;
    }

    /** The shared state, read through seed48 and set back */
    private static short[] readSharedState()
    {
        final short[] words = Rand48.seed48(words(0, 0, 0));
        Rand48.seed48(words);
        return words;
    }

    @Test
    void given_seed_when_drand48_then_matchesTheCLibrary()
    {
        // 1. Arrange
        final short[][] expected = {
            words(0x5101, 0x0D54, 0xDFA3),
            words(0x6378, 0xF899, 0xB364),
            words(0x2A23, 0x6B4D, 0x3C59),
            words(0x62F2, 0x35FA, 0xB0D6),
            words(0x8D15, 0x0399, 0x930F),
            words(0xEFFC, 0xC27D, 0x55EF)
        };
        Rand48.srand48(20261208L);

        for ( int i = 0; i < 6; i++ ) {
            // 2. Action
            final double value = Rand48.drand48();

            // 3. Assert
            assertThat(value).isEqualTo(stateValue(expected[i]));
            assertThat(value).isGreaterThanOrEqualTo(0.0);
            assertThat(value).isLessThan(1.0);
        }
    }

    @Test
    void given_zeroState_when_drand48_then_addendOverTwoTo48()
    {
        // 1. Arrange: the state of glibc before any seeding
        Rand48.seed48(words(0, 0, 0));

        // 2. Action
        final double value = Rand48.drand48();

        // 3. Assert
        assertThat(value).isEqualTo(11.0 / TWO_TO_48);
    }

    @Test
    void given_negativeSeed_when_srand48_then_low32BitsThen330E()
    {
        // 1. Arrange and 2. Action
        Rand48.srand48(-1L);
        final short[] words = readSharedState();

        // 3. Assert
        assertThat(words[0] & 0xFFFF).isEqualTo(0x330E);
        assertThat(words[1] & 0xFFFF).isEqualTo(0xFFFF);
        assertThat(words[2] & 0xFFFF).isEqualTo(0xFFFF);
    }

    @Test
    void given_seed_when_lrand48_then_matchesTheCLibrary()
    {
        // 1. Arrange
        final long[] expected = {89400484L, 976015093L, 1792756325L, 721524505L};
        Rand48.srand48(1L);

        for ( int i = 0; i < 4; i++ ) {
            // 2. Action and 3. Assert
            assertThat(Rand48.lrand48()).isEqualTo(expected[i]);
        }
    }

    @Test
    void given_callerState_when_erand48_then_matchesTheCLibraryAndLeavesSharedState()
    {
        // 1. Arrange
        final short[][] expected = {
            words(0x782F, 0x916A, 0x495E),
            words(0x660E, 0x1FA3, 0xEF34),
            words(0x0801, 0x7F2B, 0x8906),
            words(0x4E78, 0x0D6F, 0xE2A6)
        };
        final short[] xsubi = words(0x1234, 0x5678, 0x9ABC);
        final short[] shared = words(0x0001, 0x0002, 0x0003);
        Rand48.seed48(shared);

        for ( int i = 0; i < 4; i++ ) {
            // 2. Action
            final double value = Rand48.erand48(xsubi);

            // 3. Assert
            assertThat(xsubi).containsExactly(expected[i]);
            assertThat(value).isEqualTo(stateValue(expected[i]));
        }
        assertThat(readSharedState()).containsExactly(shared);
    }

    @Test
    void given_state_when_seed48_then_givesBackThePreviousState()
    {
        // 1. Arrange
        Rand48.seed48(words(0x0001, 0x0002, 0x0003));

        // 2. Action
        final short[] previous = Rand48.seed48(words(0xAAAA, 0xBBBB, 0xCCCC));

        // 3. Assert
        assertThat(previous).containsExactly(words(0x0001, 0x0002, 0x0003));
    }

    @Test
    void given_sameState_when_drand48AndErand48_then_sameSequence()
    {
        // 1. Arrange
        final short[] own = words(0xAAAA, 0xBBBB, 0xCCCC);
        Rand48.seed48(words(0xAAAA, 0xBBBB, 0xCCCC));

        for ( int i = 0; i < 100; i++ ) {
            // 2. Action and 3. Assert
            assertThat(Rand48.drand48()).isEqualTo(Rand48.erand48(own));
        }
    }

    @Test
    void given_sameState_when_lrand48_then_31HighBitsOfDrand48State()
    {
        // 1. Arrange
        final short[] own = words(0x1357, 0x2468, 0x9BDF);
        Rand48.seed48(words(0x1357, 0x2468, 0x9BDF));

        for ( int i = 0; i < 100; i++ ) {
            // 2. Action
            final long value = Rand48.lrand48();
            Rand48.erand48(own);

            // 3. Assert
            assertThat(value).isEqualTo((long)(own[2] & 0xFFFF) * 32768L + (long)((own[1] & 0xFFFF) >> 1));
        }
    }

    @Test
    void given_seed_when_100000Drand48_then_stateMatchesTheCLibrary()
    {
        // 1. Arrange
        Rand48.srand48(7L);

        // 2. Action
        for ( int i = 0; i < 100000; i++ ) {
            Rand48.drand48();
        }
        final short[] words = readSharedState();

        // 3. Assert
        assertThat(words).containsExactly(words(0x2FAE, 0x23C2, 0x1C91));
    }
}
