#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/IllegalStateException.h"
#include "java/util/ArrayList.txx"
#include "java/util/regex/Matcher.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/regex/Pattern.h"
#include "java/util/regex/PatternSyntaxException.h"

TEST(PatternTest, PatternFindsSuccessiveMatchesAndGroups)
{
    // 1. Arrange
    Pattern pattern = Pattern::compile("\"" + Pattern::quote("x.y") +
        "\"\\s*:\\s*(-?[0-9]+(?:\\.[0-9]+)?)");
    Matcher matcher = pattern.matcher(
        "{\"xzy\":9,\"x.y\" : -1.5,\"x.y\":2}");

    // Action
    const BOOLEAN found1 = matcher.find();

    // Assert
    ASSERT_TRUE(found1);

    // Action
    const String group1 = matcher.group(1);
    const int groupCount = matcher.groupCount();
    const BOOLEAN found2 = matcher.find();

    // Assert
    EXPECT_STREQ("-1.5", group1.c_str());
    EXPECT_EQ(1, groupCount);
    ASSERT_TRUE(found2);

    // Action
    const String group2 = matcher.group(1);
    const BOOLEAN found3 = matcher.find();

    // Assert
    EXPECT_STREQ("2", group2.c_str());
    EXPECT_FALSE(found3);

    // Action / Assert
    EXPECT_THROW(matcher.group(1), IllegalStateException);
}

TEST(PatternTest, PatternMatchesEscapedJsonStrings)
{
    // 1. Arrange
    Matcher matcher = Pattern::compile(
        "\"name\"\\s*:\\s*\"((?:\\\\.|[^\"])*)\"").matcher(
        "{\"name\":\"a \\\"quoted\\\" text\"}");

    // Action
    const BOOLEAN found = matcher.find();

    // Assert
    ASSERT_TRUE(found);

    // Action
    const String group = matcher.group(1);

    // Assert
    EXPECT_STREQ("a \\\"quoted\\\" text", group.c_str());

    // Action
    const int start = matcher.start();

    // Assert
    EXPECT_EQ(1, start);

    // Action
    const BOOLEAN matched1 = Pattern::compile("[a-z]+").matcher("abc").matches();

    // Assert
    EXPECT_TRUE(matched1);

    // Action
    const BOOLEAN matched2 = Pattern::compile("[a-z]+").matcher("ab1").matches();

    // Assert
    EXPECT_FALSE(matched2);
}

/// The expected matches are those of `java.util.regex`
TEST(PatternTest, TranslatesTheClassesOfJava)
{
    struct Case {
        const char *regex;
        const char *text;
        BOOLEAN found;
    };
    const Case cases[] = {
        {"^\\S+$", "abc", TRUE},
        {"^\\S+$", "a c", FALSE},
        {"^\\D$", "x", TRUE},
        {"^\\D$", "7", FALSE},
        {"^\\W$", "-", TRUE},
        {"^\\W$", "_", FALSE},
        {"^a\\nb$", "a\nb", TRUE},
        {"^a\\tb$", "a\tb", TRUE},
        {"^a\\rb$", "a\rb", TRUE},
        {"^[\\d_]+$", "12_3", TRUE},
        {"^[\\d_]+$", "12a", FALSE},
        {"^[\\s,]$", "\t", TRUE},
        {"^[\\n\\t\\r]+$", "\r\n\t", TRUE},
        {"^[\\n\\t\\r]+$", "n", FALSE},
        {"^[\\.x]+$", "x.x", TRUE},
        {"^[\\.x]+$", "\\", FALSE}};

    for ( int i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++ ) {
        const Case &testCase = cases[i];

        // Action
        Matcher matcher =
            Pattern::compile(testCase.regex).matcher(testCase.text);

        // Assert
        EXPECT_EQ(testCase.found, matcher.find());
    }
}

TEST(PatternTest, InvalidExpressionIsRejected)
{
    // Action / Assert
    EXPECT_THROW(Pattern::compile("(a"), IllegalArgumentException);
    EXPECT_THROW(Pattern::compile("[a"), IllegalArgumentException);
}

