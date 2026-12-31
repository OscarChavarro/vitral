#include <gtest/gtest.h>
#include <cstdlib>
#include <ctime>
#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Integer.h"
#include "java/text/DecimalFormat.h"
#include "java/text/ParseException.h"
#include "java/text/SimpleDateFormat.h"

// The expected values are the ones that JDK 17 gives

static java::String
decimal(const char *patternRef, double value)
{
    return java::DecimalFormat(patternRef).format(value);
}

TEST(DecimalFormatTest, given_patterns_when_formatting_then_asInJava)
{
    EXPECT_STREQ("0.12", decimal("0.00", 0.125).c_str());
    EXPECT_STREQ("0.38", decimal("0.00", 0.375).c_str());
    EXPECT_STREQ("-0.00", decimal("0.00", -0.001).c_str());
    EXPECT_STREQ("0.1", decimal("0.0", 0.15).c_str());
    EXPECT_STREQ("1,234,567.89", decimal("#,##0.00", 1234567.891).c_str());
    EXPECT_STREQ("99,999,999,999,999,990,000,000", decimal("#,##0", 1e23).c_str());
    EXPECT_STREQ("01.5", decimal("00.0", 1.5).c_str());
    EXPECT_STREQ(".5", decimal(".##", 0.5).c_str());
    EXPECT_STREQ("2.", decimal("0.", 2.5).c_str());
    EXPECT_STREQ(".0000001", decimal("", 1e-7).c_str());
    EXPECT_STREQ("1,2,3,4,5,6,7.9", decimal("##,#0,0.0", 1234567.891).c_str());
    EXPECT_STREQ("NaN", decimal("0", java::Double::NaN).c_str());
    EXPECT_STREQ("-\xE2\x88\x9E", decimal("0", -java::Double::POSITIVE_INFINITY).c_str());
    EXPECT_STREQ("-1,234,567,890,123.0", java::DecimalFormat("#,##0.0").format(-1234567890123LL).c_str());
    EXPECT_STREQ("0.333", java::DecimalFormat().format(1.0 / 3.0).c_str());
}

TEST(DecimalFormatTest, given_badPatterns_when_constructing_then_illegalArgumentException)
{
    const char *const patterns[] = {"#,", "0#", "0.#0", "#0#", "0,", "0.0.0", "0%"};
    for ( int i = 0; i < 7; i++ ) {
        EXPECT_THROW(java::DecimalFormat format(patterns[i]), java::IllegalArgumentException) << patterns[i];
    }
}

TEST(DecimalFormatTest, given_aField_when_formatting_then_itsPlace)
{
    java::StringBuffer out("xy");
    java::FieldPosition integer(java::DecimalFormat::INTEGER_FIELD);
    java::FieldPosition fraction(java::DecimalFormat::FRACTION_FIELD);
    java::DecimalFormat("#,##0.0#").format(-1234.5, out, integer);
    EXPECT_STREQ("xy-1,234.5", out.toString().c_str());
    EXPECT_EQ(3, integer.getBeginIndex());
    EXPECT_EQ(8, integer.getEndIndex());
    java::StringBuffer out2("xy");
    java::DecimalFormat("#,##0.0#").format(0.25, out2, fraction);
    EXPECT_EQ(4, fraction.getBeginIndex());
    EXPECT_EQ(6, fraction.getEndIndex());
}

/**
The local time of these tests is UTC.
*/
class SimpleDateFormatTest : public ::testing::Test {
  protected:
    void
    SetUp() override
    {
        setenv("TZ", "UTC", 1);
        tzset();
    }

    void
    TearDown() override
    {
        unsetenv("TZ");
        tzset();
    }

    static java::String
    write(const char *patternRef)
    {
        return java::SimpleDateFormat(patternRef).format(java::Date(1234567890123LL));
    }

    static long long
    read(const char *patternRef, const char *textRef)
    {
        return java::SimpleDateFormat(patternRef).parse(textRef).getTime();
    }

