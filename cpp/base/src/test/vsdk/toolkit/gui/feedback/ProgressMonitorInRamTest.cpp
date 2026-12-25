#include <gtest/gtest.h>
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitor.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitorInRam.h"

TEST(ProgressMonitorInRamTest, given_operation_when_monitored_then_percentFollowsTheRange) {
    // 1. Arrange
    ProgressMonitorInRam concrete;
    ProgressMonitor &monitor = concrete;
    double percents[5] = {};

    // Action
    monitor.begin();
    percents[0] = monitor.getCurrentPercent();
    monitor.update(-10, 30, 20);
    percents[1] = monitor.getCurrentPercent();
    monitor.update(5, 5, 5);
    percents[2] = monitor.getCurrentPercent();
    monitor.end();
    percents[3] = monitor.getCurrentPercent();
    monitor.begin();
    percents[4] = monitor.getCurrentPercent();

    // Assert
    // The update with an empty range is ignored
    expectElements({0, 75, 75, 100, 0}, percents);
}
