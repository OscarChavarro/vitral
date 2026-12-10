#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/sound/DmxSoundPersistence.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DmxSoundPersistence, with their helpers.
*/
class DmxSoundPersistenceTest
{
  protected:
    /**
    A DMX lump of a format, a rate and a number of samples (the sample i is i), with extra bytes after them
    */
    static ArrayList<unsigned char> lumpOf(long format, long rate, long samples, long declared, long extra);

    static PcmSound *read(const ArrayList<unsigned char> &bytes);
};

ArrayList<unsigned char> DmxSoundPersistenceTest::lumpOf(long format, long rate, long samples, long declared,
                                                                long extra)
{
    long i;
    ArrayList<unsigned char> bytes;
    bytes.add(((unsigned char)(format)));
    bytes.add(0);
    bytes.add(((unsigned char)(rate & 0xFF)));
    bytes.add(((unsigned char)(rate >> 8)));
    for (i = 0; i < 4; i++)
    {
        bytes.add(((unsigned char)((declared >> (8 * i)) & 0xFF)));
    }
    for (i = 0; i < samples + extra; i++)
    {
        bytes.add(((unsigned char)(i & 0xFF)));
    }
    return bytes;
}

PcmSound *DmxSoundPersistenceTest::read(const ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));
    String problem;
    PcmSound *sound = DmxSoundPersistence::importSound(*in, ((long)(bytes.size())), &problem);
    delete in;
    return sound;
}

TEST_F(DmxSoundPersistenceTest, ReadsTheSamplesBetweenThePaddings)
{
    // Arrange
    const ArrayList<unsigned char> bytes = lumpOf(3, 11025, 100, 100, 4);

    // Action
    PcmSound *sound = read(bytes);

    // Assert: the 16 samples at each end are not played, nor the bytes after the samples
    ASSERT_NE(NULL, sound);
    EXPECT_EQ(11025, sound->getSampleRate());
    EXPECT_EQ(1, sound->getChannels());
    EXPECT_EQ(8, sound->getBitsPerSample());
    ASSERT_EQ(68, sound->getFrameCount());
    EXPECT_EQ(16, sound->getData().get(0));
    EXPECT_EQ(83, sound->getData().get(67));
    delete sound;
}

TEST_F(DmxSoundPersistenceTest, DoesNotReadWhatDmxDoesNotPlay)
{
    // Arrange: another format, more samples than the lump has, too few samples, and the shortest sound played
    const ArrayList<unsigned char> speaker = lumpOf(0, 140, 100, 100, 0);
    const ArrayList<unsigned char> cut = lumpOf(3, 11025, 100, 101, 0);
    const ArrayList<unsigned char> shortest = lumpOf(3, 11025, 48, 48, 0);
    const ArrayList<unsigned char> played = lumpOf(3, 11025, 49, 49, 0);

    // Action
    PcmSound *fromSpeaker = read(speaker);
    PcmSound *fromCut = read(cut);
    PcmSound *fromShortest = read(shortest);
    PcmSound *fromPlayed = read(played);

    // Assert
    EXPECT_EQ(NULL, fromSpeaker);
    EXPECT_EQ(NULL, fromCut);
    EXPECT_EQ(NULL, fromShortest);
    ASSERT_NE(NULL, fromPlayed);
    EXPECT_EQ(17, fromPlayed->getFrameCount());
    delete fromPlayed;
}

TEST_F(DmxSoundPersistenceTest, ReadsTheSoundOfThePistolOfDoom)
{
    // Arrange
    const String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == NULL)
    {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }
    String problem;
    WadDirectory directory;
    ASSERT_TRUE(WadArchivePersistence::importDirectory(*in, &directory, &problem));
    const WadLump &pistol = directory.getLump(directory.findLump("DSPISTOL"));
    in->seek(pistol.getPosition());

    // Action
    PcmSound *sound = DmxSoundPersistence::importSound(*in, pistol.getSize(), &problem);
    in->close();
    delete in;

    // Assert: the header, then the samples but the paddings
    ASSERT_NE(NULL, sound);
    EXPECT_EQ(11025, sound->getSampleRate());
    EXPECT_EQ(pistol.getSize() - DmxSoundPersistence::HEADER_SIZE - 2 * DmxSoundPersistence::PADDING,
              sound->getFrameCount());
    delete sound;
}

VITRAL_TEST_MAIN()
