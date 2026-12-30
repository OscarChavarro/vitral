#include <gtest/gtest.h>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "java/lang/Thread.h"
#include "vsdk/toolkit/media/sound/LoopbackSoundSystem.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/ScheduledSoundMixer.h"
#include "vsdk/toolkit/media/sound/SoundArrivalDetector.h"
#include "vsdk/toolkit/media/sound/SoundCaptureDevice.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundRecorder.h"

/**
The mixer that plays at chosen times and the recorder, over a loudspeaker and a
microphone without hardware at a known distance.
*/
class LoopbackSoundSystemTest : public ::testing::Test
{
  protected:
    static const long long DELAY = 30000000LL;
    static const int RATE = LoopbackSoundSystem::SAMPLE_RATE;

    static java::ArrayList<short> click()
    {
        java::ArrayList<short> samples;
        for (int i = 0; i < 400; i++)
        {
            const double place = (i - 200) / 20.0;
            samples.add(static_cast<short>(20000.0 * java::Math::exp(-place * place) * java::Math::sin(0.5 * i)));
        }
        return samples;
    }
};

TEST_F(LoopbackSoundSystemTest, aSoundIsRecordedAfterTheDelayOfTheRoom)
{
    LoopbackSoundSystem system(DELAY, 0.5);
    ScheduledSoundMixer mixer(system.createOutput("loopback"));
    SoundRecorder recorder(system.createInput("loopback"));
    ASSERT_TRUE(mixer.open(RATE, 1, 256));
    ASSERT_TRUE(recorder.open(RATE, 1, 256, 3.0));
    const PcmSound *sound = PcmSound::ofSamples(RATE, 1, click());
    java::Thread::sleep(50);

    recorder.arm(0.1);
    const long long heard = java::System::nanoTime() + 100000000LL;
    const long long id = mixer.play(*sound, heard, 1.0);
    SoundTimestamp trigger;
    for (int i = 0; i < 2000 && !recorder.getTrigger(trigger); i++)
    {
        java::Thread::sleep(1);
    }
    ASSERT_TRUE(recorder.getTrigger(trigger));
    java::Thread::sleep(50);

    ScheduledSoundMixer::Playback playback;
    ASSERT_TRUE(mixer.getPlayback(id, playback));
    ASSERT_TRUE(playback.isStarted());
    EXPECT_EQ(0, playback.getLateFrames());
    const double frame = 1.0e9 / RATE;
    EXPECT_NEAR(0.0, static_cast<double>(mixer.getNanoTimeOf(playback.getFirstFrame()) - heard), frame);

    java::ArrayList<float> recording;
    const long long first = trigger.getFramePosition() - 1000;
    ASSERT_TRUE(recorder.copy(first, 2400, recording));
    const java::ArrayList<SoundArrivalDetector::Arrival> arrivals =
        SoundArrivalDetector::find(recording, sound->getChannelSamples(0), 1, 1);
    ASSERT_EQ(1, arrivals.size());
    const long long recorded = recorder.getNanoTimeOf(static_cast<double>(first) + arrivals.get(0).getFrame());
    EXPECT_NEAR(static_cast<double>(DELAY), static_cast<double>(recorded - heard), 2.0 * frame);
    EXPECT_NEAR(0.5, arrivals.get(0).getGain(), 0.05);
    EXPECT_GE(trigger.getNanoTime(), recorded);
    EXPECT_GE(recorder.getDeliveryNanoTimeOf(first + 1000), recorded);
    EXPECT_TRUE(mixer.isIdle());
    mixer.close();
    recorder.close();
    delete sound;
}

TEST_F(LoopbackSoundSystemTest, aSoundWhoseTimeHasPassedTellsHowLateItIs)
{
    LoopbackSoundSystem system(DELAY, 1.0);
    ScheduledSoundMixer mixer(system.createOutput("loopback"));
    ASSERT_TRUE(mixer.open(RATE, 1, 256));
    const PcmSound *sound = PcmSound::ofSamples(RATE, 1, click());
    const PcmSound *wrong = PcmSound::ofSamples(RATE / 2, 1, click());
    java::Thread::sleep(20);
    const long long late = mixer.play(*sound, java::System::nanoTime() - 100000000LL, 1.0);
    const long long soon = mixer.play(*sound, ScheduledSoundMixer::AS_SOON_AS_POSSIBLE, 1.0, 0);
    java::Thread::sleep(60);
    ScheduledSoundMixer::Playback playback;
    ASSERT_TRUE(mixer.getPlayback(late, playback));
    EXPECT_GE(playback.getLateFrames(), RATE / 10);
    ASSERT_TRUE(mixer.getPlayback(soon, playback));
    EXPECT_TRUE(playback.isStarted());
    EXPECT_EQ(0, playback.getLateFrames());
    EXPECT_FALSE(mixer.getPlayback(99, playback));
    EXPECT_THROW(mixer.play(*wrong, 0, 1.0), java::IllegalArgumentException);
    EXPECT_THROW(mixer.play(*sound, 0, 1.0, 1), java::IllegalArgumentException);
    mixer.close();
    delete sound;
    delete wrong;
}
