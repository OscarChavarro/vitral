#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundMixer.h"
#include "vsdk/toolkit/media/sound/SoundTestBytes.h"

static const long RATE = 44100L;

/// What happened to a device, which its mixer deletes
struct DeviceLog
{
    int opens;
    int closes;
    long sampleRate;
    int channels;
    int framesPerPeriod;
    BOOLEAN deleted;
};

static void clearLog(DeviceLog *log)
{
    log->opens = 0;
    log->closes = 0;
    log->sampleRate = 0;
    log->channels = 0;
    log->framesPerPeriod = 0;
    log->deleted = FALSE;
}

/// A device that only remembers what it is asked: the tests call fill
class QuietDevice : public SoundDevice
{
  private:
    DeviceLog *log;
    BOOLEAN present;
    int channels;

  public:
    QuietDevice(DeviceLog *inLog, BOOLEAN inPresent, int inChannels)
        : log(inLog), present(inPresent), channels(inChannels)
    {
    }

    ~QuietDevice()
    {
        log->deleted = TRUE;
    }

    BOOLEAN open(long sampleRate, int inChannels, int framesPerPeriod, SoundSource *)
    {
        if (!present)
        {
            return FALSE;
        }
        log->opens++;
        log->sampleRate = sampleRate;
        log->channels = inChannels;
        log->framesPerPeriod = framesPerPeriod;
        return TRUE;
    }

    void close()
    {
        log->closes++;
    }

    BOOLEAN isOpen() const
    {
        return log->opens > log->closes;
    }

    long getSampleRate() const
    {
        return log->sampleRate;
    }

    int getChannels() const
    {
        return channels;
    }

    int getFramesPerPeriod() const
    {
        return log->framesPerPeriod;
    }
};

/// The same value in every sample
class ConstantSource : public SoundSource
{
  private:
    short value;

  public:
    explicit ConstantSource(short inValue) : value(inValue)
    {
    }

    void fill(short *samples, int frames)
    {
        int i;
        for (i = 0; i < frames * 2; i++)
        {
            samples[i] = value;
        }
    }
};

static PcmSound *soundOf(long channels, const short *values, int count)
{
    ArrayList<short> samples;
    int i;
    for (i = 0; i < count; i++)
    {
        samples.add(values[i]);
    }
    return PcmSound::ofSamples(RATE, channels, samples);
}

/// What the next frames of the device are; it had other samples before
static void expectNext(SoundMixer &mixer, int channels, const int *expected, int count)
{
    short samples[16];
    int i;
    for (i = 0; i < count; i++)
    {
        samples[i] = 1234;
    }
    mixer.fill(samples, count / channels);
    for (i = 0; i < count; i++)
    {
        EXPECT_EQ(samples[i], expected[i]);
    }
}

static const short TENS[] = { 10000, 10000, 10000, 10000, -10000, -10000 };
static const int FOUR_ZEROS[] = { 0, 0, 0, 0 };

/**
The values that SDL_mixer 2.0.4 gives: the panning multiplies in floating
point and truncates
*/
TEST(SoundMixerTest, pansAChannelAsSdlMixer)
{
    const int first[] = { 3921, 7843 };
    const int next[] = { 9960, 10000, -9960, -10000 };
    DeviceLog log;
    clearLog(&log);
    const PcmSound *tens = soundOf(2, TENS, 6);
    SoundMixer mixer(new QuietDevice(&log, TRUE, 2));
    EXPECT_TRUE(mixer.open(RATE, 1024));

    mixer.playChannel(0, *tens);
    mixer.setPanning(0, 100, 200);
    expectNext(mixer, 2, first, 2);
    mixer.setPanning(0, 254, 255);
    expectNext(mixer, 2, next, 4);
    EXPECT_FALSE(mixer.isPlaying(0));
    delete tens;
}

TEST(SoundMixerTest, forgetsThePanningOfAChannelThatStops)
{
    const int full[] = { 10000, 10000 };
    DeviceLog log;
    clearLog(&log);
    const PcmSound *tens = soundOf(2, TENS, 4);
    SoundMixer mixer(new QuietDevice(&log, TRUE, 2));
    EXPECT_TRUE(mixer.open(RATE, 1024));

    mixer.playChannel(0, *tens);
    mixer.setPanning(0, 0, 0);
    mixer.playChannel(0, *tens);
    expectNext(mixer, 2, full, 2);
    mixer.setPanning(0, 0, 0);
    expectNext(mixer, 2, FOUR_ZEROS, 4);
    mixer.playChannel(0, *tens);
    expectNext(mixer, 2, full, 2);
    mixer.haltChannel(0);
    EXPECT_FALSE(mixer.isPlaying(0));
    expectNext(mixer, 2, FOUR_ZEROS, 2);
    delete tens;
}

TEST(SoundMixerTest, addsTheChannelsWithSaturation)
{
    const short values[] = { 30000, -30000 };
    const int expected[] = { 32767, -32768, 0, 0 };
    DeviceLog log;
    clearLog(&log);
    const PcmSound *loud = soundOf(2, values, 2);
    SoundMixer mixer(new QuietDevice(&log, TRUE, 2));
    EXPECT_TRUE(mixer.open(RATE, 1024));

    mixer.playChannel(0, *loud);
    mixer.playChannel(1, *loud);
    expectNext(mixer, 2, expected, 4);
    EXPECT_FALSE(mixer.isPlaying(0));
    EXPECT_FALSE(mixer.isPlaying(1));
    delete loud;
}

