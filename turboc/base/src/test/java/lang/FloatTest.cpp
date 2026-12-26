#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Double.h"
#include "java/lang/Float.h"
#include "vsdk/toolkit/common/Cpp98Support.h"

// The conversions between the numbers and their IEEE 754 bits, as in the JDK.

TEST(FloatTest, GivesTheBitsOfAFloat)
{
    EXPECT_EQ(Float::floatToIntBits(1.0f), 0x3f800000);
    EXPECT_EQ(Float::floatToRawIntBits(-0.0f), ((int)(0x80000000u)));
    EXPECT_EQ(Float::intBitsToFloat(0x40490fdb), 3.14159274f);
    EXPECT_TRUE(Cpp98Support::isInfinite(Float::intBitsToFloat(0x7f800000)));
}

TEST(FloatTest, ANanHasOneFormUnlessItIsRaw)
{
    const float payload = Float::intBitsToFloat(0x7fc01234);
    EXPECT_EQ(Float::floatToRawIntBits(payload), 0x7fc01234);
    EXPECT_EQ(Float::floatToIntBits(payload), 0x7fc00000);
}

TEST(FloatTest, GivesTheBitsOfADouble)
{
    EXPECT_EQ(Double::doubleToLongBits(1.0), VSDK_LL(0x3ff0000000000000));
    EXPECT_EQ(Double::longBitsToDouble(VSDK_LL(0x400921fb54442d18)), 3.141592653589793);
    const double payload = Double::longBitsToDouble(VSDK_LL(0x7ff8000000001234));
    EXPECT_EQ(Double::doubleToRawLongBits(payload), VSDK_LL(0x7ff8000000001234));
    EXPECT_EQ(Double::doubleToLongBits(payload), VSDK_LL(0x7ff8000000000000));
}

// The texts are the ones that a program of the JDK 17 writes. Some of them are
// not the shortest ones, as the JDK 19 writes them.
TEST(FloatTest, WritesTheTextsOfTheJdk17)
{
    EXPECT_STREQ("4.9E-324", Double::toString(Double::MIN_VALUE).c_str());
    EXPECT_STREQ("1.7976931348623157E308", Double::toString(Double::MAX_VALUE).c_str());
    EXPECT_STREQ("2.2250738585072014E-308", Double::toString(Double::MIN_NORMAL).c_str());
    EXPECT_STREQ("1.9999999999999998E23", Double::toString(2.0e23).c_str());
    EXPECT_STREQ("8.409999999999999E21", Double::toString(8.41e21).c_str());
    EXPECT_STREQ("0.0057742005369096905", Double::toString(0.0057742005369096905).c_str());
    EXPECT_STREQ("-1.67471306020733E14", Double::toString(-1.67471306020733e14).c_str());
    EXPECT_STREQ("9.223372036854776E18", Double::toString(9223372036854775808.0).c_str());
    EXPECT_STREQ("123456.789", Double::toString(123456.789).c_str());
    EXPECT_STREQ("0.00123", Double::toString(0.00123).c_str());
    EXPECT_STREQ("1.4E-45", Float::toString(Float::MIN_VALUE).c_str());
    EXPECT_STREQ("3.4028235E38", Float::toString(Float::MAX_VALUE).c_str());
    EXPECT_STREQ("8.5899346E9", Float::toString(8589934592.0f).c_str());
    EXPECT_STREQ("7.0098632E25", Float::toString(7.0098632e25f).c_str());
    EXPECT_STREQ("0.35", Float::toString(0.35f).c_str());
}

VITRAL_TEST_MAIN()
