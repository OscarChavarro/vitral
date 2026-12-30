#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include <stdlib.h>
#include <time.h>
#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/text/DecimalFormat.h"
#include "java/text/ParseException.h"
#include "java/text/SimpleDateFormat.h"

// The expected values are the ones that JDK 17 gives

static String
decimal(const char *patternRef, double value)
{
    return DecimalFormat(patternRef).format(value);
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
    EXPECT_STREQ("NaN", decimal("0", Double::NaN).c_str());
    EXPECT_STREQ("-\xE2\x88\x9E", decimal("0", -Double::POSITIVE_INFINITY).c_str());
    EXPECT_STREQ("-1,234,567,890,123.0", DecimalFormat("#,##0.0").format(-VSDK_LL(1234567890123)).c_str());
    EXPECT_STREQ("0.333", DecimalFormat().format(1.0 / 3.0).c_str());
}

TEST(DecimalFormatTest, given_badPatterns_when_constructing_then_illegalArgumentException)
{
    const char *const patterns[] = {"#,", "0#", "0.#0", "#0#", "0,", "0.0.0", "0%"};
    for ( int i = 0; i < 7; i++ ) {
        EXPECT_THROW(DecimalFormat format(patterns[i]), IllegalArgumentException);
    }
}

TEST(DecimalFormatTest, given_aField_when_formatting_then_itsPlace)
{
    StringBuffer out("xy");
    FieldPosition integer(DecimalFormat::INTEGER_FIELD);
    FieldPosition fraction(DecimalFormat::FRACTION_FIELD);
    DecimalFormat("#,##0.0#").format(-1234.5, out, integer);
    EXPECT_STREQ("xy-1,234.5", out.toString().c_str());
    EXPECT_EQ(3, integer.getBeginIndex());
    EXPECT_EQ(8, integer.getEndIndex());
    StringBuffer out2("xy");
    DecimalFormat("#,##0.0#").format(0.25, out2, fraction);
    EXPECT_EQ(4, fraction.getBeginIndex());
    EXPECT_EQ(6, fraction.getEndIndex());
}

/**
The local time of the tests of this program is UTC.
*/
class SimpleDateFormatTest {
  public:
    SimpleDateFormatTest()
    {
        static char zone[] = "TZ=UTC";
        putenv(zone);
        tzset();
    }

    static String
    write(const char *patternRef)
    {
        return SimpleDateFormat(patternRef).format(Date(VSDK_LL(1234567890123)));
    }

    static long long
    read(const char *patternRef, const char *textRef)
    {
        return SimpleDateFormat(patternRef).parse(textRef).getTime();
    }

#ifndef VSDK_WITHOUT_EXCEPTIONS
    /// @return the place of the error
    static int
    errorOf(const char *patternRef, const char *textRef)
    {
        try {
            SimpleDateFormat(patternRef).parse(textRef);
        }
        catch ( const ParseException &problem ) {
            return problem.getErrorOffset();
        }
        return -1;
    }
#endif
};

TEST_F(SimpleDateFormatTest, given_patterns_when_formatting_then_asInJava)
{
    EXPECT_STREQ("2009-02-13T23:31:30.123", write("yyyy-MM-dd'T'HH:mm:ss.SSS").c_str());
    EXPECT_STREQ("09 2009 02009", write("yy y yyyyy").c_str());
    EXPECT_STREQ("2 Feb February", write("M MMM MMMM").c_str());
    EXPECT_STREQ("013 123 0123", write("ddd S SSSS").c_str());
    EXPECT_STREQ("'09' o'clock", write("''yy'' 'o''clock'").c_str());
    EXPECT_THROW(SimpleDateFormat("'a"), IllegalArgumentException);
    EXPECT_THROW(SimpleDateFormat("x"), IllegalArgumentException);
}

TEST_F(SimpleDateFormatTest, given_texts_when_parsing_then_asInJava)
{
    EXPECT_EQ(VSDK_LL(1234483200000), read("yyyy-MM-dd", " 2009-02-13"));
    EXPECT_EQ(VSDK_LL(1233619200000), read("yyyy-MM-dd", "2009-2-3xx"));
    EXPECT_EQ(VSDK_LL(1267920000000), read("yyyy-MM-dd", "2009-14-35"));
    EXPECT_EQ(VSDK_LL(1234483200000), read("yyyyMMdd", "20090213"));
    EXPECT_EQ(VSDK_LL(1230768000000), read("yy", "09"));
    EXPECT_EQ(VSDK_LL(915148800000), read("yy", "99"));
    EXPECT_EQ(VSDK_LL(3723004), read("HH:mm:ss.SSS", "01:02:03.4"));
    EXPECT_EQ(VSDK_LL(1233446400000), read("yyyy MMM", "2009 FEBRUARY"));
#ifndef VSDK_WITHOUT_EXCEPTIONS
    EXPECT_EQ(7, errorOf("yyyy-MM-dd", "2009-02"));
    EXPECT_EQ(0, errorOf("yyyy-MM-dd", "x"));
#endif
}

/// The blanks before a number take places of its field
TEST_F(SimpleDateFormatTest, given_fieldsWithoutSeparators_when_parsing_then_asInJava)
{
    EXPECT_EQ(VSDK_LL(664848000000), read("yyMMdd", "91 1026"));
    EXPECT_EQ(-VSDK_LL(55828477334000), read("yyyyMMddHHmmss", "201-11224025746"));
    EXPECT_EQ(VSDK_LL(1234483200000), read("yyyyMMdd", "2009 213"));
    EXPECT_EQ(VSDK_LL(1234483200000), read("yyyyMMMdd", "2009Feb13"));
    EXPECT_EQ(VSDK_LL(1223856000000), read("yyyyMMdd", "2009-213"));
    EXPECT_EQ(VSDK_LL(3720000), read("HHmm", "1 2 3"));
#ifndef VSDK_WITHOUT_EXCEPTIONS
    EXPECT_EQ(2, errorOf("dMMM", "4 Feb"));
    EXPECT_EQ(3, errorOf("d MMM", "4  Feb"));
    EXPECT_EQ(4, errorOf("yyyyMM", "2009 "));
    EXPECT_EQ(6, errorOf("yyyyMMdd", "200902"));
#endif
}

VITRAL_TEST_MAIN()
