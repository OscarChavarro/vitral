#include <gtest/gtest.h>
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/MemoryGuard.h"

TEST(MemoryGuardTest, theGuardTripsOverItsLimitOnly) {
    // Arrange: no process fits in one byte, and none has no limit
    MemoryGuard small(1);
    MemoryGuard large(1LL << 62);
    MemoryGuard unlimited(0);

    // Act / Assert
    EXPECT_FALSE(small.isTripped());
    EXPECT_TRUE(small.check());
    EXPECT_TRUE(small.isTripped());
    EXPECT_TRUE(small.getTrippedBytes() > 1);
    EXPECT_TRUE(small.check());
    EXPECT_TRUE(small.checkNow());
    EXPECT_TRUE(small.getLimitBytes() == 1);
    EXPECT_FALSE(large.checkNow());
    EXPECT_FALSE(large.check());
    EXPECT_FALSE(large.check());
    EXPECT_TRUE(large.getTrippedBytes() == 0);
    EXPECT_FALSE(unlimited.check());
    EXPECT_FALSE(unlimited.checkNow());
    EXPECT_TRUE(MemoryGuard::physicalBytes() > MemoryGuard::residentBytes());
}
