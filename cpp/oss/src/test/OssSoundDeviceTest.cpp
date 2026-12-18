#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/NativeSoundDevice.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"
#include "vsdk/toolkit/media/sound/StreamedPcmSoundOutput.h"
#include "vsdk/toolkit/media/sound/oss/OssSoundDevice.h"

/**
What can be checked without a `/dev/dsp`, which Linux does not have today: the
device is played in the minimalistic kernel (`playsound`)
*/
class OssSoundDeviceTest : public ::testing::Test
{
  protected:
    static int stateAfterPlaying(const java::String &deviceName)
    {
        java::ArrayList<unsigned char> bytes;
        for (int i = 0; i < 1100; i++)
        {
            bytes.add(128);
        }
        const PcmSound sound(11000, 1, 8, bytes);
        OssSoundDevice device(deviceName);
        StreamedPcmSoundOutput output(sound, device);
        PcmSoundPlayer player(sound, output);
        EXPECT_FALSE(player.play());
        EXPECT_FALSE(device.isOpen());
        return player.getState();
    }
};

TEST_F(OssSoundDeviceTest, doesNotPlayWithoutADevice)
{
    EXPECT_EQ(+PcmSoundPlayer::STOPPED, stateAfterPlaying("/dev/vitralDeviceThatDoesNotExist"));
}

TEST_F(OssSoundDeviceTest, doesNotPlayOnAFileThatIsNotASoundCard)
{
    EXPECT_EQ(+PcmSoundPlayer::STOPPED, stateAfterPlaying("/dev/null"));
}

TEST_F(OssSoundDeviceTest, isADeviceOfThePlatform)
{
    SoundDevice *device = NativeSoundDevice::create();

    EXPECT_NE(nullptr, dynamic_cast<OssSoundDevice *>(device));
    EXPECT_FALSE(device->isOpen());
    delete device;
}
