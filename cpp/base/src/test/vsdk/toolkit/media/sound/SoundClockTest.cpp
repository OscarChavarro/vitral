#include <gtest/gtest.h>

#include "java/util/Random.h"
#include "vsdk/toolkit/media/sound/SoundClock.h"

TEST(SoundClockTest, isUnknownWithoutTimestamps)
{
    SoundClock clock(48000.0);
    EXPECT_FALSE(clock.isKnown());
    EXPECT_EQ(0, clock.getNanoTimeOf(10.0));
}

TEST(SoundClockTest, usesTheNominalRateAtTheStart)
{
    SoundClock clock(48000.0);
    clock.add(SoundTimestamp(480, 1000000000LL));
    EXPECT_EQ(1010000000LL, clock.getNanoTimeOf(960.0));
    EXPECT_NEAR(0.0, clock.getFrameAt(990000000LL), 1.0e-6);
    EXPECT_DOUBLE_EQ(0.0, clock.getDrift());
}

/// A card 80 parts per million faster, whose timestamps have errors of 0.5 ms
TEST(SoundClockTest, findsTheDriftOfTheCard)
{
    const double realRate = 48000.0 * (1.0 + 80.0e-6);
    const long long start = 900000000000000LL;
    SoundClock clock(48000.0);
    java::Random random(7);
    long long frame = 0;
    for (int i = 0; i < 2 * SoundClock::HISTORY; i++)
    {
        frame += 256;
        const double error = (random.nextDouble() - 0.5) * 1.0e6;
        clock.add(SoundTimestamp(
            frame, start + static_cast<long long>(static_cast<double>(frame) / realRate * 1.0e9 + error)));
    }
    EXPECT_NEAR(80.0, clock.getDrift(), 8.0);
    const long long expected = start + static_cast<long long>(static_cast<double>(frame) / realRate * 1.0e9);
    EXPECT_NEAR(0.0, static_cast<double>(clock.getNanoTimeOf(static_cast<double>(frame)) - expected), 50000.0);
    EXPECT_NEAR(static_cast<double>(frame), clock.getFrameAt(expected), 3.0);
    EXPECT_EQ(0, clock.getRestartCount());
}

TEST(SoundClockTest, startsAgainAfterACut)
{
    SoundClock clock(1000.0);
    clock.add(SoundTimestamp(0, 0));
    clock.add(SoundTimestamp(100, 100000000LL));
    clock.add(SoundTimestamp(200, 500000000LL));
    EXPECT_EQ(1, clock.getRestartCount());
    EXPECT_EQ(600000000LL, clock.getNanoTimeOf(300.0));
}
