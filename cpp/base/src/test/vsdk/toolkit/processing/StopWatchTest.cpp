#include <gtest/gtest.h>
#include "vsdk/toolkit/processing/StopWatch.h"

/**
Nothing is assumed about how long the operations take, only their order.
*/

TEST(StopWatchTest, given_runningWatch_when_read_then_timeDoesNotDecrease) {
    // 1. Arrange
    StopWatch watch = StopWatch();
    watch.start();

    // Action
    const double first = watch.getElapsedRealTime();
    const double second = watch.getElapsedRealTime();
    watch.stop();
    const double last = watch.getElapsedRealTime();

    // Assert
    EXPECT_GE(first, 0.0);
    EXPECT_GE(second, first);
    EXPECT_GE(last, second);
}

TEST(StopWatchTest, given_stoppedWatch_when_readOrStoppedAgain_then_timeIsKept) {
    // 1. Arrange
    StopWatch watch = StopWatch();
    watch.start();
    watch.stop();
    const double elapsed = watch.getElapsedRealTime();

    // Action
    watch.stop();

    // Assert
    EXPECT_EQ(watch.getElapsedRealTime(), elapsed);
}
