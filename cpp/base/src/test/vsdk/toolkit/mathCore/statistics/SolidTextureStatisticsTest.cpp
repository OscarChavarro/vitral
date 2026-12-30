#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/statistics/SolidTextureStatistics.h"

static SolidTextureStatistics part(long callsToNoise, long callsToDNoise) {
    SolidTextureStatistics part;
    part.setCallsToNoise(callsToNoise);
    part.setCallsToDNoise(callsToDNoise);
    return part;
}

TEST(SolidTextureStatisticsTest, given_partsOfSeveralThreads_when_totaled_then_countersAreAdded) {
    // 1. Arrange
    SolidTextureStatistics first = part(1, 10);
    SolidTextureStatistics second = part(4, 20);
    java::ArrayList<SolidTextureStatistics *> parts;
    parts.add(&first);
    parts.add(nullptr);
    parts.add(&second);

    // Action
    const SolidTextureStatistics total(&parts);

    // Assert
    EXPECT_EQ(total.getCallsToNoise(), 5L);
    EXPECT_EQ(total.getCallsToDNoise(), 30L);
}

TEST(SolidTextureStatisticsTest, given_noPartsOrReset_when_read_then_countersAreZero) {
    // 1. Arrange
    SolidTextureStatistics used = part(3, 4);

    // Action
    const SolidTextureStatistics total(nullptr);
    used.reset();

    // Assert
    EXPECT_EQ(total.getCallsToNoise() + total.getCallsToDNoise(), 0L);
    EXPECT_EQ(used.getCallsToNoise() + used.getCallsToDNoise(), 0L);
}
