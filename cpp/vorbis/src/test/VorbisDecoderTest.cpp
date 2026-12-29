#include <cmath>

#include <gtest/gtest.h>
#include <vorbis/vorbisenc.h>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/AudioCompressed.h"
#include "vsdk/toolkit/media/sound/AudioStreamSource.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/vorbis/VorbisAudioDecoder.h"
#include "vsdk/toolkit/media/sound/vorbis/VorbisStreamDecoder.h"

/**
Ogg Vorbis files made here with the encoder of libvorbis: a wave of 441 Hz at
half of the greatest level, in the first channel, and silence in the others.
*/
class VorbisDecoderTest : public ::testing::Test
{
  protected:
    static constexpr int FRAMES = 10000;
    static constexpr double PI = 3.14159265358979323846;

    static double waveAt(int frame, int sampleRate)
    {
        return 0.5 * std::sin(2.0 * PI * 441.0 * frame / sampleRate);
    }

    static void addPage(java::ArrayList<unsigned char> &bytes, const ogg_page &page)
    {
        for (long i = 0; i < page.header_len; i++)
        {
            bytes.add(page.header[i]);
        }
        for (long i = 0; i < page.body_len; i++)
        {
            bytes.add(page.body[i]);
        }
    }

    static void addBlocks(vorbis_dsp_state &synthesis, vorbis_block &block, ogg_stream_state &stream)
    {
        ogg_packet packet;
        while (vorbis_analysis_blockout(&synthesis, &block) == 1)
        {
            vorbis_analysis(&block, nullptr);
            vorbis_bitrate_addblock(&block);
            while (vorbis_bitrate_flushpacket(&synthesis, &packet) == 1)
            {
                ogg_stream_packetin(&stream, &packet);
            }
        }
    }

    static java::ArrayList<unsigned char> encode(int channels, int sampleRate, int serial)
    {
        vorbis_info info;
        vorbis_comment comment;
        vorbis_dsp_state synthesis;
        vorbis_block block;
        ogg_stream_state stream;
        vorbis_info_init(&info);
        EXPECT_EQ(0, vorbis_encode_init_vbr(&info, channels, sampleRate, 0.6F));
        vorbis_comment_init(&comment);
        vorbis_analysis_init(&synthesis, &info);
        vorbis_block_init(&synthesis, &block);
        ogg_stream_init(&stream, serial);

        ogg_packet headers[3];
        vorbis_analysis_headerout(&synthesis, &comment, &headers[0], &headers[1], &headers[2]);
        for (ogg_packet &header : headers)
        {
            ogg_stream_packetin(&stream, &header);
        }
        java::ArrayList<unsigned char> bytes;
        ogg_page page;
        while (ogg_stream_flush(&stream, &page) != 0)
        {
            addPage(bytes, page);
        }
        float **channelsRef = vorbis_analysis_buffer(&synthesis, FRAMES);
        for (int i = 0; i < FRAMES; i++)
        {
            for (int channel = 0; channel < channels; channel++)
            {
                channelsRef[channel][i] = channel == 0 ? static_cast<float>(waveAt(i, sampleRate)) : 0.0F;
            }
        }
        vorbis_analysis_wrote(&synthesis, FRAMES);
        addBlocks(synthesis, block, stream);
        vorbis_analysis_wrote(&synthesis, 0);
        addBlocks(synthesis, block, stream);
        while (ogg_stream_flush(&stream, &page) != 0)
        {
            addPage(bytes, page);
        }
        ogg_stream_clear(&stream);
        vorbis_block_clear(&block);
        vorbis_dsp_clear(&synthesis);
        vorbis_comment_clear(&comment);
        vorbis_info_clear(&info);
        return bytes;
    }

    static java::ArrayList<unsigned char> partOf(const java::ArrayList<unsigned char> &bytes, long from, long to)
    {
        java::ArrayList<unsigned char> part;
        for (long i = from; i < to; i++)
        {
            part.add(bytes.get(i));
        }
        return part;
    }