    /// @return the place of the error
    static int
    errorOf(const char *patternRef, const char *textRef)
    {
        try {
            java::SimpleDateFormat(patternRef).parse(textRef);
        }
        catch ( const java::ParseException &problem ) {
            return problem.getErrorOffset();
        }
        return -1;
    }
};

TEST_F(SimpleDateFormatTest, given_patterns_when_formatting_then_asInJava)
{
    EXPECT_STREQ("2009-02-13T23:31:30.123", write("yyyy-MM-dd'T'HH:mm:ss.SSS").c_str());
    EXPECT_STREQ("09 2009 02009", write("yy y yyyyy").c_str());
    EXPECT_STREQ("2 Feb February", write("M MMM MMMM").c_str());
    EXPECT_STREQ("013 123 0123", write("ddd S SSSS").c_str());
    EXPECT_STREQ("'09' o'clock", write("''yy'' 'o''clock'").c_str());
    EXPECT_THROW(java::SimpleDateFormat("'a"), java::IllegalArgumentException);
    EXPECT_THROW(java::SimpleDateFormat("x"), java::IllegalArgumentException);
}

TEST_F(SimpleDateFormatTest, given_texts_when_parsing_then_asInJava)
{
    EXPECT_EQ(1234483200000LL, read("yyyy-MM-dd", " 2009-02-13"));
    EXPECT_EQ(1233619200000LL, read("yyyy-MM-dd", "2009-2-3xx"));
    EXPECT_EQ(1267920000000LL, read("yyyy-MM-dd", "2009-14-35"));
    EXPECT_EQ(1234483200000LL, read("yyyyMMdd", "20090213"));
    EXPECT_EQ(1230768000000LL, read("yy", "09"));
    EXPECT_EQ(915148800000LL, read("yy", "99"));
    EXPECT_EQ(3723004LL, read("HH:mm:ss.SSS", "01:02:03.4"));
    EXPECT_EQ(1233446400000LL, read("yyyy MMM", "2009 FEBRUARY"));
    EXPECT_EQ(7, errorOf("yyyy-MM-dd", "2009-02"));
    EXPECT_EQ(0, errorOf("yyyy-MM-dd", "x"));
}

/// The fields of Java have 32 bits
TEST_F(SimpleDateFormatTest, given_numbersThatAreTooLarge_when_parsing_then_asInJava)
{
    struct Case {
        /// BORROW: string constant; never deleted.
        const char *textRef;
        long long value;
    };
    const Case cases[] = {
        {"2147483648", -2147483648LL},
        {"99999999999", 1215752191LL},
        {"-99999999999", -1215752191LL},
        {"9223372036854775807", -1LL},
        {"9223372036854775808", 2147483647LL},
        {"-9223372036854775808", 0LL},
        {"-9223372036854775809", -2147483648LL},
        {"99999999999999999999", 2147483647LL},
        {"-99999999999999999999", -2147483648LL},
    };
    for ( const Case &item : cases ) {
        EXPECT_EQ(item.value, read("S", item.textRef)) << item.textRef;
        EXPECT_EQ(item.value * 1000, read("s", item.textRef)) << item.textRef;
    }
    EXPECT_EQ(60000LL, read("m", "4294967297"));
    EXPECT_EQ(7200000LL, read("H", "4294967298"));
    EXPECT_EQ(86400000LL, read("d", "4294967298"));
    EXPECT_EQ(2678400000LL, read("M", "4294967298"));
    EXPECT_EQ(1262304000000LL, read("yyyy", "4294969306"));
}

/// The blanks before a number take places of its field
TEST_F(SimpleDateFormatTest, given_fieldsWithoutSeparators_when_parsing_then_asInJava)
{
    EXPECT_EQ(664848000000LL, read("yyMMdd", "91 1026"));
    EXPECT_EQ(-55828477334000LL, read("yyyyMMddHHmmss", "201-11224025746"));
    EXPECT_EQ(1234483200000LL, read("yyyyMMdd", "2009 213"));
    EXPECT_EQ(1234483200000LL, read("yyyyMMMdd", "2009Feb13"));
    EXPECT_EQ(1223856000000LL, read("yyyyMMdd", "2009-213"));
    EXPECT_EQ(3720000LL, read("HHmm", "1 2 3"));
    EXPECT_EQ(2, errorOf("dMMM", "4 Feb"));
    EXPECT_EQ(3, errorOf("d MMM", "4  Feb"));
    EXPECT_EQ(4, errorOf("yyyyMM", "2009 "));
    EXPECT_EQ(6, errorOf("yyyyMMdd", "200902"));
}

