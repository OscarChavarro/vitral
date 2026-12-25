#include <gtest/gtest.h>

#include "java/io/ByteArrayOutputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/sound/DmxSoundPersistence.h"
#include "vsdk/toolkit/io/sound/WavPersistence.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DmxSoundPersistence, with their helpers.
*/
class DmxSoundPersistenceTest : public ::testing::Test
{
  protected:
    /**
    A DMX lump of a format, a rate and a number of samples (the sample i is i), with extra bytes after them
    */
    static java::ArrayList<unsigned char> lumpOf(int format, int rate, int samples, int declared, int extra);

    static PcmSound *read(const java::ArrayList<unsigned char> &bytes);

    /**
    The first bytes of a lump
    */
    static java::ArrayList<unsigned char> startOf(const java::ArrayList<unsigned char> &bytes, int size);

    /**
    The position after reading the lump, followed by bytes of another lump
    */
    static long positionAfter(const java::ArrayList<unsigned char> &bytes);
};

java::ArrayList<unsigned char> DmxSoundPersistenceTest::lumpOf(int format, int rate, int samples, int declared,
                                                                int extra)
{
    java::ArrayList<unsigned char> bytes;
    bytes.add(static_cast<unsigned char>(format));
    bytes.add(0);
    bytes.add(static_cast<unsigned char>(rate & 0xFF));
    bytes.add(static_cast<unsigned char>(rate >> 8));
    for (int i = 0; i < 4; i++)
    {
        bytes.add(static_cast<unsigned char>((declared >> (8 * i)) & 0xFF));
    }
    for (int i = 0; i < samples + extra; i++)
    {
        bytes.add(static_cast<unsigned char>(i & 0xFF));
    }
    return bytes;
}

PcmSound *DmxSoundPersistenceTest::read(const java::ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    PcmSound *sound = DmxSoundPersistence::importSound(*in, static_cast<int>(bytes.size()));
    delete in;
    return sound;
}

java::ArrayList<unsigned char> DmxSoundPersistenceTest::startOf(const java::ArrayList<unsigned char> &bytes, int size)
{
    java::ArrayList<unsigned char> start;
    for (int i = 0; i < size; i++)
    {
        start.add(bytes.get(i));
    }
    return start;
}

long DmxSoundPersistenceTest::positionAfter(const java::ArrayList<unsigned char> &bytes)
{
    java::ArrayList<unsigned char> file = bytes;
    for (int i = 0; i < 8; i++)
    {
        file.add(0xEE);
    }
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&file.get(0), static_cast<int>(file.size()));
    delete DmxSoundPersistence::importSound(*in, static_cast<int>(bytes.size()));
    long position = -1;
    in->position(&position);
    delete in;
    return position;
}

TEST_F(DmxSoundPersistenceTest, ReadsTheSamplesBetweenThePaddings)
{
    // Arrange
    const java::ArrayList<unsigned char> bytes = lumpOf(3, 11025, 100, 100, 4);

    // Action
    PcmSound *sound = read(bytes);

    // Assert: the 16 samples at each end are not played, nor the bytes after the samples
    ASSERT_NE(nullptr, sound);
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
    const java::ArrayList<unsigned char> speaker = lumpOf(0, 140, 100, 100, 0);
    const java::ArrayList<unsigned char> cut = lumpOf(3, 11025, 100, 101, 0);
    const java::ArrayList<unsigned char> shortest = lumpOf(3, 11025, 48, 48, 0);
    const java::ArrayList<unsigned char> played = lumpOf(3, 11025, 49, 49, 0);

    // Action
    PcmSound *fromSpeaker = read(speaker);
    PcmSound *fromCut = read(cut);
    PcmSound *fromShortest = read(shortest);
    PcmSound *fromPlayed = read(played);

    // Assert
    EXPECT_EQ(nullptr, fromSpeaker);
    EXPECT_EQ(nullptr, fromCut);
    EXPECT_EQ(nullptr, fromShortest);
    ASSERT_NE(nullptr, fromPlayed);
    EXPECT_EQ(17, fromPlayed->getFrameCount());
    delete fromPlayed;
}

TEST_F(DmxSoundPersistenceTest, ReadsTheSoundOfThePistolOfDoom)
{
    // Arrange
    const java::String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const WadLump &pistol = directory.getLump(directory.findLump("DSPISTOL"));
    in->seek(pistol.getPosition());

    // Action
    PcmSound *sound = DmxSoundPersistence::importSound(*in, pistol.getSize());
    in->close();
    delete in;

    // Assert: the header, then the samples but the paddings
    ASSERT_NE(nullptr, sound);
    EXPECT_EQ(11025, sound->getSampleRate());
    EXPECT_EQ(pistol.getSize() - DmxSoundPersistence::HEADER_SIZE - 2 * DmxSoundPersistence::PADDING,
              sound->getFrameCount());
    delete sound;
}

TEST_F(DmxSoundPersistenceTest, DoesNotReadALumpShorterThanTheHeader)
{
    // Arrange: the format and the rate, without the number of samples
    const java::ArrayList<unsigned char> bytes = startOf(lumpOf(3, 11025, 0, 0, 0), 4);

    // Action
    PcmSound *sound = read(bytes);

    // Assert
    EXPECT_EQ(nullptr, sound);
}

TEST_F(DmxSoundPersistenceTest, ReadsEveryByteOfTheLumpAndNoneAfterIt)
{
    // Arrange: a sound with extra bytes, one cut, one of another format, and a lump shorter than the header
    const java::ArrayList<unsigned char> lumps[] = { lumpOf(3, 11025, 100, 100, 5), lumpOf(3, 11025, 100, 101, 0), lumpOf(0, 140, 10, 10, 0), startOf(lumpOf(0, 140, 10, 10, 0), 5) };

    for (const java::ArrayList<unsigned char> &lump : lumps)
    {
        // Action
        const long after = positionAfter(lump);

        // Assert
        EXPECT_EQ(static_cast<long>(lump.size()), after);
    }
}

TEST_F(DmxSoundPersistenceTest, WritesTheSoundOfThePistolOfDoomAsAWave)
{
    // Arrange
    const java::String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const WadLump &pistol = directory.getLump(directory.findLump("DSPISTOL"));
    in->seek(pistol.getPosition());
    PcmSound *sound = DmxSoundPersistence::importSound(*in, pistol.getSize());
    in->close();
    delete in;
    ASSERT_NE(nullptr, sound);
    java::ByteArrayOutputStream bytes;

    // Action
    FilePersistenceElement *out = new FilePersistenceElement(&bytes);
    WavPersistence::exportWav(*out, *sound);
    delete out;
    FilePersistenceElement *back = FilePersistenceElement::ofBytes(bytes.toByteArray(), bytes.size());
    PcmSound *wave = WavPersistence::importWav(*back, bytes.size());
    delete back;

    // Assert: a header of 44 bytes, the samples and the padding of an odd number of them
    EXPECT_EQ(44 + sound->getFrameCount() + sound->getFrameCount() % 2, bytes.size());
    ASSERT_NE(nullptr, wave);
    EXPECT_EQ(11025, wave->getSampleRate());
    ASSERT_EQ(sound->getData().size(), wave->getData().size());
    for (long i = 0; i < sound->getData().size(); i++)
    {
        ASSERT_EQ(sound->getData().get(i), wave->getData().get(i)) << "byte " << i;
    }
    delete wave;
    delete sound;
}
