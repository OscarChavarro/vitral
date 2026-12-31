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

/// The texts that the C library takes as numbers and Java does not
TEST(DoubleTest, RejectsTheTextsThatAreNotOfJava) {
    const char *texts[] = {"inf", "nan", "infinity", "INF", "Infinityf", "NaNd", "nan(1)", "0x10", "0x", "0x1.8",
        "+", "-", ".", "e5", "1e", "- 1", "1..2"};
    for ( const char *text : texts ) {
        EXPECT_THROW(java::Double::parseDouble(text), java::NumberFormatException) << text;
        EXPECT_THROW(java::Float::parseFloat(text), java::NumberFormatException) << text;
    }
    try {
        java::Double::parseDouble(" x ");
        FAIL();
    }
    catch ( const java::NumberFormatException &problem ) {
        EXPECT_STREQ("For input string: \"x\"", problem.getMessage().c_str());
    }
    try {
        java::Double::parseDouble(" \n");
        FAIL();
    }
    catch ( const java::NumberFormatException &problem ) {
        EXPECT_STREQ("empty String", problem.getMessage().c_str());
    }
}

TEST(DoubleTest, ParsesTheOtherFormsOfJava) {
    EXPECT_TRUE(java::Double::isNaN(java::Double::parseDouble("NaN")));
    EXPECT_EQ(0x7ff8000000000000LL, java::Double::doubleToRawLongBits(java::Double::parseDouble("-NaN")));
    EXPECT_EQ(0x7fc00000, java::Float::floatToRawIntBits(java::Float::parseFloat("-NaN")));
    EXPECT_EQ(HUGE_VAL, java::Double::parseDouble("+Infinity"));
    EXPECT_EQ(-HUGE_VAL, java::Double::parseDouble("-Infinity"));
    EXPECT_EQ(HUGE_VAL, java::Double::parseDouble("1e999"));
    EXPECT_EQ(8.0, java::Double::parseDouble("0x1p3"));
    EXPECT_EQ(3.0, java::Double::parseDouble("0x1.8P1d"));
    EXPECT_EQ(0.5, java::Double::parseDouble(".5"));
    EXPECT_EQ(1.0, java::Double::parseDouble("\v1\x01"));
}

TEST(DoubleTest, ComparesAndTellsTheFiniteOnes) {
    EXPECT_EQ(1, java::Double::compare(2.0, 1.0));
    EXPECT_TRUE(java::Double::isFinite(1.0));
    EXPECT_FALSE(java::Double::isFinite(NAN));
    EXPECT_FALSE(java::Double::isFinite(-HUGE_VAL));
}
