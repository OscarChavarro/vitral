#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/Random.h"
#include "vsdk/toolkit/media/sound/SoundArrivalDetector.h"

/// A burst at 500.25 and a weaker and inverted one at 900.75, in noise
TEST(SoundArrivalDetectorTest, findsTheArrivalsFinerThanAFrame)
{
    java::ArrayList<float> sound;
    java::ArrayList<float> recording;
    java::Random random(3);
    for (int i = 0; i < 200; i++)
    {
        const double place = (i - 100) / 15.0;
        sound.add(static_cast<float>(java::Math::exp(-place * place) * java::Math::cos(0.7 * (i - 100))));
    }
    for (int i = 0; i < 2000; i++)
    {
        const double first = i - 600.25;
        const double second = i - 1000.75;
        recording.add(static_cast<float>(
            0.5 * java::Math::exp(-first * first / 225.0) * java::Math::cos(0.7 * first) -
            0.2 * java::Math::exp(-second * second / 225.0) * java::Math::cos(0.7 * second) +
            0.002 * (random.nextDouble() - 0.5)));
    }
    const java::ArrayList<SoundArrivalDetector::Arrival> arrivals =
        SoundArrivalDetector::find(recording, sound, 2, 100);
    ASSERT_EQ(2, arrivals.size());
    EXPECT_NEAR(500.25, arrivals.get(0).getFrame(), 0.05);
    EXPECT_NEAR(0.5, arrivals.get(0).getGain(), 0.03);
    EXPECT_GT(arrivals.get(0).getLikeness(), 0.97);
    EXPECT_NEAR(900.75, arrivals.get(1).getFrame(), 0.05);
    EXPECT_NEAR(-0.2, arrivals.get(1).getGain(), 0.02);
}

TEST(SoundArrivalDetectorTest, findsNothingWhereThereIsNothing)
{
    java::ArrayList<float> sound;
    java::ArrayList<float> recording;
    EXPECT_EQ(0, SoundArrivalDetector::find(recording, sound, 1, 1).size());
    for (int i = 0; i < 20; i++)
    {
        sound.add(i == 3 ? 1.0f : 0.0f);
        recording.add(0.0f);
    }
    EXPECT_EQ(0, SoundArrivalDetector::find(recording, sound, 1, 1).size());
}
