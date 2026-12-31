#include <gtest/gtest.h>
#include "java/lang/IllegalStateException.h"
#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "java/util/regex/Matcher.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/regex/Pattern.h"
#include "java/util/regex/PatternSyntaxException.h"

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

    for ( const Case &testCase : cases ) {
        // Action
        java::String description;
        try {
            Pattern::compile(testCase.regex);
        }
        catch ( const java::util::regex::PatternSyntaxException &problem ) {
            description = problem.getDescription();
        }

        // Assert
        const java::String expected = java::String("Invalid regular expression: ") + testCase.message;
        EXPECT_STREQ(expected.c_str(), description.c_str()) << testCase.regex;
    }
}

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

    for ( const Case &testCase : cases ) {
        // Action
        Matcher matcher = Pattern::compile(testCase.regex).matcher(testCase.text);

        // Assert
        ASSERT_TRUE(matcher.find()) << testCase.regex;
        EXPECT_STREQ(testCase.whole, matcher.group().c_str()) << testCase.regex;
        if ( matcher.groupCount() > 0 ) {
            EXPECT_STREQ(testCase.group, matcher.group(1).c_str()) << testCase.regex;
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

/// The places are the ones of `java.util.regex`, or the first line of the message of the exception
TEST(PatternTest, given_expressionsOfJava_when_finding_then_thePlacesOfAllTheMatches)
{
    struct Case {
        const char *regex;
        const char *text;
        const char *places;
    };
    const Case cases[] = {
        {"\\<a", "a <a", "[2,4)"},
        {"a\\>", "a a>", "[2,4)"},
        {"\\'a", "a 'a", "[2,4)"},
        {"\\`a", "a `a", "[2,4)"},
        {"\\bab", "abab ab", "[0,2)[5,7)"},
        {"\\Bb", "ab b", "[1,2)"},
        {"\\B", "ab", "[1,1)"},
        {"\\B", "", "[0,0)"},
        {"\\f", "f\f", "[1,2)"},
        {"\\a", "a\a", "[1,2)"},
        {"\\e", "e\x1B", "[1,2)"},
        {"[\\f\\a\\e]", "fae\f\a\x1B", "[3,4)[4,5)[5,6)"},
        {"\\Aa", "aAa", "[0,1)"},
        {"a\\z", "aza", "[2,3)"},
        {"a\\q", "aq", "Illegal/unsupported escape sequence near index 2"},
        {"\\y", "y", "Illegal/unsupported escape sequence near index 1"},
        {"[a\\]b]", "a]b", "[0,1)[1,2)[2,3)"},
        {"[a\\]b]", "xb]", "[1,2)[2,3)"},
        {"[\\^a]", "^ab", "[0,1)[1,2)"},
        {"[a\\-z]", "a-mz", "[0,1)[1,2)[3,4)"},
        {"[\\[.x]", "[.x", "[0,1)[1,2)[2,3)"},
        {"[\\]]", "]", "[0,1)"},
        {"[+\\--9]", "+,-.5", "[0,1)[2,3)[3,4)[4,5)"},
        {"[\\[:a:]", "[:a", "[0,1)[1,2)[2,3)"},
        {"[\\S]", "a S", "[0,1)[2,3)"},
        {"[\\D]", "1D", "[1,2)"},
        {"[\\W]", "aW-", "[2,3)"},
        {"[\\q]", "q", "Illegal/unsupported escape sequence near index 2"},
        {"[\\b]", "b", "Illegal/unsupported escape sequence near index 2"},
        {"[\\-]", "-", "[0,1)"},
        {"[\\\\]", "\\", "[0,1)"},
        {"a.b", "a\nb a\rb axb", "[8,11)"},
        {"a)", "a)", "Unmatched closing ')' near index 0"},
        {"(a))b", "a)b", "Unmatched closing ')' near index 2"},
        {")", ")", "Unmatched closing ')'"},
        {"a\\)", "a)", "[0,2)"},
        {"[)]", ")", "[0,1)"},
        {"(?:a)(b)\\1", "abb aba", "[0,3)"},
        {"(?:x)(a)(?:y)(b)\\2", "xaybb", "[0,5)"},
        {"}", "}", "[0,1)"},
        {"^a", "aa", "[0,1)"},
        {"(a)?\\1b", "aab b", "[0,3)"},
        {"\\{\\}\\*\\.\\|", "{}*.|", "[0,5)"},
        {"\\-\\/\\\"\\:", "-/\":", "[0,4)"},
        {"\\_", "_", "[0,1)"}};

    for ( const Case &testCase : cases ) {
        // Action
        java::StringBuilder places;
        try {
            Matcher matcher = Pattern::compile(testCase.regex).matcher(testCase.text);
            while ( matcher.find() ) {
                places.append('[').append(matcher.start()).append(',').append(matcher.end()).append(')');
            }
        }
        catch ( const java::util::regex::PatternSyntaxException &problem ) {
            const java::String message = problem.getMessage();
            places.append(message.substring(0, message.indexOf('\n')));
        }

        // Assert
        EXPECT_STREQ(testCase.places, places.toString().c_str()) << testCase.regex << " in " << testCase.text;
    }
}

TEST(PatternTest, given_aWrongExpression_when_compiling_then_theExceptionHasItsPlace)
{
    try {
        Pattern::compile("ab\\y");
        FAIL();
    }
    catch ( const java::util::regex::PatternSyntaxException &problem ) {
        EXPECT_EQ(3, problem.getIndex());
        EXPECT_STREQ("ab\\y", problem.getPattern().c_str());
        EXPECT_STREQ("Illegal/unsupported escape sequence", problem.getDescription().c_str());
    }
}