    static java::ArrayList<unsigned char> join(const java::ArrayList<unsigned char> &first,
                                               const java::ArrayList<unsigned char> &second)
    {
        java::ArrayList<unsigned char> bytes(first);
        for (long i = 0; i < second.size(); i++)
        {
            bytes.add(second.get(i));
        }
        return bytes;
    }

    /// The end of the page that starts in a place
    static long endOfPage(const java::ArrayList<unsigned char> &bytes, long page)
    {
        const int segments = bytes.get(page + 26);
        long end = page + 27 + segments;
        for (int i = 0; i < segments; i++)
        {
            end += bytes.get(page + 27 + i);
        }
        return end;
    }
};

constexpr int VorbisDecoderTest::FRAMES;

TEST_F(VorbisDecoderTest, decodesAWholeSound)
{
    VorbisAudioDecoder decoder;
    const AudioCompressed audio(encode(2, 44100, 7));
    const PcmSound *sound = audio.decompress(decoder);

    EXPECT_EQ(44100, sound->getSampleRate());
    EXPECT_EQ(2, sound->getChannels());
    EXPECT_EQ(16, sound->getBitsPerSample());
    ASSERT_EQ(+FRAMES, sound->getFrameCount());
    for (int i = 0; i < FRAMES; i++)
    {
        ASSERT_NEAR(waveAt(i, 44100), sound->getSample(i, 0), 0.05) << "frame " << i;
        ASSERT_NEAR(0.0, sound->getSample(i, 1), 0.05) << "frame " << i;
    }
    delete sound;
}

TEST_F(VorbisDecoderTest, givesTheSamplesThatItsBytesHave)
{
    const java::ArrayList<unsigned char> bytes = encode(1, 22050, 7);
    VorbisAudioDecoder wholeDecoder;
    const PcmSound *sound = wholeDecoder.decode(AudioCompressed(bytes));
    VorbisStreamDecoder decoder;
    java::ArrayList<short> samples;
    short part[300 * 2];
    EXPECT_EQ(0, decoder.read(part, 300));
    EXPECT_EQ(0, decoder.getSampleRate());
    EXPECT_EQ(0, decoder.getChannels());
    for (long i = 0; i < bytes.size(); i += 100)
    {
        const long left = bytes.size() - i;
        decoder.feed(&bytes.get(i), left < 100 ? static_cast<int>(left) : 100);
        for (int count = decoder.read(part, 300); count > 0; count = decoder.read(part, 300))
        {
            for (int j = 0; j < count; j++)
            {
                samples.add(part[j]);
            }
        }
    }
    EXPECT_EQ(22050, decoder.getSampleRate());
    EXPECT_EQ(1, decoder.getChannels());
    ASSERT_EQ(+FRAMES, samples.size());
    for (int i = 0; i < FRAMES; i++)
    {
        ASSERT_EQ(sound->getSample(i, 0), samples.get(i) / 32768.0) << "frame " << i;
    }
    delete sound;

    decoder.reset();
    EXPECT_EQ(0, decoder.getSampleRate());
    EXPECT_EQ(0, decoder.read(part, 300));
    decoder.feed(&bytes.get(0), static_cast<int>(bytes.size()));
    EXPECT_EQ(300, decoder.read(part, 300) + decoder.read(part, 0));
    EXPECT_EQ(samples.get(299), part[299]);
}

TEST_F(VorbisDecoderTest, isHeardWhileItIsDecoded)
{
    const java::ArrayList<unsigned char> bytes = encode(2, 44100, 7);
    VorbisAudioDecoder wholeDecoder;
    const PcmSound *sound = wholeDecoder.decode(AudioCompressed(bytes));
    AudioStreamSource source(new VorbisStreamDecoder(), new AudioCompressed(bytes));
    EXPECT_EQ(44100, source.getSampleRate());
    source.start();
    short part[777 * 2];
    for (int i = 0; i < FRAMES + 777; i++)
    {
        if (i % 777 == 0)
        {
            source.fill(part, 777);
        }
        for (int channel = 0; channel < 2; channel++)
        {
            const double expected = i < FRAMES ? sound->getSample(i, channel) : 0.0;
            ASSERT_EQ(expected, part[2 * (i % 777) + channel] / 32768.0) << "frame " << i;
        }
    }
    EXPECT_FALSE(source.isPlaying());
    delete sound;
}

