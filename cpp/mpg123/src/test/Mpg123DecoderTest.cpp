#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/AudioCompressed.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/mpg123/Mpg123AudioDecoder.h"
#include "vsdk/toolkit/media/sound/mpg123/Mpg123StreamDecoder.h"

/**
MP3 of silence, made here: frames of 128 kbps at 44100 Hz in stereo, whose side
information is all zeros.
*/
class Mpg123DecoderTest : public ::testing::Test
{
  protected:
    static constexpr int FRAME_SIZE = 417;
    static constexpr int FRAME_SAMPLES = 1152;

    static java::ArrayList<unsigned char> silence(int frames)
    {
        static constexpr unsigned char HEADER[] = {0xFF, 0xFB, 0x90, 0x00};
        java::ArrayList<unsigned char> bytes;
        for (int i = 0; i < frames * FRAME_SIZE; i++)
        {
            const int place = i % FRAME_SIZE;
            bytes.add(place < 4 ? HEADER[place] : 0);
        }
        return bytes;
    }
};

constexpr int Mpg123DecoderTest::FRAME_SAMPLES;

TEST_F(Mpg123DecoderTest, decodesAWholeSound)
{
    Mpg123AudioDecoder decoder;
    const AudioCompressed audio(silence(4));
    const PcmSound *sound = audio.decompress(decoder);

    EXPECT_EQ(44100, sound->getSampleRate());
    EXPECT_EQ(2, sound->getChannels());
    EXPECT_EQ(16, sound->getBitsPerSample());
    EXPECT_EQ(4 * FRAME_SAMPLES, sound->getFrameCount());
    EXPECT_EQ(0.0, sound->getSample(100, 1));
    delete sound;
}

TEST_F(Mpg123DecoderTest, givesTheSamplesThatItsBytesHave)
{
    const java::ArrayList<unsigned char> bytes = silence(6);
    Mpg123StreamDecoder decoder(false);
    java::ArrayList<short> samples;
    int frames = 0;
    short part[512 * 2];
    EXPECT_EQ(0, decoder.read(part, 512));
    for (int i = 0; i < bytes.size(); i += 100)
    {
        const int left = static_cast<int>(bytes.size()) - i;
        decoder.feed(&bytes.get(i), left < 100 ? left : 100);
        for (int count = decoder.read(part, 512); count > 0; count = decoder.read(part, 512))
        {
            frames += count;
        }
    }
    EXPECT_EQ(6 * FRAME_SAMPLES, frames);
    EXPECT_EQ(44100, decoder.getSampleRate());
    EXPECT_EQ(2, decoder.getChannels());

    decoder.reset();
    EXPECT_EQ(0, decoder.getSampleRate());
    EXPECT_EQ(0, decoder.read(part, 512));
}

TEST_F(Mpg123DecoderTest, bytesWithoutSoundAreAnError)
{
    Mpg123AudioDecoder decoder;
    java::ArrayList<unsigned char> bytes;
    bytes.add(0xFF);
    bytes.add(0xFB);
    const AudioCompressed audio(bytes);

    EXPECT_TRUE(decoder.accepts(AudioCompressed::COMPRESSION_MP3));
    EXPECT_FALSE(decoder.accepts(AudioCompressed::COMPRESSION_OGG_VORBIS));
    EXPECT_THROW(delete audio.decompress(decoder), java::IOException);
}