TEST(SoundMixerTest, playsAMonoSoundAtBothSides)
{
    const short values[] = { 100, -200 };
    const int expected[] = { 100, 100, -200, -200, 0, 0 };
    DeviceLog log;
    clearLog(&log);
    const PcmSound *mono = soundOf(1, values, 2);
    SoundMixer mixer(new QuietDevice(&log, TRUE, 2));
    EXPECT_TRUE(mixer.open(RATE, 1024));

    mixer.playChannel(15, *mono);
    expectNext(mixer, 2, expected, 6);
    delete mono;
}

TEST(SoundMixerTest, takesOnlySoundsOf16BitsOfOneOrTwoChannels)
{
    const unsigned char values[] = { 128, 255 };
    const PcmSound bytes = SoundTestBytes::soundOf(RATE, 1, 8, values, 2);
    DeviceLog log;
    clearLog(&log);
    const PcmSound *three = soundOf(3, TENS, 3);
    const PcmSound *empty = soundOf(2, TENS, 0);
    SoundMixer mixer(new QuietDevice(&log, TRUE, 2));

    EXPECT_THROW(mixer.playChannel(0, bytes), IllegalArgumentException);
    EXPECT_THROW(mixer.playChannel(0, *three), IllegalArgumentException);
    mixer.playChannel(0, *empty);
    EXPECT_FALSE(mixer.isPlaying(0));
    delete three;
    delete empty;
}

TEST(SoundMixerTest, mixesTheMusicTheChannelsAndTheEffectsUntilTheLastClose)
{
    const short values[] = { 10000, 10000, 10000, 10000, 10000, 10000 };
    const int all[] = { 10012, 10012, 12, 12 };
    const int saturated[] = { 32767, 32767 };
    DeviceLog log;
    clearLog(&log);
    const PcmSound *tens = soundOf(2, values, 6);
    ConstantSource music(5);
    ConstantSource effect(7);
    ConstantSource loud(32000);
    SoundMixer mixer(new QuietDevice(&log, TRUE, 2));
    EXPECT_TRUE(mixer.open(RATE, 1024));
    EXPECT_TRUE(mixer.open(22050L, 512));
    EXPECT_EQ(log.opens, 1);
    EXPECT_EQ(log.channels, 2);
    EXPECT_EQ(log.framesPerPeriod, 1024);
    EXPECT_EQ(mixer.getSampleRate(), RATE);

    mixer.setMusic(&music);
    mixer.addEffect(&effect);
    mixer.playChannel(3, *tens);
    expectNext(mixer, 2, all, 2);
    mixer.addEffect(&loud);
    expectNext(mixer, 2, saturated, 2);
    mixer.removeEffect(&loud);
    expectNext(mixer, 2, all, 4);

    mixer.close();
    EXPECT_TRUE(mixer.isOpen());
    EXPECT_EQ(log.closes, 0);
    mixer.close();
    EXPECT_FALSE(mixer.isOpen());
    EXPECT_EQ(mixer.getSampleRate(), 0);
    EXPECT_EQ(log.closes, 1);
    mixer.close();
    EXPECT_EQ(log.closes, 1);
    expectNext(mixer, 2, FOUR_ZEROS, 2);
    delete tens;
}

TEST(SoundMixerTest, fitsTheTwoSidesInTheChannelsOfTheDevice)
{
    const short values[] = { 100, 300, 100, 300 };
    const int mean[] = { 200, 200, 0 };
    const int first[] = { 100, 300, 0, 0, 100, 300, 0, 0 };
    DeviceLog log;
    DeviceLog surroundLog;
    clearLog(&log);
    clearLog(&surroundLog);
    const PcmSound *sides = soundOf(2, values, 4);
    SoundMixer mono(new QuietDevice(&log, TRUE, 1));
    SoundMixer surround(new QuietDevice(&surroundLog, TRUE, 4));

    EXPECT_TRUE(mono.open(RATE, 1024));
    mono.playChannel(0, *sides);
    expectNext(mono, 1, mean, 3);
    EXPECT_TRUE(surround.open(RATE, 1024));
    surround.playChannel(0, *sides);
    expectNext(surround, 4, first, 8);
    delete sides;
}

TEST(SoundMixerTest, ownsItsDevice)
{
    DeviceLog log;
    DeviceLog missingLog;
    clearLog(&log);
    clearLog(&missingLog);
    SoundMixer *mixer = new SoundMixer(new QuietDevice(&log, TRUE, 2));
    EXPECT_FALSE(mixer->isOpen());
    EXPECT_TRUE(mixer->isLive());
    delete mixer;
    EXPECT_TRUE(log.deleted);

    SoundMixer missing(new QuietDevice(&missingLog, FALSE, 2));
    EXPECT_FALSE(missing.open(RATE, 1024));
    EXPECT_FALSE(missing.isOpen());
}

TEST(SoundMixerTest, givesThePeriodsAndTheVolumes)
{
    short samples[3];
    samples[0] = 100;
    samples[1] = -101;
    samples[2] = 32767;

    EXPECT_EQ(SoundMixer::framesOfPeriod(44100L, 28), 1024);
    EXPECT_EQ(SoundMixer::framesOfPeriod(44100L, 70), 2048);
    EXPECT_EQ(SoundMixer::framesOfPeriod(44100L, 100), 4096);
    EXPECT_EQ(SoundMixer::framesOfPeriod(1024, 1000), 1024);
    EXPECT_EQ(SoundMixer::framesOfPeriod(8000, 0), 1);

    SoundMixer::scale(samples, 3, SoundMixer::MAX_VOLUME);
    EXPECT_EQ(samples[2], 32767);
    SoundMixer::scale(samples, 3, 64);
    EXPECT_EQ(samples[0], 50);
    EXPECT_EQ(samples[1], -50);
    EXPECT_EQ(samples[2], 16383);
    SoundMixer::silence(samples, 2);
    EXPECT_EQ(samples[1], 0);
    EXPECT_EQ(samples[2], 16383);
}

VITRAL_TEST_MAIN()
