#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/media/sound/PcmSoundConverter.h"
#include "vsdk/toolkit/media/sound/SoundTestBytes.h"

static void expectConverted(const PcmSound &sound, long rate, long channels, const int *expected, int count)
{
    const PcmSound *converted = PcmSoundConverter::convert(sound, rate, channels);
    int i;

    EXPECT_EQ(converted->getSampleRate(), rate);
    EXPECT_EQ(converted->getChannels(), channels);
    EXPECT_EQ(converted->getBitsPerSample(), 16);
    EXPECT_EQ(converted->getFrameCount() * channels, count);
    for (i = 0; i < count; i++)
    {
        EXPECT_EQ((long)(converted->getSample(i / channels, i % channels) * 32768.0), expected[i]);
    }
    delete converted;
}

TEST(PcmSoundConverterTest, interpolatesAMonoSoundInEveryChannel)
{
    const unsigned char bytes[] = { 128, 130, 126 };
    const int faster[] = { 0, 0, 256, 256, 512, 512, 0, 0, -512, -512, -512, -512 };
    const int same[] = { 0, 512, -512 };
    const PcmSound sound = SoundTestBytes::soundOf(100, 1, 8, bytes, 3);

    expectConverted(sound, 200, 2, faster, 12);
    expectConverted(sound, 100, 1, same, 3);
    expectConverted(sound, 50, 1, same, 1);
}

TEST(PcmSoundConverterTest, fitsTheChannels)
{
    const unsigned char bytes[] = { 130, 134 };
    const int mean[] = { 1024 };
    const int each[] = { 512, 1536, 0 };
    const PcmSound sound = SoundTestBytes::soundOf(100, 2, 8, bytes, 2);

    expectConverted(sound, 100, 1, mean, 1);
    expectConverted(sound, 100, 2, each, 2);
    expectConverted(sound, 100, 3, each, 3);
}

TEST(PcmSoundConverterTest, isSilentAfterTheEnd)
{
    const unsigned char bytes[] = { 255 };
    const PcmSound sound = SoundTestBytes::soundOf(100, 1, 8, bytes, 1);

    EXPECT_EQ(PcmSoundConverter::sampleAt(sound, 0.5, 0, 1), 127 * 256);
    EXPECT_EQ(PcmSoundConverter::sampleAt(sound, 1.0, 0, 1), 0);
}

TEST(PcmSoundConverterTest, hasNoSamplesWithoutASampleRate)
{
    const unsigned char bytes[] = { 255, 0 };
    const int none[] = { 0 };

    expectConverted(SoundTestBytes::soundOf(0, 1, 8, bytes, 2), 100, 1, none, 0);
    expectConverted(SoundTestBytes::soundOf(100, 1, 8, bytes, 2), 0, 1, none, 0);
}

VITRAL_TEST_MAIN()
