#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/media/sound/SoundTestBytes.h"

static void expectSamples(const PcmSound &sound, const double *expected, int count)
{
    const ArrayList<float> samples = sound.getChannelSamples(0);
    int i;

    EXPECT_EQ(samples.size(), count);
    for (i = 0; i < count; i++)
    {
        EXPECT_EQ((double)samples.get(i), expected[i]);
    }
}

static void expectBytes(const PcmSound &sound, const unsigned char *expected, int count)
{
    int i;

    EXPECT_EQ(sound.getData().size(), count);
    for (i = 0; i < count; i++)
    {
        EXPECT_EQ((int)sound.getData().get(i), (int)expected[i]);
    }
}

TEST(PcmSoundTest, givesTheSamplesFromMinusOneToOneWhateverTheirBits)
{
    const unsigned char bits8[] = { 0, 128, 192 };
    const unsigned char bits16[] = { 0, 0x80, 0, 0, 0, 0x40 };
    const unsigned char bits24[] = { 0, 0, 0x80, 0, 0, 0x40 };
    const unsigned char bits32[] = { 0, 0, 0, 0x80, 0, 0, 0, 0x40 };
    const double three[] = { -1.0, 0.0, 0.5 };
    const double two[] = { -1.0, 0.5 };

    expectSamples(SoundTestBytes::soundOf(8000, 1, 8, bits8, 3), three, 3);
    expectSamples(SoundTestBytes::soundOf(8000, 1, 16, bits16, 6), three, 3);
    expectSamples(SoundTestBytes::soundOf(8000, 1, 24, bits24, 6), two, 2);
    expectSamples(SoundTestBytes::soundOf(8000, 1, 32, bits32, 8), two, 2);
}

TEST(PcmSoundTest, measuresItsFrames)
{
    const unsigned char bytes[] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    const PcmSound sound = SoundTestBytes::soundOf(4, 2, 16, bytes, 8);

    EXPECT_EQ(sound.getFrameSize(), 4);
    EXPECT_EQ(sound.getFrameCount(), 2);
    EXPECT_DOUBLE_EQ(sound.getDuration(), 0.5);
    EXPECT_STREQ(sound.describeFormat().c_str(), "4 Hz, 16 bits, stereo");
    EXPECT_DOUBLE_EQ(SoundTestBytes::soundOf(0, 1, 8, bytes, 2).getDuration(), 0.0);
}

TEST(PcmSoundTest, joinsMonoSoundsAsTheTracksOfOneAndGivesThemBack)
{
    const unsigned char longer[] = { 10, 20, 30 };
    const unsigned char shorter[] = { 40 };
    const unsigned char both[] = { 10, 40, 20, 128, 30, 128 };
    const unsigned char second[] = { 40, 128, 128 };
    const PcmSound first = SoundTestBytes::soundOf(8000, 1, 8, longer, 3);
    const PcmSound other = SoundTestBytes::soundOf(8000, 1, 8, shorter, 1);
    ArrayList<const PcmSound *> tracks;
    tracks.add(&first);
    tracks.add(&other);

    const PcmSound *joined = PcmSound::ofChannels(tracks);
    const PcmSound *left = joined->extractChannel(0);
    const PcmSound *right = joined->extractChannel(1);

    EXPECT_EQ(joined->getChannels(), 2);
    expectBytes(*joined, both, 6);
    expectBytes(*left, longer, 3);
    expectBytes(*right, second, 3);
    delete joined;
    delete left;
    delete right;
}

TEST(PcmSoundTest, doesNotJoinSoundsOfDifferentFormats)
{
    const unsigned char bytes[] = { 10 };
    const PcmSound slow = SoundTestBytes::soundOf(8000, 1, 8, bytes, 1);
    const PcmSound fast = SoundTestBytes::soundOf(11025, 1, 8, bytes, 1);
    ArrayList<const PcmSound *> tracks;

    EXPECT_THROW(PcmSound::ofChannels(tracks), IllegalArgumentException);
    tracks.add(&slow);
    tracks.add(&fast);
    EXPECT_THROW(PcmSound::ofChannels(tracks), IllegalArgumentException);
}

TEST(PcmSoundTest, isMadeOfItsSamplesOf16Bits)
{
    const unsigned char bytes[] = { 1, 0, 0xFE, 0xFF };
    ArrayList<short> samples;
    samples.add(1);
    samples.add(-2);
    const PcmSound *sound = PcmSound::ofSamples(8000, 2, samples);

    EXPECT_EQ(sound->getSampleRate(), 8000);
    EXPECT_EQ(sound->getChannels(), 2);
    EXPECT_EQ(sound->getBitsPerSample(), 16);
    EXPECT_EQ(sound->getFrameCount(), 1);
    expectBytes(*sound, bytes, 4);
    delete sound;
}

VITRAL_TEST_MAIN()
