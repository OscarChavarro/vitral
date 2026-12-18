#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/media/sound/PcSpeakerSoundSynthesizer.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"

/// A sample rate at which the tone 1 (175 Hz) changes its sign every 20 samples
static const long RATE = 7000;

/// The sound of some tones, owned by the caller
static PcmSound *play(const unsigned char *tones, int count, long rate)
{
    ArrayList<unsigned char> bytes;
    int i;

    for (i = 0; i < count; i++)
    {
        bytes.add(tones[i]);
    }
    return PcSpeakerSoundSynthesizer::toPcmSound(PcSpeakerSound(bytes), rate);
}

/// The signed sample of 16 bits of a frame
static long sampleAt(const PcmSound *sound, long frame)
{
    const long value = sound->getData().get(2 * frame) + 256L * sound->getData().get(2 * frame + 1);
    return value < 32768L ? value : value - 65536L;
}

TEST(PcSpeakerSoundSynthesizerTest, givesTheFrequenciesOfTheTableOfDmx)
{
    // Action and assert: the timer over the divisor, rounded down; 0 for the silence and out of the table
    EXPECT_EQ(128, PcSpeakerSoundSynthesizer::getToneCount());
    EXPECT_EQ(0, PcSpeakerSoundSynthesizer::frequencyOf(0));
    EXPECT_EQ(175, PcSpeakerSoundSynthesizer::frequencyOf(1));
    EXPECT_EQ(6665, PcSpeakerSoundSynthesizer::frequencyOf(127));
    EXPECT_EQ(0, PcSpeakerSoundSynthesizer::frequencyOf(128));
    EXPECT_EQ(0, PcSpeakerSoundSynthesizer::frequencyOf(255));
}

TEST(PcSpeakerSoundSynthesizerTest, roundsTheDurationOfATone)
{
    // Action and assert: 1000 / 140 is 7 milliseconds, and then the samples are rounded down
    EXPECT_EQ(7, PcSpeakerSoundSynthesizer::TONE_MILLISECONDS);
    EXPECT_EQ(77, PcSpeakerSoundSynthesizer::samplesPerTone(11025));
    EXPECT_EQ(308, PcSpeakerSoundSynthesizer::samplesPerTone(44100L));
    EXPECT_EQ(49, PcSpeakerSoundSynthesizer::samplesPerTone(RATE));
}

TEST(PcSpeakerSoundSynthesizerTest, playsTheSilence)
{
    const unsigned char tones[] = { 0, 0, 200 };
    long i;

    // Action
    PcmSound *pcm = play(tones, 3, 11025);

    // Assert: mono, 16 bits, 77 samples per tone, all of them 0
    EXPECT_EQ(11025, pcm->getSampleRate());
    EXPECT_EQ(1, pcm->getChannels());
    EXPECT_EQ(16, pcm->getBitsPerSample());
    EXPECT_EQ(3 * 77, pcm->getFrameCount());
    for (i = 0; i < pcm->getFrameCount(); i++)
    {
        EXPECT_EQ(0, sampleAt(pcm, i));
    }
    delete pcm;
}

TEST(PcSpeakerSoundSynthesizerTest, playsTheSquareWaveOfATone)
{
    const unsigned char tones[] = { 1 };
    long i;

    // Action
    PcmSound *pcm = play(tones, 1, RATE);

    // Assert: 20 samples up, 20 down, and up again, as little endian bytes
    EXPECT_EQ(49, pcm->getFrameCount());
    for (i = 0; i < 49; i++)
    {
        EXPECT_EQ((i / 20) % 2 == 0 ? 0x2000L : -0x2000L, sampleAt(pcm, i));
    }
    EXPECT_EQ(0x00, pcm->getData().get(0));
    EXPECT_EQ(0x20, pcm->getData().get(1));
    EXPECT_EQ(0x00, pcm->getData().get(40));
    EXPECT_EQ(0xE0, pcm->getData().get(41));
    delete pcm;
}

TEST(PcSpeakerSoundSynthesizerTest, resetsThePhaseWhenTheFrequencyChanges)
{
    const unsigned char twice[] = { 1, 1 };
    const unsigned char withSilence[] = { 1, 0, 1 };

    // Action: the same tone twice, and with a silence between them
    PcmSound *repeated = play(twice, 2, RATE);
    PcmSound *separated = play(withSilence, 3, RATE);

    // Assert: the repeated tone goes on with its wave (the sample 60 is down), the separated one starts again
    EXPECT_EQ(-0x2000L, sampleAt(repeated, 60));
    EXPECT_EQ(0, sampleAt(separated, 60));
    EXPECT_EQ(0x2000L, sampleAt(separated, 98 + 11));
    EXPECT_EQ(-0x2000L, sampleAt(separated, 98 + 20));
    delete repeated;
    delete separated;
}

TEST(PcSpeakerSoundSynthesizerTest, givesASampleOfTheSquareWave)
{
    EXPECT_EQ(0x2000, PcSpeakerSoundSynthesizer::squareWaveAt(0.0, 175, RATE));
    EXPECT_EQ(0x2000, PcSpeakerSoundSynthesizer::squareWaveAt(19.0, 175, RATE));
    EXPECT_EQ(-0x2000, PcSpeakerSoundSynthesizer::squareWaveAt(20.0, 175, RATE));
    EXPECT_EQ(0x2000, PcSpeakerSoundSynthesizer::squareWaveAt(40.0, 175, RATE));
    EXPECT_EQ(0, PcSpeakerSoundSynthesizer::squareWaveAt(20.0, 0, RATE));
    // More than 32 bits while it is counted
    EXPECT_EQ(0x2000, PcSpeakerSoundSynthesizer::squareWaveAt(4000000000.0, 175, RATE));
}

VITRAL_TEST_MAIN()
