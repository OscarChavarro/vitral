#include <gtest/gtest.h>
#include "java/lang/IllegalStateException.h"
#include "java/util/ArrayList.txx"
#include "java/util/regex/Matcher.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/regex/Pattern.h"

using java::util::regex::Matcher;
using java::util::regex::Pattern;

TEST(PatternTest, PatternFindsSuccessiveMatchesAndGroups)
{
    // 1. Arrange
    Pattern pattern = Pattern::compile("\"" + Pattern::quote("x.y") +
        "\"\\s*:\\s*(-?[0-9]+(?:\\.[0-9]+)?)");
    Matcher matcher = pattern.matcher(
        "{\"xzy\":9,\"x.y\" : -1.5,\"x.y\":2}");

    // Action
    const bool found1 = matcher.find();

    // Assert
    ASSERT_TRUE(found1);

    // Action
    const java::String group1 = matcher.group(1);
    const int groupCount = matcher.groupCount();
    const bool found2 = matcher.find();

    // Assert
    EXPECT_STREQ("-1.5", group1.c_str());
    EXPECT_EQ(1, groupCount);
    ASSERT_TRUE(found2);

    // Action
    const java::String group2 = matcher.group(1);
    const bool found3 = matcher.find();

    // Assert
    EXPECT_STREQ("2", group2.c_str());
    EXPECT_FALSE(found3);

    // Action / Assert
    EXPECT_THROW(matcher.group(1), java::IllegalStateException);
}

TEST(PatternTest, PatternMatchesEscapedJsonStrings)
{
    // 1. Arrange
    Matcher matcher = Pattern::compile(
        "\"name\"\\s*:\\s*\"((?:\\\\.|[^\"])*)\"").matcher(
        "{\"name\":\"a \\\"quoted\\\" text\"}");

    // Action
    const bool found = matcher.find();

    // Assert
    ASSERT_TRUE(found);

    // Action
    const java::String group = matcher.group(1);

    // Assert
    EXPECT_STREQ("a \\\"quoted\\\" text", group.c_str());

    // Action
    const int start = matcher.start();

    // Assert
    EXPECT_EQ(1, start);

    // Action
    const bool matched1 = Pattern::compile("[a-z]+").matcher("abc").matches();

    // Assert
    EXPECT_TRUE(matched1);

    // Action
    const bool matched2 = Pattern::compile("[a-z]+").matcher("ab1").matches();

    // Assert
    EXPECT_FALSE(matched2);
}

/// The expected matches are those of `java.util.regex`
TEST(PatternTest, TranslatesTheClassesOfJava)
{
    struct Case {
        const char *regex;
        const char *text;
        bool found;
    };
    const Case cases[] = {
        {"^\\S+$", "abc", true},
        {"^\\S+$", "a c", false},
        {"^\\D$", "x", true},
        {"^\\D$", "7", false},
        {"^\\W$", "-", true},
        {"^\\W$", "_", false},
        {"^a\\nb$", "a\nb", true},
        {"^a\\tb$", "a\tb", true},
        {"^a\\rb$", "a\rb", true},
        {"^[\\d_]+$", "12_3", true},
        {"^[\\d_]+$", "12a", false},
        {"^[\\s,]$", "\t", true},
        {"^[\\n\\t\\r]+$", "\r\n\t", true},
        {"^[\\n\\t\\r]+$", "n", false},
        {"^[\\.x]+$", "x.x", true},
        {"^[\\.x]+$", "\\", false}};

    for ( const Case &testCase : cases ) {
        // Action
        java::util::regex::Matcher matcher =
            java::util::regex::Pattern::compile(testCase.regex).matcher(testCase.text);

        // Assert
        EXPECT_EQ(testCase.found, matcher.find()) << testCase.regex << " in " << testCase.text;
    }
}

TEST(PatternTest, InvalidExpressionIsRejected)
{
    // Action / Assert
    EXPECT_THROW(java::util::regex::Pattern::compile("(a"), java::IllegalArgumentException);
    EXPECT_THROW(java::util::regex::Pattern::compile("[a"), java::IllegalArgumentException);
}

TEST(PatternTest, CopiesShareTheExpression)
{
    // 1. Arrange
    java::util::regex::Pattern letters = java::util::regex::Pattern::compile("[a-z]+");
    const java::util::regex::Pattern digits = java::util::regex::Pattern::compile("[0-9]+");
    const java::util::regex::Pattern copy(letters);

    // Action
    letters = digits;
    java::util::regex::Matcher first = copy.matcher("12 ab 34 cd");
    java::util::regex::Matcher second = letters.matcher("12 ab 34 cd");

    // Assert
    EXPECT_STREQ("[a-z]+", copy.pattern().c_str());
    EXPECT_STREQ("[0-9]+", letters.pattern().c_str());
    ASSERT_TRUE(first.find());
    EXPECT_STREQ("ab", first.group().c_str());
    EXPECT_EQ(3, first.start());
    EXPECT_EQ(5, first.end());
    ASSERT_TRUE(second.find());
    EXPECT_STREQ("12", second.group().c_str());

    // Action
    // The copy goes on from the position of the original
    second = first;

    // Assert
    ASSERT_TRUE(second.find());
    EXPECT_STREQ("cd", second.group().c_str());
    EXPECT_FALSE(second.find());
    EXPECT_FALSE(second.find());
    EXPECT_STREQ("ab", first.group().c_str());
}

TEST(PatternTest, GroupsNeedAMatch)
{
    // 1. Arrange
    java::util::regex::Matcher matcher = java::util::regex::Pattern::compile("(a)").matcher("a");

    // Action / Assert
    EXPECT_THROW(matcher.group(), java::IllegalStateException);
    EXPECT_THROW(matcher.start(), java::IllegalStateException);
    EXPECT_THROW(matcher.end(), java::IllegalStateException);
    ASSERT_TRUE(matcher.find());
    EXPECT_STREQ("a", matcher.group(1).c_str());
    EXPECT_THROW(matcher.group(2), java::IndexOutOfBoundsException);
    EXPECT_THROW(matcher.group(-1), java::IndexOutOfBoundsException);
}
