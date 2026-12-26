#include <clocale>
#include <cmath>
#include <cstring>

#include <gtest/gtest.h>

#include "jackson/databind/ObjectMapper.h"
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/json/JsonWriter.h"

using jackson::databind::JsonNode;

namespace {

java::String rewrite(const char *text)
{
    jackson::databind::ObjectMapper mapper;
    return JsonWriter::toString(mapper.readTree(text));
}

}

TEST(JsonWriterTest, given_aDocument_when_itIsReadAndWritten_then_itIsTheSameInOneLine)
{
    EXPECT_STREQ("{\"a\":[1,-2,true,false,null],\"b\":{\"c\":\"d\"},\"e\":[],\"f\":{}}",
        rewrite("{ \"a\": [1, -2, true, false, null],\n \"b\": {\"c\": \"d\"}, \"e\": [], \"f\": {} }").c_str());
    EXPECT_STREQ("9007199254740993", rewrite("9007199254740993").c_str());
}

TEST(JsonWriterTest, given_specialCharacters_when_written_then_theyAreEscaped)
{
    EXPECT_STREQ("\"\\\"\\\\/\\b\\f\\n\\r\\t\\u0001\\u007f\"",
        JsonWriter::toString(JsonNode::newString("\"\\/\b\f\n\r\t\x01\x7f")).c_str());
    EXPECT_STREQ("{\"a\\nb\":1}", rewrite("{\"a\\nb\":1}").c_str());
}

TEST(JsonWriterTest, given_utf8Text_when_written_then_itIsKept)
{
    // 2, 3 and 4 bytes
    const char *const TEXT = "\"\xC3\xB1 \xE4\xB8\x96 \xF0\x9F\x98\x80\"";
    EXPECT_STREQ(TEXT, rewrite(TEXT).c_str());
}

TEST(JsonWriterTest, given_bytesThatAreNotUtf8_when_written_then_theyAreReplaced)
{
    // A latin1 letter, an overlong form, a surrogate and a cut character
    EXPECT_STREQ("\"\xEF\xBF\xBDo\"", JsonWriter::toString(JsonNode::newString("\xF1o")).c_str());
    EXPECT_STREQ("\"\xEF\xBF\xBD\xEF\xBF\xBD\"",
        JsonWriter::toString(JsonNode::newString("\xC0\xAF")).c_str());
    EXPECT_STREQ("\"\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD\"",
        JsonWriter::toString(JsonNode::newString("\xED\xA0\x80")).c_str());
    EXPECT_STREQ("\"\xEF\xBF\xBD\xEF\xBF\xBD\"",
        JsonWriter::toString(JsonNode::newString("\xE4\xB8")).c_str());
}

TEST(JsonWriterTest, given_doubles_when_theyAreWrittenAndRead_then_theyAreTheSame)
{
    // 1. Arrange
    const double values[] = {0.1, 1.0 / 3.0, 1.0, -0.0, 1e21, 1e-7, 123456789.0, 5e-324,
        1.7976931348623157e308, 2.2250738585072014e-308, -1234.5};
    jackson::databind::ObjectMapper mapper;

    for ( const double value : values ) {
        // Action
        const JsonNode read = mapper.readTree(JsonWriter::toString(JsonNode::newNumber(value)));

        // Assert
        EXPECT_TRUE(read.isNumber());
        EXPECT_FALSE(read.isIntegralNumber());
        const double back = read.asDouble();
        EXPECT_EQ(0, std::memcmp(&value, &back, sizeof(double))) << value;
    }
    EXPECT_STREQ("0.1", JsonWriter::toString(JsonNode::newNumber(0.1)).c_str());
    EXPECT_STREQ("1.0", JsonWriter::toString(JsonNode::newNumber(1.0)).c_str());
}

TEST(JsonWriterTest, given_numbersWithoutJsonForm_when_written_then_theyAreNull)
{
    EXPECT_STREQ("null", JsonWriter::toString(JsonNode::newNumber(java::Double::NaN)).c_str());
    EXPECT_STREQ("null", JsonWriter::toString(JsonNode::newNumber(java::Double::POSITIVE_INFINITY)).c_str());
    EXPECT_STREQ("null", JsonWriter::toString(JsonNode::newNumber(java::Double::NEGATIVE_INFINITY)).c_str());
    EXPECT_STREQ("null", JsonWriter::toString(JsonNode::missingNode()).c_str());
}

/// As a program with a graphical interface in Spanish
TEST(JsonWriterTest, given_aLocaleWithDecimalComma_when_aDoubleIsWritten_then_itHasAPoint)
{
    const char *const LOCALES[] = {"de_DE.UTF-8", "es_ES.UTF-8", "es_CO.UTF-8", "fr_FR.UTF-8"};
    bool isSet = false;
    for ( const char *const name : LOCALES ) {
        isSet = isSet || std::setlocale(LC_NUMERIC, name) != nullptr;
    }
    if ( !isSet ) {
        GTEST_SKIP() << "There is no locale with a decimal comma";
    }
    const java::String text = JsonWriter::toString(JsonNode::newNumber(-1.5e-9));
    const java::String other = JsonWriter::toString(JsonNode::newNumber(12.25));
    std::setlocale(LC_NUMERIC, "C");
    EXPECT_STREQ("-1.5e-09", text.c_str());
    EXPECT_STREQ("12.25", other.c_str());
}
