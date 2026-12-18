#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/sound/doom/DoomSoundLumpPersistence.h"
#include "vsdk/toolkit/media/doom/DoomSoundLump.h"

/*
The sound lumps of Doom of both kinds, as samples with the words of a player.
*/

/// The lump of some bytes followed by padding zeros, owned by the caller
static DoomSoundLump *read(const unsigned char *start, int count, int padding, const char *name)
{
    ArrayList<unsigned char> bytes;
    String problem;
    int i;

    for (i = 0; i < count; i++)
    {
        bytes.add(start[i]);
    }
    for (i = 0; i < padding; i++)
    {
        bytes.add(0);
    }
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));
    DoomSoundLump *lump = DoomSoundLumpPersistence::importSoundLump(*in, bytes.size(), name, &problem);
    delete in;
    EXPECT_TRUE(problem.isEmpty());
    return lump;
}

static const unsigned char DIGITIZED[] = { 3, 0, 0x11, 0x2B, 100, 0, 0, 0 };
static const unsigned char PC_SPEAKER[] = { 0, 0, 2, 0, 1, 1 };
static const unsigned char SHORT_DIGITIZED[] = { 3, 0, 2, 0, 1, 1 };

TEST(DoomSoundLumpPersistenceTest, readsADigitizedSoundWithItsOwnSamples)
{
    DoomSoundLump *lump = read(DIGITIZED, 8, 100, "DSPISTOL");

    ASSERT_TRUE(lump != NULL);
    EXPECT_STREQ("DSPISTOL", lump->getName().c_str());
    EXPECT_STREQ("11025 Hz, 8 bits, mono", lump->getDescription().c_str());
    EXPECT_STREQ("DSPISTOL  11025 Hz, 8 bits, mono", lump->describe().c_str());
    EXPECT_EQ(68, lump->getSound().getFrameCount());
    EXPECT_DOUBLE_EQ(68.0 / 11025.0, lump->getSound().getDuration());
    delete lump;
}

TEST(DoomSoundLumpPersistenceTest, readsASoundOfThePcSpeakerAsSquareWaves)
{
    DoomSoundLump *lump = read(PC_SPEAKER, 6, 0, "DPPISTOL");

    ASSERT_TRUE(lump != NULL);
    EXPECT_STREQ("PC speaker, 2 tones", lump->getDescription().c_str());
    EXPECT_EQ(DoomSoundLumpPersistence::PC_SPEAKER_SAMPLE_RATE, lump->getSound().getSampleRate());
    EXPECT_EQ(2 * 308, lump->getSound().getFrameCount());
    delete lump;
}

TEST(DoomSoundLumpPersistenceTest, givesNothingForALumpThatDmxDoesNotPlay)
{
    EXPECT_TRUE(read(PC_SPEAKER, 6, 0, "DSPISTOL") == NULL);
    EXPECT_TRUE(read(SHORT_DIGITIZED, 6, 0, "DPPISTOL") == NULL);
}

VITRAL_TEST_MAIN()