TEST(PatternTest, CopiesShareTheExpression)
{
    // 1. Arrange
    Pattern letters = Pattern::compile("[a-z]+");
    const Pattern digits = Pattern::compile("[0-9]+");
    const Pattern copy(letters);

    // Action
    letters = digits;
    Matcher first = copy.matcher("12 ab 34 cd");
    Matcher second = letters.matcher("12 ab 34 cd");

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
    Matcher matcher = Pattern::compile("(a)").matcher("a");

    // Action / Assert
    EXPECT_THROW(matcher.group(), IllegalStateException);
    EXPECT_THROW(matcher.start(), IllegalStateException);
    EXPECT_THROW(matcher.end(), IllegalStateException);
    ASSERT_TRUE(matcher.find());
    EXPECT_STREQ("a", matcher.group(1).c_str());
    EXPECT_THROW(matcher.group(2), IndexOutOfBoundsException);
    EXPECT_THROW(matcher.group(-1), IndexOutOfBoundsException);
}

#ifndef VSDK_WITHOUT_EXCEPTIONS
/// The messages are the ones of `regcomp` of the C library of GNU
TEST(PatternTest, InvalidExpressionsHaveTheMessagesOfC)
{
    struct Case {
        const char *regex;
        const char *message;
    };
    const Case cases[] = {
        {"(a", "Unmatched ( or \\("},
        {"[a", "Unmatched [, [^, [:, [., or [="},
        {"[", "Invalid regular expression"},
        {"*a", "Invalid preceding regular expression"},
        {"a|+", "Invalid preceding regular expression"},
        {"a{2", "Unmatched \\{"},
        {"a{3,2}", "Invalid content of \\{\\}"},
        {"a{40000}", "Regular expression too big"},
        {"a\\", "Trailing backslash"},
        {"a\\1", "Invalid back reference"},
        {"[b-a]", "Invalid range end"},
        {"[[:x:]]", "Invalid character class name"},
        {"[[.ab.]]", "Invalid collation character"}};

    for ( int i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++ ) {
        const Case &testCase = cases[i];

        // Action
        String description;
        try {
            Pattern::compile(testCase.regex);
        }
        catch ( const PatternSyntaxException &problem ) {
            description = problem.getDescription();
        }

        // Assert
        const String expected = String("Invalid regular expression: ") + testCase.message;
        EXPECT_STREQ(expected.c_str(), description.c_str());
    }
}
#endif

/// The longest match at the leftmost place, and the groups of the C library of GNU
TEST(PatternTest, TheLongestMatchIsFound)
{
    struct Case {
        const char *regex;
        const char *text;
        const char *whole;
        const char *group;
    };
    const Case cases[] = {
        {"a|ab", "xab", "ab", ""},
        {"(a|ab)(c|bcd)", "abcd", "abcd", "a"},
        {"(a*)(a*)", "aaa", "aaa", "aaa"},
        {"(a|b)*", "abab", "abab", "b"},
        {"(a?)*", "aa", "aa", "a"},
        {"(b?)*+", "bb", "bb", ""},
        {"(a){2,3}", "aaaa", "aaa", "a"},
        {"x(y)?", "x", "x", ""},
        {"(ab)\\1", "aababab", "abab", "ab"},
        {"\\b(\\w+)$", "one two", "two", "two"}};

    for ( int i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++ ) {
        const Case &testCase = cases[i];

        // Action
        Matcher matcher = Pattern::compile(testCase.regex).matcher(testCase.text);

        // Assert
        ASSERT_TRUE(matcher.find());
        EXPECT_STREQ(testCase.whole, matcher.group().c_str());
        if ( matcher.groupCount() > 0 ) {
            EXPECT_STREQ(testCase.group, matcher.group(1).c_str());
        }
    }
}

/// The C library of GNU does not end with this expression
TEST(PatternTest, EmptyRepetitionsOfSeveralAlternativesEnd)
{
    // 1. Arrange
    Matcher matcher = Pattern::compile("(c*()|((?:|aa)+[\\w-]+[\\w-])a|b*)+").matcher("aaa_1");

    // Action / Assert
    ASSERT_TRUE(matcher.find());
    EXPECT_STREQ("aaa", matcher.group().c_str());
}

TEST(PatternTest, EmptyMatchesAdvance)
{
    // 1. Arrange
    const int starts[] = {0, 1, 3, 4};
    const int ends[] = {0, 3, 3, 4};
    Matcher matcher = Pattern::compile("a*").matcher("baac");

    // Action / Assert
    for ( int i = 0; i < 4; i++ ) {
        ASSERT_TRUE(matcher.find());
        EXPECT_EQ(starts[i], matcher.start());
        EXPECT_EQ(ends[i], matcher.end());
    }
    EXPECT_FALSE(matcher.find());
}

VITRAL_TEST_MAIN()
