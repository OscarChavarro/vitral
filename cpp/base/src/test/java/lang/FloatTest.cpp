#include <cmath>

#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/Float.h"

// The conversions between the numbers and their IEEE 754 bits, as in the JDK.

TEST(FloatTest, GivesTheBitsOfAFloat)
{
    EXPECT_EQ(java::Float::floatToIntBits(1.0f), 0x3f800000);
    EXPECT_EQ(java::Float::floatToRawIntBits(-0.0f), static_cast<int>(0x80000000u));
    EXPECT_EQ(java::Float::intBitsToFloat(0x40490fdb), 3.14159274f);
    EXPECT_TRUE(std::isinf(java::Float::intBitsToFloat(0x7f800000)));
}

TEST(FloatTest, ANanHasOneFormUnlessItIsRaw)
{
    const float payload = java::Float::intBitsToFloat(0x7fc01234);
    EXPECT_EQ(java::Float::floatToRawIntBits(payload), 0x7fc01234);
    EXPECT_EQ(java::Float::floatToIntBits(payload), 0x7fc00000);
}

TEST(FloatTest, GivesTheBitsOfADouble)
{
    EXPECT_EQ(java::Double::doubleToLongBits(1.0), 0x3ff0000000000000LL);
    EXPECT_EQ(java::Double::longBitsToDouble(0x400921fb54442d18LL), 3.141592653589793);
    const double payload = java::Double::longBitsToDouble(0x7ff8000000001234LL);
    EXPECT_EQ(java::Double::doubleToRawLongBits(payload), 0x7ff8000000001234LL);
    EXPECT_EQ(java::Double::doubleToLongBits(payload), 0x7ff8000000000000LL);
}

// The texts are the ones that a program of the JDK 17 writes. Some of them are
// not the shortest ones, as the JDK 19 writes them.
TEST(FloatTest, WritesTheTextsOfTheJdk17)
{
    EXPECT_STREQ("4.9E-324", java::Double::toString(java::Double::MIN_VALUE).c_str());
    EXPECT_STREQ("1.7976931348623157E308", java::Double::toString(java::Double::MAX_VALUE).c_str());
    EXPECT_STREQ("2.2250738585072014E-308", java::Double::toString(java::Double::MIN_NORMAL).c_str());
    EXPECT_STREQ("1.9999999999999998E23", java::Double::toString(2.0e23).c_str());
    EXPECT_STREQ("8.409999999999999E21", java::Double::toString(8.41e21).c_str());
    EXPECT_STREQ("0.0057742005369096905", java::Double::toString(0.0057742005369096905).c_str());
    EXPECT_STREQ("-1.67471306020733E14", java::Double::toString(-1.67471306020733e14).c_str());
    EXPECT_STREQ("9.223372036854776E18", java::Double::toString(9223372036854775808.0).c_str());
    EXPECT_STREQ("123456.789", java::Double::toString(123456.789).c_str());
    EXPECT_STREQ("0.00123", java::Double::toString(0.00123).c_str());
    EXPECT_STREQ("1.4E-45", java::Float::toString(java::Float::MIN_VALUE).c_str());
    EXPECT_STREQ("3.4028235E38", java::Float::toString(java::Float::MAX_VALUE).c_str());
    EXPECT_STREQ("8.5899346E9", java::Float::toString(8589934592.0f).c_str());
    EXPECT_STREQ("7.0098632E25", java::Float::toString(7.0098632e25f).c_str());
    EXPECT_STREQ("0.35", java::Float::toString(0.35f).c_str());
}

/// A number between two `float` is rounded once: not first to a `double`
TEST(FloatTest, ParsesWithOneRounding)
{
    EXPECT_EQ(1.5f, java::Float::parseFloat(" 1.5f "));
    EXPECT_EQ(1065353217, java::Float::floatToIntBits(java::Float::parseFloat("1.00000017881393432617187499")));
    EXPECT_EQ(1065353217, java::Float::floatToIntBits(
        java::Float::parseFloat("1.00000017881393421514957253748434595763683319091796875001")));
    EXPECT_EQ(1065353216, java::Float::floatToIntBits(java::Float::parseFloat("0x1.000001p0")));
    EXPECT_EQ(2139095040, java::Float::floatToIntBits(java::Float::parseFloat("1e40")));
    EXPECT_EQ(2139095039, java::Float::floatToIntBits(java::Float::parseFloat("3.4028235e38")));
    EXPECT_EQ(2143289344, java::Float::floatToIntBits(java::Float::parseFloat("NaN")));
    EXPECT_EQ(0.0f, java::Float::parseFloat("1e-46"));
}

TEST(FloatTest, TellsTheFiniteOnes)
{
    EXPECT_TRUE(java::Float::isFinite(java::Float::MAX_VALUE));
    EXPECT_FALSE(java::Float::isFinite(HUGE_VALF));
    EXPECT_FALSE(java::Float::isFinite(std::nanf("")));
}

/// The remainder of their digits gets shorter while they are written
TEST(FloatTest, WritesTheTextsOfNumbersWithAShorterRemainder)
{
    EXPECT_STREQ("0.099800505", java::Float::toString(java::Float::intBitsToFloat(0x3dcc6435)).c_str());
    EXPECT_STREQ("0.099802844", java::Float::toString(java::Float::intBitsToFloat(0x3dcc656f)).c_str());
}