TEST(DecimalFormatTest, given_zeros_when_formatting_then_asInJava)
{
    struct Case {
        const char *pattern;
        const char *zero;
        const char *integer;
    };
    const Case cases[] = {
        {"#", "0", "0"}, {"0", "0", "0"}, {"0.00", "0.00", "0.00"}, {"#.##", "0", "0"}, {".00", ".00", ".00"},
        {"#.00", ".00", ".00"}, {"0.", "0.", "0."}, {".", "0.", "0."}, {"#,##0.###", "0", "0"}, {"00", "00", "00"}};
    for ( const Case &testCase : cases ) {
        const java::DecimalFormat format(testCase.pattern);
        EXPECT_STREQ(testCase.zero, format.format(0.0).c_str()) << testCase.pattern;
        EXPECT_STREQ((java::String("-") + testCase.zero).c_str(), format.format(-0.0).c_str()) << testCase.pattern;
        EXPECT_STREQ(testCase.integer, format.format(0).c_str()) << testCase.pattern;
    }
}

TEST(DecimalFormatTest, given_theDigitsOfTheFraction_when_formatting_then_asInJava)
{
    EXPECT_STREQ("1.10", decimal("0.00#", 1.1004).c_str());
    EXPECT_STREQ("1.500", decimal("0.000", 1.5).c_str());
    EXPECT_STREQ("12.000", decimal("0.000", 12.0).c_str());
    EXPECT_STREQ("0", decimal("#.###", 0.0004).c_str());
    EXPECT_STREQ("0.0", decimal("0.0#", 1e-5).c_str());
    EXPECT_STREQ("10.0", decimal("0.0", 9.99).c_str());
    EXPECT_STREQ("7.00", java::DecimalFormat("0.00").format(7L).c_str());
    EXPECT_STREQ("-12", java::DecimalFormat("#").format(-12).c_str());
    EXPECT_STREQ("-9,223,372,036,854,775,808",
        java::DecimalFormat("#,##0").format(-9223372036854775807LL - 1).c_str());
}

TEST(DecimalFormatTest, given_badPatterns_when_constructing_then_theMessagesOfJava)
{
    struct Case {
        /// BORROW: string constants; never deleted.
        const char *patternRef;
        const char *messageRef;
    };
    const Case cases[] = {
        {"0.0,", "Malformed pattern \"0.0,\""},
        {"#,##0.0,", "Malformed pattern \"#,##0.0,\""},
        {"0.,0", "Malformed pattern \"0.,0\""},
        {"0,.0", "Malformed pattern \"0,.0\""},
        {"0.,.", "Multiple decimal separators in pattern \"0.,.\""},
        {".0,.", "Multiple decimal separators in pattern \".0,.\""},
        {"0.,#0", "Unexpected '0' in pattern \"0.,#0\""},
    };
    for ( const Case &item : cases ) {
        try {
            const java::DecimalFormat format(item.patternRef);
            ADD_FAILURE() << item.patternRef;
        }
        catch ( const java::IllegalArgumentException &problem ) {
            EXPECT_STREQ(item.messageRef, problem.getMessage().c_str());
        }
    }
}

TEST(DecimalFormatTest, given_numbersThatAreNotFinite_when_formattingWithAField_then_itsPlace)
{
    struct Case {
        double number;
        int field;
        int begin;
        int end;
    };
    const double infinity = java::Double::POSITIVE_INFINITY;
    // Java counts the infinity as one character, and here it has three bytes
    const Case cases[] = {
        {java::Double::NaN, 0, 2, 5}, {java::Double::NaN, 1, 0, 0}, {-infinity, 0, 3, 6}, {infinity, 0, 2, 5},
        {infinity, 1, 0, 0}};
    for ( const Case &testCase : cases ) {
        java::StringBuffer out("xy");
        java::FieldPosition position(testCase.field);
        java::DecimalFormat("0").format(testCase.number, out, position);
        EXPECT_EQ(testCase.begin, position.getBeginIndex()) << testCase.number;
        EXPECT_EQ(testCase.end, position.getEndIndex()) << testCase.number;
    }
}

