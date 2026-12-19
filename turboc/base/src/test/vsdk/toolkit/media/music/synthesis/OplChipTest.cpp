#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/synthesis/OplChip.h"

static const int CHANNEL = 10;

/**
A chip with the channel of the test, whose modulator is silent
*/
static OplChip chipOf(int waveform, int levels, int attackAndDecay, int sustainAndRelease)
{
    OplChip chip;
    chip.write(OplChip::NEW_MODE, 1);
    chip.write(OplChip::operatorRegisterOf(OplChip::LEVELS, CHANNEL, FALSE), 0x3F);
    chip.write(OplChip::operatorRegisterOf(OplChip::FLAGS, CHANNEL, TRUE), 0x21);
    chip.write(OplChip::operatorRegisterOf(OplChip::LEVELS, CHANNEL, TRUE), levels);
    chip.write(OplChip::operatorRegisterOf(OplChip::ATTACK_AND_DECAY, CHANNEL, TRUE), attackAndDecay);
    chip.write(OplChip::operatorRegisterOf(OplChip::SUSTAIN_AND_RELEASE, CHANNEL, TRUE), sustainAndRelease);
    chip.write(OplChip::operatorRegisterOf(OplChip::WAVEFORM, CHANNEL, TRUE), waveform);
    chip.write(OplChip::channelRegisterOf(OplChip::CONNECTION, CHANNEL), OplChip::LEFT);
    return chip;
}

/**
The frequency 580 of the block 4 is the A of 440 Hz
*/
static void press(OplChip &chip, BOOLEAN pressed)
{
    chip.write(OplChip::channelRegisterOf(OplChip::FREQUENCY, CHANNEL), 580 & 0xFF);
    chip.write(OplChip::channelRegisterOf(OplChip::KEY_AND_BLOCK, CHANNEL),
               (pressed ? OplChip::PRESSED : 0) | (4 << 2) | (580 >> 8));
}

static ArrayList<long> play(OplChip &chip, long samples)
{
    long i;

    ArrayList<long> left;
    for (i = 0; i < samples; i++)
    {
        chip.advance();
        left.add(chip.getLeft());
    }
    return left;
}

static long greatestOf(const ArrayList<long> &samples)
{
    long i;

    long greatest = samples.get(0);
    for (i = 1; i < samples.size(); i++)
    {
        greatest = Math::max(greatest, samples.get(i));
    }
    return greatest;
}

static long leastOf(const ArrayList<long> &samples)
{
    long i;

    long least = samples.get(0);
    for (i = 1; i < samples.size(); i++)
    {
        least = Math::min(least, samples.get(i));
    }
    return least;
}

TEST(OplChipTest, TheRegistersOfAnOperatorAreInGroups)
{
    // Arrange, action and assert: the operators 0 to 5, 8 to 13 and 16 to 21 of each half
    EXPECT_EQ(0x20, OplChip::operatorRegisterOf(OplChip::FLAGS, 0, FALSE));
    EXPECT_EQ(0x23, OplChip::operatorRegisterOf(OplChip::FLAGS, 0, TRUE));
    EXPECT_EQ(0x48, OplChip::operatorRegisterOf(OplChip::LEVELS, 3, FALSE));
    EXPECT_EQ(0xF5, OplChip::operatorRegisterOf(OplChip::WAVEFORM, 8, TRUE));
    EXPECT_EQ(0x189, OplChip::operatorRegisterOf(OplChip::SUSTAIN_AND_RELEASE, 13, FALSE));
    EXPECT_EQ(0x1C8, OplChip::channelRegisterOf(OplChip::CONNECTION, 17));
}

TEST(OplChipTest, PlaysASineAtItsFrequencyAndSide)
{
    long i;

    // Arrange
    OplChip chip = chipOf(0, 0, 0xF0, 0x0F);

    // Action
    press(chip, TRUE);
    const ArrayList<long> second = play(chip, OplChip::SAMPLE_RATE);
    int crossings = 0;
    for (i = 1; i < second.size(); i++)
    {
        crossings += second.get(i - 1) < 0 && second.get(i) >= 0 ? 1 : 0;
    }

    // Assert: the silent channels give -1 each one, as the ones of the chip
    EXPECT_NEAR(440.0, crossings, 1.0);
    EXPECT_NEAR(4084.0, greatestOf(second), 20.0);
    EXPECT_NEAR(-4085.0, leastOf(second), 20.0);
    EXPECT_NEAR(0.0, chip.getRight(), 20.0);
}

TEST(OplChipTest, HasTheEightWavesOnlyAsAnOpl3)
{
    int waveform;

    for (waveform = 0; waveform < 8; waveform++)
    {
        // Arrange
        OplChip chip = chipOf(waveform, 0, 0xF0, 0x0F);

        // Action
        press(chip, TRUE);
        const long least = leastOf(play(chip, 2000));

        // Assert: the waves 1, 2, 3 and 5 are never under zero
        EXPECT_TRUE(waveform == 0 || waveform == 4 || waveform > 5 ? least < -4000 : least > -20);
    }

    // Action: a YM3812 has the first 9 channels, not the one of the test
    OplChip opl2 = chipOf(0, 0, 0xF0, 0x0F);
    opl2.write(OplChip::NEW_MODE, 0);
    press(opl2, TRUE);

    // Assert
    EXPECT_TRUE(greatestOf(play(opl2, 2000)) < 20);
}

TEST(OplChipTest, EachStepOfTheLevelTakesThreeQuartersOfADecibel)
{
    // Arrange
    OplChip whole = chipOf(0, 0, 0xF0, 0x0F);
    OplChip softer = chipOf(0, 8, 0xF0, 0x0F);

    // Action
    press(whole, TRUE);
    press(softer, TRUE);

    // Assert: 8 steps are 6 dB, the half
    EXPECT_NEAR(0.5 * greatestOf(play(whole, 2000)), greatestOf(play(softer, 2000)), 20.0);
}

TEST(OplChipTest, TheEnvelopeAttacksDecaysAndIsReleased)
{
    // Arrange: the attack 4, and the decay 7 down to 12 dB
    OplChip chip = chipOf(0, 0, 0x47, 0x47);

    // Action
    const BOOLEAN silentBefore = chip.isSilent(CHANNEL);
    press(chip, TRUE);
    const long start = greatestOf(play(chip, 200));
    const long peak = greatestOf(play(chip, 20000));
    play(chip, 40000L);
    const long held = greatestOf(play(chip, 2000));
    const BOOLEAN silentWhileHeld = chip.isSilent(CHANNEL);
    press(chip, FALSE);
    play(chip, 60000L);

    // Assert
    EXPECT_TRUE(silentBefore);
    EXPECT_TRUE(start < peak / 4);
    EXPECT_GT(peak, 3500);
    EXPECT_NEAR(0.25 * 4084.0, held, 60.0);
    EXPECT_FALSE(silentWhileHeld);
    EXPECT_TRUE(chip.isSilent(CHANNEL));
}

VITRAL_TEST_MAIN()
