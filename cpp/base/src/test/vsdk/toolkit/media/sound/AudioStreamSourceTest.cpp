#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "vsdk/toolkit/media/sound/AudioCompressed.h"
#include "vsdk/toolkit/media/sound/AudioStreamDecoder.h"
#include "vsdk/toolkit/media/sound/AudioStreamSource.h"
#include "vsdk/toolkit/media/sound/SoundTestBytes.h"

/**
A decoder where each byte is a sample, 100 times greater. The byte 255 is an
error, and from the byte 254 on the sound has another sample rate.
*/
class FakeAudioStreamDecoder : public AudioStreamDecoder
{
  private:
    int channels;
    int sampleRate;
    java::ArrayList<unsigned char> bytes;
    long int next;
    bool &isDeleted;

  public:
    FakeAudioStreamDecoder(int inChannels, bool &inIsDeleted)
        : channels(inChannels), sampleRate(8000), next(0), isDeleted(inIsDeleted)
    {
    }

    ~FakeAudioStreamDecoder() override
    {
        isDeleted = true;
    }

    void feed(const unsigned char *bytesRef, int count) override
    {
        for (int i = 0; i < count; i++)
        {
            bytes.add(bytesRef[i]);
        }
    }

    int read(short *samplesRef, int maximumFrames) override
    {
        int count = 0;
        while (count < maximumFrames && next + channels <= bytes.size())
        {
            if (bytes.get(next) >= 254)
            {
                if (count > 0)
                {
                    return count;
                }
                if (bytes.get(next) == 255)
                {
                    throw java::IOException("Wrong");
                }
                sampleRate = 11025;
            }
            for (int i = 0; i < channels; i++)
            {
                samplesRef[count * channels + i] = static_cast<short>(100 * bytes.get(next));
                next++;
            }
            count++;
        }
        return count;
    }

    int getSampleRate() const override
    {
        return next > 0 ? sampleRate : 0;
    }

    int getChannels() const override
    {
        return next > 0 ? channels : 0;
    }

    void reset() override
    {
        bytes.clear();
        next = 0;
    }
};

class AudioStreamSourceTest : public ::testing::Test
{
  protected:
    bool isDeleted = false;

    /// OWN (return): new object; the caller deletes it.
    AudioStreamSource *sourceOf(int channels, const java::ArrayList<unsigned char> &bytes)
    {
        return new AudioStreamSource(new FakeAudioStreamDecoder(channels, isDeleted), new AudioCompressed(bytes));
    }

    /// The next frames of a source, of both sides
    static java::ArrayList<short> hear(AudioStreamSource &source, int frames)
    {
        java::ArrayList<short> samples;
        for (int i = 0; i < 2 * frames; i++)
        {
            samples.add(77);
        }
        source.fill(&samples.get(0), frames);
        return samples;
    }

    static void expectSamples(std::initializer_list<int> expected, const java::ArrayList<short> &samples)
    {
        ASSERT_EQ(static_cast<long int>(expected.size()), samples.size());
        long int i = 0;
        for (int value : expected)
        {
            EXPECT_EQ(value, samples.get(i)) << "sample " << i;
            i++;
        }
    }
};

TEST_F(AudioStreamSourceTest, waitsForItsStartAndEndsInSilence)
{
    AudioStreamSource *source = sourceOf(2, SoundTestBytes::of({1, 2, 3, 4}));
    EXPECT_EQ(8000, source->getSampleRate());
    EXPECT_FALSE(source->isPlaying());
    expectSamples({0, 0}, hear(*source, 1));

    source->start();
    EXPECT_TRUE(source->isPlaying());
    expectSamples({100, 200, 300, 400, 0, 0}, hear(*source, 3));
    EXPECT_FALSE(source->isPlaying());
    delete source;
    EXPECT_TRUE(isDeleted);
}

TEST_F(AudioStreamSourceTest, aMonoSoundIsHeardAtBothSides)
{
    AudioStreamSource *source = sourceOf(1, SoundTestBytes::of({1, 2, 3}));
    source->start();
    expectSamples({100, 100, 200, 200, 300, 300}, hear(*source, 3));
    delete source;
}

/// Longer than a block and than the bytes that the decoder takes at once
TEST_F(AudioStreamSourceTest, givesEverySampleOfALongSoundInAnyParts)
{
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < 20000; i++)
    {
        bytes.add(static_cast<unsigned char>(i % 251));
    }
    AudioStreamSource *source = sourceOf(1, bytes);
    source->start();
    int frame = 0;
    for (int size = 1; frame < bytes.size(); size = size * 3 % 1999 + 1)
    {
        const java::ArrayList<short> samples = hear(*source, size);
        for (int i = 0; i < size; i++)
        {
            const int expected = frame < bytes.size() ? 100 * bytes.get(frame) : 0;
            ASSERT_EQ(expected, samples.get(2 * i)) << "frame " << frame;
            ASSERT_EQ(expected, samples.get(2 * i + 1)) << "frame " << frame;
            frame++;
        }
    }
    delete source;
}

TEST_F(AudioStreamSourceTest, aDeviceOfAnotherRateHearsTheSameTime)
{
    AudioStreamSource *source = sourceOf(1, SoundTestBytes::of({10, 20, 30}));
    source->setDeviceRate(16000);
    source->start();
    expectSamples({0, 0, 500, 500, 1000, 1000, 1500, 1500, 2000, 2000, 2500, 2500, 0, 0}, hear(*source, 7));
    delete source;

    source = sourceOf(1, SoundTestBytes::of({10, 20, 30, 40}));
    source->setDeviceRate(4000);
    source->start();
    expectSamples({0, 0, 2000, 2000, 0, 0}, hear(*source, 3));
    delete source;
}

TEST_F(AudioStreamSourceTest, aPausedSoundWaitsAndAMutedOneGoesOn)
{
    AudioStreamSource *source = sourceOf(1, SoundTestBytes::of({1, 2, 3}));
    source->start();
    expectSamples({100, 100}, hear(*source, 1));
    source->setPaused(true);
    expectSamples({0, 0}, hear(*source, 1));
    EXPECT_TRUE(source->isPlaying());
    source->setPaused(false);
    source->setMuted(true);
    expectSamples({0, 0}, hear(*source, 1));
    source->setMuted(false);
    expectSamples({300, 300}, hear(*source, 1));
    delete source;
}

TEST_F(AudioStreamSourceTest, wrongBytesAreSilence)
{
    AudioStreamSource *source = sourceOf(1, SoundTestBytes::of({255, 1}));
    EXPECT_EQ(0, source->getSampleRate());
    source->start();
    EXPECT_FALSE(source->isPlaying());
    expectSamples({0, 0}, hear(*source, 1));
    delete source;

    source = sourceOf(1, SoundTestBytes::zeros(0));
    EXPECT_EQ(0, source->getSampleRate());
    delete source;

    source = sourceOf(1, SoundTestBytes::of({1, 255, 2}));
    source->start();
    expectSamples({100, 100, 0, 0, 0, 0}, hear(*source, 3));
    delete source;
}

TEST_F(AudioStreamSourceTest, endsWhereTheFormatChanges)
{
    AudioStreamSource *source = sourceOf(1, SoundTestBytes::of({1, 254, 2}));
    source->start();
    expectSamples({100, 100, 0, 0}, hear(*source, 2));
    EXPECT_FALSE(source->isPlaying());
    delete source;
}
