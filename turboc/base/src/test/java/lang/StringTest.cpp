#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/String.h"

TEST(StringTest, CompareToAndLastIndexOf)
{
    // 1. Arrange
    String path("a/b/c.txt");

    // Action
    const int appleToPear = String("apple").compareTo(String("pear"));
    const int pearToApple = String("pear").compareTo(String("apple"));
    const int figToFig = String("fig").compareTo(String("fig"));
    const int prefixToLonger = String("ab").compareTo(String("abc"));
    const int lastSlash = path.lastIndexOf('/');
    const int slashUpTo2 = path.lastIndexOf('/', 2);
    const int slashUpToMinus1 = path.lastIndexOf('/', -1);
    const int lastExtension = path.lastIndexOf(String(".txt"));
    const int extensionUpTo4 = path.lastIndexOf(String(".txt"), 4);

    // Assert
    EXPECT_LT(appleToPear, 0);
    EXPECT_GT(pearToApple, 0);
    EXPECT_EQ(0, figToFig);
    EXPECT_LT(prefixToLonger, 0);
    EXPECT_EQ(3, lastSlash);
    EXPECT_EQ(1, slashUpTo2);
    EXPECT_EQ(-1, slashUpToMinus1);
    EXPECT_EQ(5, lastExtension);
    EXPECT_EQ(-1, extensionUpTo4);
}

TEST(StringTest, EqualsIgnoreCaseComparesTheLettersWithoutCase)
{
    // Arrange
    const String name("F_SKY1");

    // Act
    const BOOLEAN sameLetters = name.equalsIgnoreCase("f_sky1");
    const BOOLEAN longer = name.equalsIgnoreCase("F_SKY12");
    const BOOLEAN shorter = name.equalsIgnoreCase("F_SKY");
    const BOOLEAN otherSymbol = String("[").equalsIgnoreCase("{");
    const BOOLEAN empty = String().equalsIgnoreCase("");
    const BOOLEAN emptyAndText = String("").equalsIgnoreCase("A");

    // Assert
    EXPECT_TRUE(sameLetters);
    EXPECT_FALSE(longer);
    EXPECT_FALSE(shorter);
    EXPECT_FALSE(otherSymbol);
    EXPECT_TRUE(empty);
    EXPECT_FALSE(emptyAndText);
    EXPECT_STREQ("mixed_case9", String("MiXeD_CaSe9").toLowerCase().c_str());
    EXPECT_STREQ("MIXED_CASE9", String("MiXeD_CaSe9").toUpperCase().c_str());
}

VITRAL_TEST_MAIN()
