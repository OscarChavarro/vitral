#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/SplitMix64Sequence.h"

/**
The expected values were computed with the 64-bit reference code of the
SplitMix64 output function [STEE2014] (Stafford's Mix13 [STAF2011]): value k
of sequence s is mix(s * 2^32 + k) >> 11, given here as its 21 high and 32
low bits, divided by 2^53.
*/

static double
unitValue(unsigned long high21, unsigned long low32) {
    return ((double)high21 * 4294967296.0 + (double)low32) / 9007199254740992.0;
}

TEST(SplitMix64SequenceTest, given_sequences_when_firstValues_then_matchReferenceMixer) {
    // 1. Arrange
    const unsigned long sequences[3] = {0x00000000UL, 0x00000001UL, 0xDEADBEEFUL};
    const unsigned long expected[3][3][2] = {
        {{0x000000UL, 0x00000000UL}, {0x0AD242UL, 0xC3A20160UL}, {0x1B7A47UL, 0x12E74562UL}},
        {{0x1B0416UL, 0xFD22161FUL}, {0x020DC2UL, 0x364447EDUL}, {0x1E58D2UL, 0x49CFBFDAUL}},
        {{0x1B6DBFUL, 0x72FCDBDDUL}, {0x0BB19FUL, 0x429498FDUL}, {0x139F23UL, 0x333038B4UL}}
    };
    int s;
    int k;

    for ( s = 0; s < 3; s++ ) {
        SplitMix64Sequence sequence;
        sequence.startSequence(sequences[s]);
        for ( k = 0; k < 3; k++ ) {
            // 2. Action
            const double value = sequence.nextUnitInterval();

            // 3. Assert
            EXPECT_EQ(value, unitValue(expected[s][k][0], expected[s][k][1]));
        }
    }
}

TEST(SplitMix64SequenceTest, given_newSequence_when_firstValue_then_sequenceZero) {
    // 1. Arrange
    SplitMix64Sequence fresh;
    SplitMix64Sequence started;
    int k;
    started.startSequence(0UL);

    for ( k = 0; k < 10; k++ ) {
        // 2. Action and 3. Assert
        EXPECT_EQ(fresh.nextUnitInterval(), started.nextUnitInterval());
    }
}

/**
C++ port note: the count is a long, since `int` has 16 bits on Turbo C++ 3.0
*/
TEST(SplitMix64SequenceTest, given_sequence_when_100000Values_then_lastMatchesReferenceMixer) {
    // 1. Arrange
    SplitMix64Sequence sequence;
    double value = -1.0;
    double minimum = 1.0;
    double maximum = 0.0;
    long k;
    sequence.startSequence(12345UL);

    // 2. Action
    for ( k = 0; k < 100000L; k++ ) {
        value = sequence.nextUnitInterval();
        if ( value < minimum ) {
            minimum = value;
        }
        if ( value > maximum ) {
            maximum = value;
        }
    }

    // 3. Assert
    EXPECT_EQ(value, unitValue(0x0A8048UL, 0x3EF1E24CUL));
    EXPECT_GE(minimum, 0.0);
    EXPECT_LT(maximum, 1.0);
}

TEST(SplitMix64SequenceTest, given_restartedSequence_when_values_then_repeated) {
    // 1. Arrange
    SplitMix64Sequence sequence;
    double first[5];
    int k;
    sequence.startSequence(77UL);
    for ( k = 0; k < 5; k++ ) {
        first[k] = sequence.nextUnitInterval();
    }

    // 2. Action
    sequence.startSequence(77UL);

    // 3. Assert
    for ( k = 0; k < 5; k++ ) {
        EXPECT_EQ(sequence.nextUnitInterval(), first[k]);
    }
}

VITRAL_TEST_MAIN()
