#include <gtest/gtest.h>

#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/NativeSoundDevice.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"
#include "vsdk/toolkit/media/sound/StreamedPcmSoundOutput.h"
#include "vsdk/toolkit/media/sound/coreaudio/CoreAudioSoundDevice.h"

/**
The player of `base` on the sound card of the Mac, with a silence.
*/
TEST(CoreAudioSoundDeviceTest, playsASoundToItsEnd)
{
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < 2200; i++)
    {
        bytes.add(128);
    }
    const PcmSound sound(11000, 1, 8, bytes);
    CoreAudioSoundDevice device;
    StreamedPcmSoundOutput output(sound, device);
    PcmSoundPlayer player(sound, output);

    if (!player.play())
    {
        GTEST_SKIP() << "no sound card";
    }
    for (int i = 0; i < 10000 && player.getState() == PcmSoundPlayer::PLAYING; i++)
    {
        java::Thread::sleep(1);
    }
    EXPECT_EQ(+PcmSoundPlayer::STOPPED, player.getState());
    EXPECT_FALSE(device.isOpen());
}

TEST(CoreAudioSoundDeviceTest, isTheDeviceOfThePlatform)
{
    SoundDevice *device = NativeSoundDevice::create();

    EXPECT_NE(nullptr, dynamic_cast<CoreAudioSoundDevice *>(device));
    EXPECT_FALSE(device->isOpen());
    delete device;
}
