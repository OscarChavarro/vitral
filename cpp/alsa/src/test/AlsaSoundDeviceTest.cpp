#include <gtest/gtest.h>

#include "java/lang/System.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/NativeSoundDevice.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"
#include "vsdk/toolkit/media/sound/StreamedPcmSoundOutput.h"
#include "vsdk/toolkit/media/sound/alsa/AlsaSoundDevice.h"

/**
The player of `base` on the device `null` of ALSA, which takes the samples
without a sound card and plays nothing: it is in every installation.
*/
class AlsaSoundDeviceTest : public ::testing::Test
{
  protected:
    static PcmSound silenceOf(int milliseconds)
    {
        java::ArrayList<unsigned char> bytes;
        for (int i = 0; i < 11 * milliseconds; i++)
        {
            bytes.add(128);
        }
        return PcmSound(11000, 1, 8, bytes);
    }
};

TEST_F(AlsaSoundDeviceTest, playsASoundToItsEndAtTheSpeedOfTheClock)
{
    const PcmSound sound = silenceOf(200);
    AlsaSoundDevice device("null");
    StreamedPcmSoundOutput output(sound, device);
    PcmSoundPlayer player(sound, output);

    const long long start = java::System::nanoTime();
    ASSERT_TRUE(player.play());
    EXPECT_EQ(11000, device.getSampleRate());
    EXPECT_EQ(1, device.getChannels());
    EXPECT_EQ(+PcmSoundPlayer::PLAYING, player.getState());
    for (int i = 0; i < 10000 && player.getState() == PcmSoundPlayer::PLAYING; i++)
    {
        java::Thread::sleep(1);
    }
    const double elapsed = static_cast<double>(java::System::nanoTime() - start) / 1.0e9;

    EXPECT_EQ(+PcmSoundPlayer::STOPPED, player.getState());
    EXPECT_GE(elapsed, 0.19);
    EXPECT_FALSE(device.isOpen());
}

/**
The device that writes the samples in a file takes them without waiting
*/
TEST_F(AlsaSoundDeviceTest, writesAFileAtTheSpeedOfTheClock)
{
    const PcmSound sound = silenceOf(5000);
    AlsaSoundDevice device("file:FILE=/dev/null,FORMAT=raw");
    StreamedPcmSoundOutput output(sound, device);
    PcmSoundPlayer player(sound, output);

    const long long start = java::System::nanoTime();
    ASSERT_TRUE(player.play());
    java::Thread::sleep(200);
    const double position = player.getPosition();
    const double elapsed = static_cast<double>(java::System::nanoTime() - start) / 1.0e9;

    EXPECT_LE(position, elapsed + 0.02);
    player.dispose();
}

TEST_F(AlsaSoundDeviceTest, pausesAndGoesOnOpeningTheDeviceAgain)
{
    const PcmSound sound = silenceOf(10000);
    AlsaSoundDevice device("null");
    StreamedPcmSoundOutput output(sound, device);
    PcmSoundPlayer player(sound, output);

    ASSERT_TRUE(player.play());
    player.seek(5.0);
    EXPECT_GE(player.getPosition(), 5.0);
    player.pause();
    EXPECT_FALSE(device.isOpen());
    const double paused = player.getPosition();
    ASSERT_TRUE(player.play());
    EXPECT_GE(player.getPosition(), paused);
    EXPECT_TRUE(device.isOpen());
    player.dispose();
    EXPECT_FALSE(device.isOpen());
}

TEST_F(AlsaSoundDeviceTest, doesNotPlayWithoutADevice)
{
    const PcmSound sound = silenceOf(100);
    AlsaSoundDevice device("vitralDeviceThatDoesNotExist");
    StreamedPcmSoundOutput output(sound, device);
    PcmSoundPlayer player(sound, output);

    EXPECT_FALSE(player.play());
    EXPECT_EQ(+PcmSoundPlayer::STOPPED, player.getState());
}

TEST_F(AlsaSoundDeviceTest, isTheDeviceOfThePlatform)
{
    SoundDevice *device = NativeSoundDevice::create();

    EXPECT_NE(nullptr, dynamic_cast<AlsaSoundDevice *>(device));
    EXPECT_FALSE(device->isOpen());
    delete device;
}
