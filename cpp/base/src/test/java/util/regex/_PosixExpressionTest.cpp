#include <cstring>

#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "java/util/regex/_PosixBracketElement.h"
#include "java/util/regex/_PosixExpression.h"
#include "java/util/regex/_PosixPath.h"

// The expected values are the ones of `regcomp` and `regexec` of the C library of GNU, in the locale `C`

using java::util::regex::_PosixBracketElement;
using java::util::regex::_PosixExpression;
using java::util::regex::_PosixGroups;
using java::util::regex::_PosixMatch;
using java::util::regex::_PosixNodeType;
using java::util::regex::_PosixPath;
using java::util::regex::_PosixState;

/// BORROW: `regexRef`: valid during the call; never deleted here.
/// BORROW (return): string constant, or null; never deleted by the caller.
static const char *
compile(_PosixExpression &expression, const char *regexRef)
{
    return expression.compile(regexRef, static_cast<int>(std::strlen(regexRef)));
}

TEST(_PosixExpressionTest, given_expressions_when_executing_then_thePlacesOfTheMatchAndOfTheFirstGroup)
{
    struct Case {
        const char *regex;
        const char *text;
        int begin;
        int end;
        int groupBegin;
        int groupEnd;
    };
    const Case cases[] = {
        {"\\<b", "ab b", 3, 4, -1, -1},
        {"a\\>", "ab a", 3, 4, -1, -1},
        {"\\`a", "aa", 0, 1, -1, -1},
        {"a\\'", "aba", 2, 3, -1, -1},
        {"\\Bb", "b ab", 3, 4, -1, -1},
        {"\\w+", "-a_9-", 1, 4, -1, -1},
        {"\\W+", "a -b", 1, 3, -1, -1},
        {"\\s+", "a \tb", 1, 3, -1, -1},
        {"\\S+", " ab ", 1, 3, -1, -1},
        {")", "a)", 1, 2, -1, -1},
        {"a})", "a})", 0, 3, -1, -1},
        {"a}+", "a}}", 0, 3, -1, -1},
        {"[[=b=]]", "ab", 1, 2, -1, -1},
        {"[[.-.]]", "a-", 1, 2, -1, -1},
        {"[[.a.]-c]+", "xabcd", 1, 4, -1, -1},
        {"[]a]+", "a]b", 0, 2, -1, -1},
        {"[^]a]+", "a]b", 2, 3, -1, -1},
        {"[%--]+", "&,-.", 0, 3, -1, -1},
        {"a{,2}", "aaa", 0, 2, -1, -1},
        {"a{2}{2}", "aaaaa", 0, 4, -1, -1},
        {"ba{0}b", "bb", 0, 2, -1, -1},
        {"(a){0}b", "ab", 1, 2, -1, -1},
        {"a{0,2}b", "aaab", 1, 4, -1, -1},
        {"a{1,}b", "aaab", 0, 4, -1, -1},
        {"a{2,4}", "aaaaa", 0, 4, -1, -1},
        {"(a|b)?\\1c", "bbc", 0, 3, 0, 1},
        {"(a)?\\1b", "aab", 0, 3, 0, 1},
        {"(a*)b\\1", "aabaa", 0, 5, 0, 2},
        {"(a|ab)(b*)\\2c", "abbbc", 0, 5, 0, 2},
        {"()a", "a", 0, 1, 0, 0},
        {"a|", "b", 0, 0, -1, -1},
        {"a\\{1", "a{1", 0, 3, -1, -1},
        {"(a)(b|b)\\1", "aba", 0, 3, 0, 1},
        {"a.+", "ba\n.", 1, 4, -1, -1}};

    for ( const Case &testCase : cases ) {
        // Arrange
        _PosixExpression expression;
        java::ArrayList<_PosixMatch> groups;

        // Action
        EXPECT_EQ(nullptr, compile(expression, testCase.regex)) << testCase.regex;
        const bool found =
            expression.execute(testCase.text, static_cast<int>(std::strlen(testCase.text)), 0, groups);

        // Assert
        ASSERT_TRUE(found) << testCase.regex;
        EXPECT_EQ(testCase.begin, groups.get(0).getBegin()) << testCase.regex;
        EXPECT_EQ(testCase.end, groups.get(0).getEnd()) << testCase.regex;
        if ( expression.getNumberOfGroups() > 0 ) {
            EXPECT_EQ(testCase.groupBegin, groups.get(1).getBegin()) << testCase.regex;
            EXPECT_EQ(testCase.groupEnd, groups.get(1).getEnd()) << testCase.regex;
        }
    }
}

TEST(_PosixExpressionTest, given_wrongExpressions_when_compiling_then_theMessagesOfC)
{
    struct Case {
        const char *regex;
        const char *message;
    };
    const Case cases[] = {
        {"[a-c-e]", "Invalid range end"},
        {"[[", "Unmatched [, [^, [:, [., or [="},
        {"[[.a", "Unmatched [, [^, [:, [., or [="},
        {"[a", "Unmatched [, [^, [:, [., or [="},
        {"[a-", "Unmatched [, [^, [:, [., or [="},
        {"[", "Invalid regular expression"},
        {"[a-[:digit:]]", "Invalid range end"},
        {"[a-[.ab.]]", "Invalid collation character"},
        {"[[.ab.]-c]", "Invalid collation character"},
        {"[[:alpha:]-z]", "Invalid range end"},
        {"[z-a]", "Invalid range end"},
        {"[[.012345678901234567890123456789012345.]]", "Unmatched [, [^, [:, [., or [="},
        {"a{}", "Invalid content of \\{\\}"},
        {"[a-b", "Unmatched [, [^, [:, [., or [="},
        {"[[:digit:]", "Unmatched [, [^, [:, [., or [="},
        {"a{x}", "Invalid content of \\{\\}"},
        {"a{1,x}", "Invalid content of \\{\\}"},
        {"a{1", "Unmatched \\{"},
        {"a{1,", "Unmatched \\{"},
        {"(a)|b\\1", "Invalid back reference"},
        {"^*a", "Invalid preceding regular expression"},
        {"a|*b", "Invalid preceding regular expression"},
        {"(*a)", "Invalid preceding regular expression"}};

    for ( const Case &testCase : cases ) {
        _PosixExpression expression;
        EXPECT_STREQ(testCase.message, compile(expression, testCase.regex)) << testCase.regex;
    }
}

