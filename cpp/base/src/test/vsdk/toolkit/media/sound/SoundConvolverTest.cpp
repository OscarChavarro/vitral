#include <gtest/gtest.h>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/ImpulseResponse.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/SoundConvolver.h"
#include "vsdk/toolkit/media/sound/SoundResampler.h"

/**
The impulse responses, their convolution with a sound, and the resampler
*/
class SoundConvolverTest : public ::testing::Test
{
  protected:
    static PcmSound soundOf(int sampleRate, int channels, const java::ArrayList<short> &samples)
    {
        PcmSound *sound = PcmSound::ofSamples(sampleRate, channels, samples);
        const PcmSound result(*sound);
        delete sound;
        return result;
    }

    /**
    A sine of some cycles per frame under a Gaussian of a width in frames
    */
    static double burstAt(double frame, double width, double cycles)
    {
        return java::Math::exp(-frame * frame / (2.0 * width * width)) *
               java::Math::cos(2.0 * java::Math::PI * cycles * frame);
    }
};

TEST_F(SoundConvolverTest, delaysOfWholeFramesAreExact)
{
    java::ArrayList<short> samples;
    samples.add(1000);
    samples.add(-2000);
    samples.add(4000);
    samples.add(8000);
    const PcmSound sound = soundOf(1000, 2, samples);
    ImpulseResponse response;
    response.addTap(0, 1.0);
    response.addTap(1000000LL, 0.5);
    response.addTap(5000000LL, -0.25);
    EXPECT_EQ(5000000LL, response.getLongestDelay());
    double peak = 0.0;
    const PcmSound *heard = SoundConvolver::convolve(sound, response, peak);
    const int left[] = {1000, 4500, 2000, 0, 0, -250, -1000, 0};
    const int right[] = {-2000, 7000, 4000, 0, 0, 500, -2000, 0};
    ASSERT_GE(heard->getFrameCount(), 8);
    for (int i = 0; i < 8; i++)
    {
        EXPECT_FLOAT_EQ(left[i] / 32768.0f, heard->getSample(i, 0)) << i;
        EXPECT_FLOAT_EQ(right[i] / 32768.0f, heard->getSample(i, 1)) << i;
    }
    EXPECT_NEAR(7000.0 / 32768.0, peak, 1.0e-6);
    delete heard;
}

TEST_F(SoundConvolverTest, delaysBetweenFramesMoveTheWave)
{
    java::ArrayList<short> samples;
    for (int i = 0; i < 200; i++)
    {
        samples.add(static_cast<short>(16000.0 * burstAt(i - 100, 12.0, 0.15)));
    }
    ImpulseResponse response;
    response.addTap(20350000LL, 1.0);
    double peak = 0.0;
    const PcmSound *heard = SoundConvolver::convolve(soundOf(1000, 1, samples), response, peak);
    for (int i = 60; i < 180; i++)
    {
        EXPECT_NEAR(16000.0 / 32768.0 * burstAt(i - 120.35, 12.0, 0.15), heard->getSample(i, 0), 2.0e-4) << i;
    }
    delete heard;
}

TEST_F(SoundConvolverTest, saturatesAndTellsThePeak)
{
    java::ArrayList<short> samples;
    samples.add(20000);
    ImpulseResponse response;
    response.addTap(0, 2.0);
    double peak = 0.0;
    const PcmSound *heard = SoundConvolver::convolve(soundOf(1000, 1, samples), response, peak);
    EXPECT_NEAR(40000.0 / 32768.0, peak, 1.0e-6);
    EXPECT_FLOAT_EQ(32767.0f / 32768.0f, heard->getSample(0, 0));
    delete heard;
    EXPECT_THROW(response.addTap(-1, 1.0), java::IllegalArgumentException);
}

TEST_F(SoundConvolverTest, theResamplerKeepsTheWave)
{
    java::ArrayList<float> samples;
    for (int i = 0; i < 900; i++)
    {
        samples.add(static_cast<float>(burstAt(i - 450, 40.0, 0.05)));
    }
    const java::ArrayList<float> fewer = SoundResampler::resample(samples, 48000.0, 16000.0);
    ASSERT_EQ(300, fewer.size());
    for (int i = 0; i < 300; i++)
    {
        EXPECT_NEAR(burstAt(3.0 * i - 450, 40.0, 0.05), fewer.get(i), 2.0e-3) << i;
    }
}
