#include <gtest/gtest.h>
#include "java/lang/Runnable.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/gui/feedback/ConsoleCapture.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitorConsole.h"

/**
The bar has one mark for each 2 % of advance; the marks nearest to 25, 50 and
75 % are replaced by the number.
*/

const std::string FULL_BAR =
    "[ 0% " + std::string(11, '-') + " 25% " + std::string(12, '-') + " 50% " +
    std::string(11, '-') + " 75% " + std::string(12, '-') + " 100% ]\n";

TEST(ProgressMonitorConsoleTest, given_anyNumberOfSteps_when_completed_then_theSameBarIsPrinted) {
    for ( const int steps : {1, 7, 100, 1000} ) {
        // 1. Arrange
        ProgressMonitorConsole monitor;

        // Action
        const std::string output = outputOf([&]() {
            monitor.begin();
            for ( int i = 0; i <= steps; i++ ) {
                monitor.update(-5, -5 + steps, -5 + i);
            }
            monitor.end();
        });

        // Assert
        EXPECT_EQ(output, FULL_BAR);
    }
}

TEST(ProgressMonitorConsoleTest, given_partialAdvance_when_getCurrentPercent_then_itIsKnownWithinOneMark) {
    struct Case {
        double minimum;
        double maximum;
        double current;
    };
    const Case cases[] = {
        {0, 10, 0},
        {10, 20, 12.5},
        {0, 1, 0.5},
        {-1, 1, 0.6}};
    for ( const Case &testCase : cases ) {
        const double minimum = testCase.minimum;
        const double maximum = testCase.maximum;
        const double current = testCase.current;
        // 1. Arrange
        ProgressMonitorConsole monitor;
        const double expected = 100 * (current - minimum) / (maximum - minimum);

        // Action
        outputOf([&]() {
            monitor.begin();
            monitor.update(minimum, maximum, current);
        });

        // Assert
        EXPECT_NEAR(monitor.getCurrentPercent(), expected, 2.0);
    }
}

TEST(ProgressMonitorConsoleTest, given_emptyRange_when_update_then_nothingIsPrinted) {
    // 1. Arrange
    ProgressMonitorConsole monitor;

    // Action
    const std::string output = outputOf([&]() { monitor.update(3, 3, 3); });

    // Assert
    EXPECT_TRUE(output.empty());
    EXPECT_EQ(monitor.getCurrentPercent(), 0);
}

TEST(ProgressMonitorConsoleTest, given_usedMonitor_when_begin_then_itStartsAgain) {
    // 1. Arrange
    ProgressMonitorConsole monitor;
    const std::function<void()> operation = [&]() {
        monitor.begin();
        monitor.update(0, 1, 1);
        monitor.end();
    };
    outputOf(operation);

    // Action
    const std::string secondOutput = outputOf(operation);

    // Assert
    EXPECT_EQ(secondOutput, FULL_BAR);
}
