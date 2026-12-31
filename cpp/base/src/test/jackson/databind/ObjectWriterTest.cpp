#include <clocale>
#include <cmath>
#include <string>

#include <gtest/gtest.h>

#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "jackson/databind/ObjectWriter.h"
#include "java/util/ArrayList.txx"

// The texts are those of the `ObjectWriter` of Jackson, except for the
// numbers and characters that its documentation tells.

using jackson::databind::JsonNode;
using jackson::databind::ObjectMapper;
using jackson::databind::ObjectWriter;

namespace {

std::string
rewrite(const char *text) {
    ObjectMapper mapper;
    return ObjectWriter().writeValueAsString(mapper.readTree(java::String(text))).c_str();
}

std::string
writeText(const char *text) {
    return ObjectWriter().writeValueAsString(JsonNode::newString(text)).c_str();
}

}

TEST(ObjectWriterTest, valuesOfEachTypeAreWrittenWithoutBlanks) {
    EXPECT_EQ("{\"b\":[1,-2,true,false,null,\"x\"],\"a\":{},\"c\":[],\"\\\"\":{\"d\":1234567890123456789}}",
        rewrite(" { \"b\" : [1, -2, true, false, null, \"x\"], \"a\": { }, \"c\": [ ],"
            "\"\\\"\": {\"d\": 1234567890123456789} } "));
    EXPECT_STREQ("null", ObjectWriter().writeValueAsString(JsonNode::missingNode()).c_str());
}

TEST(ObjectWriterTest, doublesHaveTheFewestDigitsThatReadTheSameNumber) {
    EXPECT_EQ("[1.0,0.1,-0.5,1e+22,1.5e-07,0.30000000000000004,-0.0,1.7976931348623157e+308,5e-324]",
        rewrite("[1.0, 0.1, -0.5, 1e22, 1.5e-7, 0.30000000000000004, -0.0, 1.7976931348623157e308, 4.9e-324]"));
    EXPECT_EQ("[null,null]", rewrite("[1e999, -1e999]"));
}

TEST(ObjectWriterTest, doublesHaveAPointInAnyLocale) {
    // Arrange
    const std::string former = std::setlocale(LC_NUMERIC, nullptr);
    if ( std::setlocale(LC_NUMERIC, "es_CO.utf8") == nullptr && std::setlocale(LC_NUMERIC, "es_ES.utf8") == nullptr &&
         std::setlocale(LC_NUMERIC, "de_DE.utf8") == nullptr ) {
        GTEST_SKIP() << "no locale with a decimal comma is installed";
    }

    // Action
    JsonNode number = JsonNode::newNumber(1.5);
    const std::string text = ObjectWriter().writeValueAsString(number).c_str();
    std::setlocale(LC_NUMERIC, former.c_str());

    // Assert
    EXPECT_EQ("1.5", text);
}

TEST(ObjectWriterTest, charactersThatNeedAnEscape) {
    EXPECT_EQ(R"("\"\\\b\f\n\r\t/|\u0001|\u001f|\u007f")", writeText("\"\\\b\f\n\r\t/|\x01|\x1f|\x7f"));
}

TEST(ObjectWriterTest, onlyTheBytesThatAreUtf8AreWritten) {
    // Characters of two, three and four bytes, and the first and last ones with special limits
    for ( const char *text : {"\xC3\xA9", "\xE2\x82\xAC", "\xF0\x9F\x98\x80", "\xE0\xA0\x80", "\xED\x9F\xBF",
              "\xF0\x90\x80\x80", "\xF4\x8F\xBF\xBF"} ) {
        EXPECT_EQ(std::string("\"") + text + "\"", writeText(text));
        EXPECT_EQ(static_cast<int>(std::string(text).size()), ObjectWriter::utf8Length(text, 4)) << text;
    }
    // Overlong forms, surrogates, bytes out of range and texts that end before the character
    const std::string wrong = "\xEF\xBF\xBD";
    EXPECT_EQ("\"" + wrong + wrong + "a\"", writeText("\xC0\x80" "a"));
    EXPECT_EQ("\"" + wrong + wrong + wrong + "\"", writeText("\xE0\x9F\x80"));
    EXPECT_EQ("\"" + wrong + wrong + wrong + "\"", writeText("\xED\xA0\x80"));
    EXPECT_EQ("\"" + wrong + wrong + wrong + wrong + "\"", writeText("\xF0\x8F\x80\x80"));
    EXPECT_EQ("\"" + wrong + wrong + wrong + wrong + "\"", writeText("\xF4\x90\x80\x80"));
    EXPECT_EQ("\"" + wrong + "\"", writeText("\xF5"));
    EXPECT_EQ("\"" + wrong + "a\"", writeText("\xE2" "a"));
    EXPECT_EQ("\"a" + wrong + wrong + "\"", writeText("a\xE2\x82"));
    EXPECT_EQ(1, ObjectWriter::utf8Length("a", 1));
    EXPECT_EQ(0, ObjectWriter::utf8Length("\x80", 1));
}
