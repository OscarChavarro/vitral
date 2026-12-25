#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/Float.h"
#include "java/lang/Integer.h"
#include "java/lang/Long.h"
#include "java/lang/NumberFormatException.h"
#include "java/util/ArrayList.txx"

TEST(DoubleTest, DistinguishesSignedZeroAndOrdersNaNLast) {
    // Action
    const int comparison1 = java::Double::compare(-0.0, 0.0);
    const int comparison2 = java::Double::compare(0.0, -0.0);
    const int comparison3 = java::Double::compare(1.5, 1.5);
    const int comparison4 = java::Double::compare(NAN, NAN);
    const int comparison5 = java::Double::compare(NAN, 1e308);
    const int comparison6 = java::Double::compare(-1.0, 2.0);

    // Assert
    EXPECT_LT(comparison1, 0);
    EXPECT_GT(comparison2, 0);
    EXPECT_EQ(0, comparison3);
    EXPECT_EQ(0, comparison4);
    EXPECT_GT(comparison5, 0);
    EXPECT_LT(comparison6, 0);
}

TEST(DoubleTest, ParsesTheTextsOfJava) {
    // Action / Assert
    EXPECT_EQ(1.5, java::Double::parseDouble(" \t1.5\n "));
    EXPECT_EQ(-2000.0, java::Double::parseDouble("-2e3"));
    EXPECT_EQ(3.0, java::Double::parseDouble("3d"));
    EXPECT_EQ(4.0, java::Double::parseDouble("4.F"));
    EXPECT_THROW(java::Double::parseDouble(""), java::NumberFormatException);
    EXPECT_THROW(java::Double::parseDouble("  "), java::NumberFormatException);
    EXPECT_THROW(java::Double::parseDouble("x"), java::NumberFormatException);
    EXPECT_THROW(java::Double::parseDouble("1.5 2"), java::NumberFormatException);
    EXPECT_THROW(java::Double::parseDouble("1ff"), java::NumberFormatException);
}

TEST(DoubleTest, ParsesIntegerTexts) {
    // Action / Assert
    EXPECT_EQ(-12, java::Integer::parseInt("-12"));
    EXPECT_EQ(12, java::Integer::parseInt("+12"));
    EXPECT_THROW(java::Integer::parseInt(""), java::NumberFormatException);
    EXPECT_THROW(java::Integer::parseInt("-"), java::NumberFormatException);
    EXPECT_THROW(java::Integer::parseInt("1.5"), java::NumberFormatException);
    EXPECT_THROW(java::Integer::parseInt("2147483648"), java::NumberFormatException);
    EXPECT_EQ(-9223372036854775807LL - 1, java::Long::parseLong("-9223372036854775808"));
    EXPECT_THROW(java::Long::parseLong(""), java::NumberFormatException);
    EXPECT_THROW(java::Long::parseLong("1x"), java::NumberFormatException);
    EXPECT_THROW(java::Long::parseLong("9223372036854775808"), java::NumberFormatException);
}

/// The expected texts are those of `Double.toString` in Java
TEST(DoubleTest, WritesTheTextsOfJava) {
    // Action / Assert
    EXPECT_STREQ("NaN", java::Double::toString(std::nan("")).c_str());
    EXPECT_STREQ("Infinity", java::Double::toString(HUGE_VAL).c_str());
    EXPECT_STREQ("-Infinity", java::Double::toString(-HUGE_VAL).c_str());
    EXPECT_STREQ("-0.0", java::Double::toString(-0.0).c_str());
    EXPECT_STREQ("100.0", java::Double::toString(100.0).c_str());
    EXPECT_STREQ("0.1", java::Double::toString(0.1).c_str());
    EXPECT_STREQ("0.001", java::Double::toString(0.001).c_str());
    EXPECT_STREQ("1.0E-4", java::Double::toString(0.0001).c_str());
    EXPECT_STREQ("9999999.0", java::Double::toString(9999999.0).c_str());
    EXPECT_STREQ("1.0E7", java::Double::toString(1.0e7).c_str());
    EXPECT_STREQ("0.0", java::Float::toString(0.0f).c_str());
    EXPECT_STREQ("NaN", java::Float::toString(std::nanf("")).c_str());
    EXPECT_STREQ("0.1", java::Float::toString(0.1f).c_str());
}
