#include <gtest/gtest.h>
#include <cstdlib>
#include <ctime>
#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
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