TEST_F(SimpleDateFormatTest, given_instantsBefore1970_when_formatting_then_asInJava)
{
    const java::SimpleDateFormat format("yyyy-MM-dd HH:mm:ss.SSS");
    EXPECT_STREQ("1969-12-31 23:59:59.999", format.format(java::Date(-1)).c_str());
    EXPECT_STREQ("1969-12-31 23:59:59.000", format.format(java::Date(-1000)).c_str());
    EXPECT_STREQ("69", java::SimpleDateFormat("yy").format(java::Date(-1)).c_str());
}

TEST_F(SimpleDateFormatTest, given_quotesInThePattern_when_parsing_then_asInJava)
{
    EXPECT_EQ(1230768000000LL, read("''yy''", "'09'"));
    EXPECT_EQ(1230768000000LL, read("yyyy'y''s'", "2009y's"));
    EXPECT_EQ(1230793200000LL, read("yyyy'T'HH", "2009T07"));
    EXPECT_EQ(4, errorOf("yyyy'T'HH", "2009x07"));
    EXPECT_EQ(5, errorOf("yyyy MMM", "2009 Foo"));
    EXPECT_EQ(1241136000000LL, read("yyyy MMMM", "2009 May 3"));
}

/**
The century of two digits starts 80 years ago, this same day: the year of that
day is of the next century when the date is before.
*/
TEST_F(SimpleDateFormatTest, given_theFirstYearOfTheCentury_when_parsing_then_noDateIsMoreThan80YearsOld)
{
    // Arrange
    const long long day = 24LL * 60 * 60 * 1000;
    const java::Date now;
    const int firstYear = java::Integer::parseInt(java::SimpleDateFormat("yyyy").format(now)) - 80;
    const java::String twoDigits = java::String::valueOf(100 + firstYear % 100).substring(1);
    const java::SimpleDateFormat format("yyMMdd");
    const java::SimpleDateFormat dayFormat("MMdd");

    // Action
    const java::String yesterday = dayFormat.format(java::Date(now.getTime() - 2 * day));
    const java::String tomorrow = dayFormat.format(java::Date(now.getTime() + 2 * day));
    const java::String early = java::SimpleDateFormat("yyyy").format(format.parse(twoDigits + yesterday));
    const java::String late = java::SimpleDateFormat("yyyy").format(format.parse(twoDigits + tomorrow));

    // Assert: near the change of the year the days are of other years
    if ( yesterday.compareTo(tomorrow) < 0 ) {
        EXPECT_EQ(firstYear + 100, java::Integer::parseInt(early));
        EXPECT_EQ(firstYear, java::Integer::parseInt(late));
    }
    else {
        EXPECT_TRUE(java::Integer::parseInt(early) % 100 == firstYear % 100);
        EXPECT_TRUE(java::Integer::parseInt(late) % 100 == firstYear % 100);
    }
}

/// The rules of New York: a time that does not exist, and one that happens twice
TEST_F(SimpleDateFormatTest, given_theChangesOfTheClocks_when_parsing_then_asInJava)
{
    setenv("TZ", "EST5EDT,M3.2.0,M11.1.0", 1);
    tzset();
    EXPECT_EQ(1772955000000LL, read("yyyy-MM-dd HH:mm", "2026-03-08 02:30"));
    EXPECT_EQ(1772955000000LL, read("yyyy-MM-dd HH:mm", "2026-03-08 03:30"));
    EXPECT_EQ(1793514600000LL, read("yyyy-MM-dd HH:mm", "2026-11-01 01:30"));
    EXPECT_EQ(1782921600000LL, read("yyyy-MM-dd HH:mm", "2026-07-01 12:00"));
}
