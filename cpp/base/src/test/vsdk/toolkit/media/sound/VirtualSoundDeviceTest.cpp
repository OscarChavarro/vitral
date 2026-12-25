#include <gtest/gtest.h>

#include "vsdk/toolkit/media/music/FakeSoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundMixer.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"
#include "vsdk/toolkit/media/sound/VirtualSoundDevice.h"

/**
The tests of VirtualSoundDevice, heard in a mixer over a device that the test
asks for samples.
*/
class VirtualSoundDeviceTest : public ::testing::Test
{
  protected:
    static const int RATE = 44100;
    static const int PERIOD = 1024;

    /**
    The same value in every sample
    */
    class ConstantSource : public SoundSource
    {
      private:
        short value;

      public:
        explicit ConstantSource(short inValue) : value(inValue)
        {
        }

        void fill(short *samples, int frames) override
        {
            for (int i = 0; i < 2 * frames; i++)
            {
                samples[i] = value;
            }
        }
    };

    /**
    The next sample of both sides of the mixer, which have to be the same
    */
    static int heardOf(SoundMixer &mixer)
    {
        short samples[2] = { 1234, 4321 };
        mixer.fill(samples, 1);
        EXPECT_EQ(samples[0], samples[1]);
        return samples[0];
    }
};

TEST_F(VirtualSoundDeviceTest, isHeardInTheMixerWithItsVolumeUntilItCloses)
{
    // Arrange
    SoundMixer mixer(new FakeSoundDevice(true));
    ASSERT_TRUE(mixer.open(RATE, PERIOD));
    ConstantSource music(100);
    ConstantSource effect(1000);
    mixer.setMusic(&music);
    VirtualSoundDevice device(mixer);

    // Action
    const bool opened = device.open(22050, SoundMixer::STEREO, 64, &effect);
    const int whole = heardOf(mixer);
    device.setVolume(SoundMixer::MAX_VOLUME / 2);
    const int half = heardOf(mixer);
    device.close();
    const int closed = heardOf(mixer);

    // Assert: the volume is only the one of the device
    EXPECT_TRUE(opened);
    EXPECT_EQ(1100, whole);
    EXPECT_EQ(600, half);
    EXPECT_EQ(100, closed);
    EXPECT_FALSE(device.isOpen());
}

TEST_F(VirtualSoundDeviceTest, hasTheFormatOfTheMixer)
{
    // Arrange
    SoundMixer mixer(new FakeSoundDevice(true));
    ASSERT_TRUE(mixer.open(RATE, PERIOD));
    ConstantSource source(1);
    VirtualSoundDevice device(mixer);

    // Action
    device.open(22050, SoundMixer::STEREO, 64, &source);

    // Assert
    EXPECT_TRUE(device.isOpen());
    EXPECT_TRUE(device.isLive());
    EXPECT_EQ(mixer.getSampleRate(), device.getSampleRate());
    EXPECT_EQ(mixer.getFramesPerPeriod(), device.getFramesPerPeriod());
    EXPECT_EQ(2, device.getChannels());
}

TEST_F(VirtualSoundDeviceTest, doesNotOpenOverAClosedMixerNorWithOtherChannels)
{
    // Arrange
    SoundMixer closed(new FakeSoundDevice(true));
    SoundMixer mixer(new FakeSoundDevice(true));
    ASSERT_TRUE(mixer.open(RATE, PERIOD));
    ConstantSource source(1);
    VirtualSoundDevice overClosed(closed);
    VirtualSoundDevice mono(mixer);

    // Action and assert
    EXPECT_FALSE(overClosed.open(RATE, SoundMixer::STEREO, PERIOD, &source));
    EXPECT_FALSE(overClosed.isOpen());
    EXPECT_FALSE(mono.open(RATE, 1, PERIOD, &source));
    EXPECT_FALSE(mono.isOpen());
    EXPECT_EQ(0, heardOf(mixer));
}

TEST_F(VirtualSoundDeviceTest, changesItsSourceWhenItOpensAgain)
{
    // Arrange
    SoundMixer mixer(new FakeSoundDevice(true));
    ASSERT_TRUE(mixer.open(RATE, PERIOD));
    ConstantSource first(10);
    ConstantSource second(20);
    VirtualSoundDevice device(mixer);
    device.open(RATE, SoundMixer::STEREO, PERIOD, &first);

    // Action
    device.open(RATE, SoundMixer::STEREO, PERIOD, &second);

    // Assert
    EXPECT_EQ(20, heardOf(mixer));
}
