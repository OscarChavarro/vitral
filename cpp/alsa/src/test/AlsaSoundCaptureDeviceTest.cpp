#include <gtest/gtest.h>

#include "java/lang/System.h"
#include "java/lang/Thread.h"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/media/sound/SoundSink.h"
#include "vsdk/toolkit/media/sound/SoundTimestamp.h"
#include "vsdk/toolkit/media/sound/alsa/AlsaSoundCaptureDevice.h"
#include "vsdk/toolkit/media/sound/alsa/AlsaSoundSystem.h"

/**
The capture on the device `null` of ALSA, which gives silence without a sound
card: it is in every installation.
*/
class AlsaSoundCaptureDeviceTest : public ::testing::Test
{
  protected:
    class CountingSink : public SoundSink
    {
      public:
        java::AtomicLong frames;
        java::AtomicLong errors;

        void take(const short *samplesRef, int count, long long firstFrame, const SoundTimestamp &captured) override
        {
            const bool isRight = firstFrame == frames.get() && samplesRef[0] == 0 &&
                                 captured.getNanoTime() <= java::System::nanoTime();
            errors.addAndGet(isRight ? 0 : 1);
            frames.addAndGet(count);
        }
    };
};

TEST_F(AlsaSoundCaptureDeviceTest, givesTheFramesInOrder)
{
    CountingSink sink;
    AlsaSoundCaptureDevice device("null");
    ASSERT_TRUE(device.open(16000, 1, 160, &sink));
    EXPECT_EQ(16000, device.getSampleRate());
    EXPECT_EQ(1, device.getChannels());
    for (int i = 0; i < 2000 && sink.frames.get() < 1600; i++)
    {
        java::Thread::sleep(1);
    }
    device.close();
    EXPECT_FALSE(device.isOpen());
    EXPECT_GE(sink.frames.get(), 1600);
    EXPECT_EQ(0, sink.errors.get());
    EXPECT_EQ(0, device.getLostFrameCount());
}

TEST_F(AlsaSoundCaptureDeviceTest, aDeviceThatDoesNotExistDoesNotOpen)
{
    CountingSink sink;
    AlsaSoundCaptureDevice device("hw:CARD=NoSuchCard,DEV=0");
    EXPECT_FALSE(device.open(16000, 1, 160, &sink));
    EXPECT_FALSE(device.isOpen());
}

TEST_F(AlsaSoundCaptureDeviceTest, theSystemListsTheDefaultDevices)
{
    AlsaSoundSystem system;
    EXPECT_STREQ("alsa", system.getName().c_str());
    ASSERT_GE(system.getOutputs().size(), 1);
    EXPECT_STREQ("default", system.getOutputs().get(0).getId().c_str());
    EXPECT_STREQ("default", system.getInputs().get(0).getId().c_str());
}