TEST(_PosixExpressionTest, given_theClasses_when_executing_then_theCharactersOfTheLocaleC)
{
    struct Case {
        const char *regex;
        int count;
        int sum;
    };
    const Case cases[] = {
        {"[[:alnum:]]", 62, 5387},
        {"[[:alpha:]]", 52, 4862},
        {"[[:blank:]]", 2, 41},
        {"[[:cntrl:]]", 32, 623},
        {"[[:digit:]]", 10, 525},
        {"[[:graph:]]", 94, 7473},
        {"[[:lower:]]", 26, 2847},
        {"[[:print:]]", 95, 7505},
        {"[[:punct:]]", 32, 2086},
        {"[[:space:]]", 6, 87},
        {"[[:upper:]]", 26, 2015},
        {"[[:xdigit:]]", 22, 1527}};

    for ( const Case &testCase : cases ) {
        // Arrange
        _PosixExpression expression;
        ASSERT_EQ(nullptr, compile(expression, testCase.regex));
        int count = 0;
        int sum = 0;

        // Action
        for ( int character = 1; character < 256; character++ ) {
            const char text = static_cast<char>(character);
            java::ArrayList<_PosixMatch> groups;
            if ( expression.execute(&text, 1, 0, groups) ) {
                count++;
                sum += character;
            }
        }

        // Assert
        EXPECT_EQ(testCase.count, count) << testCase.regex;
        EXPECT_EQ(testCase.sum, sum) << testCase.regex;
    }
}

/// The limits of the following tests are the ones of this library
TEST(_PosixExpressionTest, given_tooManyGroupsInsideOtherOnes_when_compiling_then_memoryExhausted)
{
    java::StringBuilder deep;
    for ( int i = 0; i < 1001; i++ ) {
        deep.append('(');
    }
    _PosixExpression expression;
    EXPECT_STREQ("Memory exhausted", compile(expression, deep.toString().c_str()));
}

TEST(_PosixExpressionTest, given_tooManyCopies_when_compiling_then_memoryExhausted)
{
    _PosixExpression expression;
    EXPECT_STREQ("Memory exhausted", compile(expression, "(a{2300}){2200}{2}"));
}

TEST(_PosixExpressionTest, given_tooManyCopiesForOneMoreElement_when_compiling_then_memoryExhausted)
{
    _PosixExpression expression;
    EXPECT_STREQ("Memory exhausted", compile(expression, "(a{2300}){2200}+"));
}

TEST(_PosixExpressionTest, given_tooManyOptionalCopies_when_compiling_then_memoryExhausted)
{
    _PosixExpression expression;
    EXPECT_STREQ("Memory exhausted", compile(expression, "(a{2300}){2200}{0,2}"));
}

TEST(_PosixExpressionTest, given_aPlaceInTheText_when_executing_then_theAnchorsSeeTheCharactersBefore)
{
    // Arrange
    _PosixExpression first;
    _PosixExpression word;
    java::ArrayList<_PosixMatch> groups;
    ASSERT_EQ(nullptr, compile(first, "^a"));
    ASSERT_EQ(nullptr, compile(word, "\\<a"));

    // Action, Assert
    EXPECT_FALSE(first.execute("aa a", 4, 1, groups));
    ASSERT_TRUE(word.execute("aa a", 4, 1, groups));
    EXPECT_EQ(3, groups.get(0).getBegin());
}

TEST(_PosixPathTest, given_paths_when_comparing_then_equalWithTheSameStatePositionAndGroups)
{
    // Arrange
    _PosixGroups groups(1);
    _PosixGroups otherGroups(1);
    otherGroups.update(_PosixState(_PosixNodeType::OpenGroup, 1, false), 3);
    const _PosixPath path(2, 5, groups);

    // Action, Assert
    EXPECT_TRUE(path.equals(_PosixPath(2, 5, groups)));
    EXPECT_EQ(path.hashCode(), _PosixPath(2, 5, groups).hashCode());
    EXPECT_FALSE(path.equals(_PosixPath(1, 5, groups)));
    EXPECT_FALSE(path.equals(_PosixPath(2, 4, groups)));
    EXPECT_FALSE(path.equals(_PosixPath(2, 5, otherGroups)));
    EXPECT_EQ(-1, path.getGroups().getPlaces().get(1).getBegin());
    EXPECT_EQ(3, otherGroups.getPlaces().get(1).getBegin());
}

TEST(_PosixBracketElementTest, given_aFullName_when_adding_then_itDoesNotChange)
{
    // Arrange
    _PosixBracketElement element;
    for ( int i = 0; i < _PosixBracketElement::MAXIMUM_LENGTH; i++ ) {
        EXPECT_TRUE(element.add('a'));
    }

    // Action, Assert
    EXPECT_FALSE(element.add('b'));
    EXPECT_EQ(_PosixBracketElement::MAXIMUM_LENGTH, element.getLength());
    EXPECT_EQ('a', element.getCharacter(_PosixBracketElement::MAXIMUM_LENGTH - 1));
}
