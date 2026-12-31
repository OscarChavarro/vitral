#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

TEST(StringTest, CompareToAndLastIndexOf)
{
    // 1. Arrange
    java::String path("a/b/c.txt");

    // Action
    const int lastIndexOf1 = path.lastIndexOf('/');
    const int lastIndexOf2 = path.lastIndexOf('/', 2);
    const int lastIndexOf3 = path.lastIndexOf('/', -1);
    const int lastIndexOf4 = path.lastIndexOf(java::String(".txt"));
    const int lastIndexOf5 = path.lastIndexOf(java::String(".txt"), 4);

    // Assert
    EXPECT_LT(java::String("apple").compareTo(java::String("pear")), 0);
    EXPECT_GT(java::String("pear").compareTo(java::String("apple")), 0);
    EXPECT_EQ(0, java::String("fig").compareTo(java::String("fig")));
    EXPECT_LT(java::String("ab").compareTo(java::String("abc")), 0);
    EXPECT_EQ(3, lastIndexOf1);
    EXPECT_EQ(1, lastIndexOf2);
    EXPECT_EQ(-1, lastIndexOf3);
    EXPECT_EQ(5, lastIndexOf4);
    EXPECT_EQ(-1, lastIndexOf5);
}

TEST(StringTest, StringHelpersFollowJava)
{
    // 1. Arrange
    java::String text("  a\"b\\c  ");

    // Action
    const java::String trimmed = text.trim();
    const java::String replaced1 = text.replace("\\", "\\\\").replace("\"", "\\\"");
    const java::String upperCase = java::String("phong").toUpperCase();
    const java::String lowerCase = java::String("CPU").toLowerCase();
    const bool equalsIgnoreCase = java::String("GPU").equalsIgnoreCase("gpu");
    const java::String replaced2 = java::String("aa").replace("", "x");

    // Assert
    EXPECT_STREQ("a\"b\\c", trimmed.c_str());
    EXPECT_STREQ("  a\\\"b\\\\c  ",
        replaced1.c_str());
    EXPECT_STREQ("PHONG", upperCase.c_str());
    EXPECT_STREQ("cpu", lowerCase.c_str());
    EXPECT_TRUE(equalsIgnoreCase);
    EXPECT_EQ(3, java::String("abcabc").indexOf(java::String("abc"), 1));
    EXPECT_EQ(-1, java::String("abc").indexOf(java::String("x")));
    EXPECT_TRUE(java::String("file.json").endsWith(".json"));
    EXPECT_STREQ("aa", replaced2.c_str());
}

TEST(StringTest, EqualsIgnoreCaseComparesTheLettersWithoutCase)
{
    // Arrange
    const java::String name("F_SKY1");

    // Act
    const bool sameLetters = name.equalsIgnoreCase("f_sky1");
    const bool longer = name.equalsIgnoreCase("F_SKY12");
    const bool shorter = name.equalsIgnoreCase("F_SKY");
    const bool otherSymbol = java::String("[").equalsIgnoreCase("{");
    const bool empty = java::String().equalsIgnoreCase("");
    const bool emptyAndText = java::String("").equalsIgnoreCase("A");

    // Assert
    EXPECT_TRUE(sameLetters);
    EXPECT_FALSE(longer);
    EXPECT_FALSE(shorter);
    EXPECT_FALSE(otherSymbol);
    EXPECT_TRUE(empty);
    EXPECT_FALSE(emptyAndText);
    EXPECT_STREQ("mixed_case9", java::String("MiXeD_CaSe9").toLowerCase().c_str());
    EXPECT_STREQ("MIXED_CASE9", java::String("MiXeD_CaSe9").toUpperCase().c_str());
}

TEST(StringTest, SearchesFromAPosition)
{
    // 1. Arrange
    const java::String text("abcabc");

    // Action / Assert
    EXPECT_EQ(0, text.indexOf('a', -5));
    EXPECT_EQ(3, text.indexOf('a', 1));
    EXPECT_EQ(-1, text.indexOf('a', 4));
    EXPECT_EQ(-1, text.indexOf('z', 0));
    EXPECT_EQ(1, text.indexOf(java::String("bc"), -1));
    EXPECT_EQ(4, text.indexOf(java::String("bc"), 2));
    EXPECT_EQ(-1, text.indexOf(java::String("bc"), 7));
    EXPECT_EQ(5, text.lastIndexOf('c', 100));
    EXPECT_EQ(2, text.lastIndexOf('c', 4));
    EXPECT_EQ(-1, text.lastIndexOf(java::String("a"), -1));
}

TEST(StringTest, StartsWithAtAPosition)
{
    // 1. Arrange
    const java::String text("abcabc");

    // Action / Assert
    EXPECT_TRUE(text.startsWith("abc", 0));
    EXPECT_TRUE(text.startsWith("abc", 3));
    EXPECT_TRUE(text.startsWith("", 6));
    EXPECT_FALSE(text.startsWith("abc", 1));
    EXPECT_FALSE(text.startsWith("abc", 4));
    EXPECT_FALSE(text.startsWith("", 7));
    EXPECT_FALSE(text.startsWith("abc", -1));
}

TEST(StringTest, ValueOfNumbers)
{
    // Action / Assert
    EXPECT_STREQ("18446744073709551615", java::String::valueOf(18446744073709551615ULL).c_str());
    EXPECT_STREQ("4294967295", java::String::valueOf(4294967295UL).c_str());
    EXPECT_STREQ("0.5", java::String::valueOf(0.5f).c_str());
}

TEST(StringTest, ValueOfNumbersWithDecimalsHasTheTextOfTheirClasses)
{
    EXPECT_STREQ("1.0", java::String::valueOf(1.0).c_str());
    EXPECT_STREQ("0.1234567890123", java::String::valueOf(0.1234567890123).c_str());
    EXPECT_STREQ("1.0E10", java::String::valueOf(1e10).c_str());
    EXPECT_STREQ("0.1", java::String::valueOf(0.1f).c_str());
    EXPECT_STREQ("NaN", java::String::valueOf(std::nan("")).c_str());
}

/// The units are the ones of UTF-16, as in Java
TEST(StringTest, HashCodeOfCharactersOfEachLength)
{
    EXPECT_EQ(233, java::String("\xC3\xA9").hashCode());
    EXPECT_EQ(8364, java::String("\xE2\x82\xAC").hashCode());
    EXPECT_EQ(1772899, java::String("\xF0\x9F\x98\x80").hashCode());
    // C++ port: a byte that is not UTF-8
    EXPECT_EQ(31 * 0xC3 + 'a', java::String("\xC3" "a").hashCode());
}

TEST(StringTest, PartsAndTextsInside)
{
    const java::String text("abc");
    EXPECT_TRUE(text.contains(""));
    EXPECT_TRUE(text.contains("bc"));
    EXPECT_FALSE(text.contains("bd"));
    EXPECT_STREQ("abc!", (text + '!').c_str());
    EXPECT_FALSE(text.startsWith("abcd"));
    // C++ port: there is no exception, the range is cut to the text
    EXPECT_STREQ("ab", text.substring(-1, 2).c_str());
    EXPECT_STREQ("bc", text.substring(1, 9).c_str());
    EXPECT_STREQ("", text.substring(2, 1).c_str());
    const char *missing = nullptr;
    EXPECT_FALSE(text.startsWith(missing));
}
