package vsdk.toolkit.media.music.synthesis;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

class OplChipTest
{
    private static final int CHANNEL = 10;

    /**
    A chip with the channel of the test, whose modulator is silent
    */
    private static OplChip chipOf(int waveform, int levels, int attackAndDecay, int sustainAndRelease)
    {
        final OplChip chip = new OplChip();
        chip.write(OplChip.NEW_MODE, 1);
        chip.write(OplChip.operatorRegisterOf(OplChip.LEVELS, CHANNEL, false), 0x3F);
        chip.write(OplChip.operatorRegisterOf(OplChip.FLAGS, CHANNEL, true), 0x21);
        chip.write(OplChip.operatorRegisterOf(OplChip.LEVELS, CHANNEL, true), levels);
        chip.write(OplChip.operatorRegisterOf(OplChip.ATTACK_AND_DECAY, CHANNEL, true), attackAndDecay);
        chip.write(OplChip.operatorRegisterOf(OplChip.SUSTAIN_AND_RELEASE, CHANNEL, true), sustainAndRelease);
        chip.write(OplChip.operatorRegisterOf(OplChip.WAVEFORM, CHANNEL, true), waveform);
        chip.write(OplChip.channelRegisterOf(OplChip.CONNECTION, CHANNEL), OplChip.LEFT);
        return chip;
    }

    /**
    The frequency 580 of the block 4 is the A of 440 Hz
    */
    private static void press(OplChip chip, boolean pressed)
    {
        chip.write(OplChip.channelRegisterOf(OplChip.FREQUENCY, CHANNEL), 580 & 0xFF);
        chip.write(OplChip.channelRegisterOf(OplChip.KEY_AND_BLOCK, CHANNEL),
            (pressed ? OplChip.PRESSED : 0) | (4 << 2) | (580 >> 8));
    }

    private static int[] play(OplChip chip, int samples)
    {
        final int[] left = new int[samples];
        for ( int i = 0; i < samples; i++ ) {
            chip.advance();
            left[i] = chip.getLeft();
        }
        return left;
    }

    private static int greatestOf(int[] samples)
    {
        int greatest = samples[0];
        for ( int i = 1; i < samples.length; i++ ) {
            greatest = Math.max(greatest, samples[i]);
        }
        return greatest;
    }

    private static int leastOf(int[] samples)
    {
        int least = samples[0];
        for ( int i = 1; i < samples.length; i++ ) {
            least = Math.min(least, samples[i]);
        }
        return least;
    }

    @Test
    void theRegistersOfAnOperatorAreInGroups()
    {
        // Arrange, action and assert: the operators 0 to 5, 8 to 13 and 16 to 21 of each half
        expectEq(0x20, OplChip.operatorRegisterOf(OplChip.FLAGS, 0, false));
        expectEq(0x23, OplChip.operatorRegisterOf(OplChip.FLAGS, 0, true));
        expectEq(0x48, OplChip.operatorRegisterOf(OplChip.LEVELS, 3, false));
        expectEq(0xF5, OplChip.operatorRegisterOf(OplChip.WAVEFORM, 8, true));
        expectEq(0x189, OplChip.operatorRegisterOf(OplChip.SUSTAIN_AND_RELEASE, 13, false));
        expectEq(0x1C8, OplChip.channelRegisterOf(OplChip.CONNECTION, 17));
    }

    @Test
    void playsASineAtItsFrequencyAndSide()
    {
        // Arrange
        final OplChip chip = chipOf(0, 0, 0xF0, 0x0F);

        // Action
        press(chip, true);
        final int[] second = play(chip, OplChip.SAMPLE_RATE);
        int crossings = 0;
        for ( int i = 1; i < second.length; i++ ) {
            crossings += second[i - 1] < 0 && second[i] >= 0 ? 1 : 0;
        }

        // Assert: the silent channels give -1 each one, as the ones of the chip
        expectNear(440.0, crossings, 1.0);
        expectNear(4084.0, greatestOf(second), 20.0);
        expectNear(-4085.0, leastOf(second), 20.0);
        expectNear(0.0, chip.getRight(), 20.0);
    }

    @Test
    void hasTheEightWavesOnlyAsAnOpl3()
    {
        for ( int waveform = 0; waveform < 8; waveform++ ) {
            // Arrange
            final OplChip chip = chipOf(waveform, 0, 0xF0, 0x0F);

            // Action
            press(chip, true);
            final int least = leastOf(play(chip, 2000));

            // Assert: the waves 1, 2, 3 and 5 are never under zero
            expectTrue(waveform == 0 || waveform == 4 || waveform > 5 ? least < -4000 : least > -20);
        }

        // Action: a YM3812 has the first 9 channels, not the one of the test
        final OplChip opl2 = chipOf(0, 0, 0xF0, 0x0F);
        opl2.write(OplChip.NEW_MODE, 0);
        press(opl2, true);

        // Assert
        expectTrue(greatestOf(play(opl2, 2000)) < 20);
    }

    @Test
    void eachStepOfTheLevelTakesThreeQuartersOfADecibel()
    {
        // Arrange
        final OplChip whole = chipOf(0, 0, 0xF0, 0x0F);
        final OplChip softer = chipOf(0, 8, 0xF0, 0x0F);

        // Action
        press(whole, true);
        press(softer, true);

        // Assert: 8 steps are 6 dB, the half
        expectNear(0.5 * greatestOf(play(whole, 2000)), greatestOf(play(softer, 2000)), 20.0);
    }

    @Test
    void theEnvelopeAttacksDecaysAndIsReleased()
    {
        // Arrange: the attack 4, and the decay 7 down to 12 dB
        final OplChip chip = chipOf(0, 0, 0x47, 0x47);

        // Action
        final boolean silentBefore = chip.isSilent(CHANNEL);
        press(chip, true);
        final int start = greatestOf(play(chip, 200));
        final int peak = greatestOf(play(chip, 20000));
        play(chip, 40000);
        final int held = greatestOf(play(chip, 2000));
        final boolean silentWhileHeld = chip.isSilent(CHANNEL);
        press(chip, false);
        play(chip, 60000);

        // Assert
        expectTrue(silentBefore);
        expectTrue(start < peak / 4);
        expectGt(peak, 3500);
        expectNear(0.25 * 4084.0, held, 60.0);
        expectFalse(silentWhileHeld);
        expectTrue(chip.isSilent(CHANNEL));
    }
}
