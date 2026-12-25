#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/gui/feedback/ConsoleCapture.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitorConsoleLongFormat.h"

/**
One dot per update, in groups of 10 and lines of 50; each complete line ends
with the advance.
*/

const std::string GROUP = ".......... ";

TEST(ProgressMonitorConsoleLongFormatTest, given_moreThanOneLineOfUpdates_when_completed_then_linesAndEndAreAligned) {
    // 1. Arrange
    ProgressMonitorConsoleLongFormat monitor;

    // Action
    const std::string output = outputOf([&]() {
        monitor.begin();
        for ( int i = 1; i <= 62; i++ ) {
            monitor.update(0, 80, i);
        }
        monitor.end();
    });

    // Assert
    const size_t firstEnd = output.find('\n');
    ASSERT_NE(firstEnd, std::string::npos);
    const std::string first = output.substr(0, firstEnd);
    const std::string second = output.substr(firstEnd + 1);
    const std::string end = " - [100% / Operation finished!] \n";
    EXPECT_EQ(first, "    " + GROUP + GROUP + GROUP + GROUP + GROUP + " - [62.50% of 80]");
    EXPECT_EQ(second.find('\n'), second.size() - 1);
    EXPECT_EQ(second.find("    " + GROUP + ".. "), 0u);
    ASSERT_GE(second.size(), end.size());
    EXPECT_EQ(second.substr(second.size() - end.size()), end);
    EXPECT_EQ(second.find(" - ["), first.find(" - ["));
}

TEST(ProgressMonitorConsoleLongFormatTest, given_updates_when_getCurrentPercent_then_itFollowsTheRange) {
    // 1. Arrange
    ProgressMonitorConsoleLongFormat monitor;
    double percents[4] = {};

    // Action
    outputOf([&]() {
        monitor.begin();
        percents[0] = monitor.getCurrentPercent();
        monitor.update(10, 20, 12.5);
        percents[1] = monitor.getCurrentPercent();
        monitor.update(20, 20, 20);
        percents[2] = monitor.getCurrentPercent();
        monitor.end();
        percents[3] = monitor.getCurrentPercent();
    });

    // Assert
    // The update with an empty range is ignored
    expectElements({0, 25, 25, 100}, percents);
}