TEST_F(VorbisDecoderTest, aFileMayHaveSeveralSounds)
{
    VorbisAudioDecoder decoder;
    const java::ArrayList<unsigned char> first = encode(1, 44100, 7);
    const PcmSound *sound = decoder.decode(AudioCompressed(join(first, encode(1, 44100, 8))));
    EXPECT_EQ(2 * FRAMES, sound->getFrameCount());
    EXPECT_NEAR(waveAt(100, 44100), sound->getSample(FRAMES + 100, 0), 0.05);
    delete sound;

    const java::ArrayList<unsigned char> both = join(first, encode(2, 22050, 8));
    EXPECT_THROW(delete decoder.decode(AudioCompressed(both)), java::IOException);
    VorbisStreamDecoder streamDecoder;
    streamDecoder.feed(&both.get(0), static_cast<int>(both.size()));
    short part[512 * 2];
    int frames[2] = {0, 0};
    for (int count = streamDecoder.read(part, 512); count > 0; count = streamDecoder.read(part, 512))
    {
        EXPECT_EQ(streamDecoder.getChannels() == 1 ? 44100 : 22050, streamDecoder.getSampleRate());
        frames[streamDecoder.getChannels() - 1] += count;
    }
    EXPECT_EQ(+FRAMES, frames[0]);
    EXPECT_EQ(+FRAMES, frames[1]);
}

TEST_F(VorbisDecoderTest, aFileThatIsCutHasItsFirstPart)
{
    VorbisAudioDecoder decoder;
    java::ArrayList<unsigned char> bytes = encode(1, 44100, 7);
    // Two sounds, and only half of the second one
    const java::ArrayList<unsigned char> both = join(bytes, encode(1, 44100, 8));
    const PcmSound *sound = decoder.decode(AudioCompressed(partOf(both, 0, both.size() - bytes.size() / 2)));
    EXPECT_GE(sound->getFrameCount(), +FRAMES);
    EXPECT_LT(sound->getFrameCount(), 2 * FRAMES);
    delete sound;
}

/// The header is in the first two pages
TEST_F(VorbisDecoderTest, wrongBytesAreAnError)
{
    VorbisAudioDecoder decoder;
    EXPECT_TRUE(decoder.accepts(AudioCompressed::COMPRESSION_OGG_VORBIS));
    EXPECT_FALSE(decoder.accepts(AudioCompressed::COMPRESSION_MP3));

    java::ArrayList<unsigned char> noise;
    for (int i = 0; i < 1000; i++)
    {
        noise.add(static_cast<unsigned char>(i % 100));
    }
    EXPECT_THROW(delete decoder.decode(AudioCompressed(noise)), java::IOException);
    EXPECT_THROW(delete decoder.decode(AudioCompressed(partOf(noise, 0, 0))), java::IOException);

    const java::ArrayList<unsigned char> bytes = encode(1, 44100, 7);
    const long secondPage = endOfPage(bytes, 0);
    const long thirdPage = endOfPage(bytes, secondPage);
    // Without its first page, which says that it is Vorbis
    EXPECT_THROW(delete decoder.decode(AudioCompressed(partOf(bytes, secondPage, bytes.size()))), java::IOException);
    // Without the second one, with the rest of the header
    EXPECT_THROW(delete decoder.decode(AudioCompressed(
                     join(partOf(bytes, 0, secondPage), partOf(bytes, thirdPage, bytes.size())))),
                 java::IOException);
    // Only the header
    EXPECT_THROW(delete decoder.decode(AudioCompressed(partOf(bytes, 0, thirdPage))), java::IOException);
}

TEST_F(VorbisDecoderTest, moreThanTwoChannelsAreAnError)
{
    VorbisAudioDecoder decoder;
    const AudioCompressed audio(encode(3, 44100, 7));
    EXPECT_THROW(delete audio.decompress(decoder), java::IOException);
}
