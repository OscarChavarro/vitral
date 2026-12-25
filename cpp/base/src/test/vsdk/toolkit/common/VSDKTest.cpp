#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDK.h"

/**
Port of the cases of Java's `VSDKTest` whose methods exist in C++.
*/

TEST(VSDKTest, given_double_when_formatDouble_then_itHasTheRequestedDecimalDigits) {
    // Action / Assert
    EXPECT_STREQ(VSDK::formatDouble(3.14159, 0).c_str(), "3");
    EXPECT_STREQ(VSDK::formatDouble(3.14159, 1).c_str(), "3.1");
    EXPECT_STREQ(VSDK::formatDouble(3.14159, 4).c_str(), "3.1416");
    EXPECT_STREQ(VSDK::formatDouble(-0.5, 3).c_str(), "-0.500");
    EXPECT_STREQ(VSDK::formatDouble(1234567.0, 2).c_str(), "1234567.00");
}

TEST(VSDKTest, given_double_when_formatDoubleWithoutDigits_then_twoDecimalsAreUsed) {
    // Action / Assert
    EXPECT_STREQ(VSDK::formatDouble(0.0).c_str(), "0.00");
    EXPECT_STREQ(VSDK::formatDouble(2.0 / 3.0).c_str(), "0.67");
    EXPECT_STREQ(VSDK::formatDouble(-17.126).c_str(), "-17.13");
    EXPECT_STREQ(VSDK::formatDouble(1.0e6).c_str(), "1000000.00");
}

TEST(VSDKTest, given_negativeDigits_when_formatDouble_then_noDecimalIsWritten) {
    // Action / Assert
    EXPECT_STREQ(VSDK::formatDouble(12.75, -3).c_str(), "13");
}
