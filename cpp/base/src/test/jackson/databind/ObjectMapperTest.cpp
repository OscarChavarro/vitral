#include <string>

#include <gtest/gtest.h>

#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "java/util/ArrayList.txx"
#include "java/io/ByteArrayInputStream.h"
#include "java/io/IOException.h"
#include "jackson/core/JsonProcessingException.h"

// The expected values are those of the `ObjectMapper` and `JsonNode` of
// Jackson, except for the errors: C++ gives a missing node and the problem.

using jackson::databind::JsonNode;
using jackson::databind::ObjectMapper;

namespace {

JsonNode
read(const char *text) {
    ObjectMapper mapper;
    const JsonNode node = mapper.readTree(java::String(text));
    EXPECT_STREQ("", mapper.getReadProblem().c_str()) << text;
    return node;
}

}

TEST(ObjectMapperTest, valuesOfEachType) {
    // Action
    const JsonNode root = read(
        " { \"text\" : \"a b\", \"yes\": true, \"no\":false, \"nothing\": null,\n"
        "\t\"list\": [1, 2.5, [], {}], \"object\": {\"x\": -3} } ");

    // Assert
    EXPECT_EQ(JsonNode::OBJECT, root.type());
    EXPECT_EQ(6, root.size());
    EXPECT_STREQ("a b", root.path("text").asText().c_str());
    EXPECT_EQ(JsonNode::STRING, root.path("text").type());
    EXPECT_TRUE(root.path("yes").asBoolean());
    EXPECT_FALSE(root.path("no").asBoolean(true));
    EXPECT_TRUE(root.path("nothing").isNull());
    ASSERT_EQ(4, root.path("list").size());
    EXPECT_TRUE(root.path("list").path(0L).isIntegralNumber());
    EXPECT_FALSE(root.path("list").path(1L).isIntegralNumber());
    EXPECT_EQ(2.5, root.path("list").path(1L).asDouble());
    EXPECT_EQ(0, root.path("list").path(2L).size());
    EXPECT_TRUE(root.path("list").path(3L).isObject());
    EXPECT_EQ(nullptr, root.path("list").get(4L));
    EXPECT_EQ(nullptr, root.path("list").get(-1L));
    EXPECT_EQ(nullptr, root.path("text").get(0L));
    EXPECT_TRUE(root.path("list").path(4L).isMissingNode());
    EXPECT_EQ(-3, root.path("object").path("x").asInt());
    EXPECT_TRUE(root.path("object").path("y").path("z").isMissingNode());
}

TEST(ObjectMapperTest, numbers) {
    // Action
    const JsonNode list = read("[-12, 0, 1.25, -0.5, 1e3, 2.5E-1, 4E+2]");
    const double expected[] = {-12.0, 0.0, 1.25, -0.5, 1000.0, 0.25, 400.0};

    // Assert
    ASSERT_EQ(7, list.size());
    for ( long i = 0; i < list.size(); i++ ) {
        EXPECT_TRUE(list.path(i).isNumber());
        EXPECT_EQ(expected[i], list.path(i).asDouble()) << i;
        EXPECT_EQ(i < 2, list.path(i).isIntegralNumber()) << i;
    }
    EXPECT_STREQ("-12", list.path(0L).asText().c_str());
    EXPECT_EQ(1, list.path(2L).asInt());
}

TEST(ObjectMapperTest, escapesOfTexts) {
    // Action
    const JsonNode text = read(R"("\"\\\/\b\f\n\r\t|\u0041|\u00e9|\u20AC|\ud83d\uDE00")");

    // Assert: the characters in UTF-8
    EXPECT_STREQ("\"\\/\b\f\n\r\t|A|\xC3\xA9|\xE2\x82\xAC|\xF0\x9F\x98\x80", text.asText().c_str());
}

TEST(ObjectMapperTest, conversionsOfTexts) {
    // Action
    const JsonNode list = read("[\" 12.5 \", \"true\", \" false \", \"other\", \"\", true, null, 0, [1]]");

    // Assert
    EXPECT_EQ(12.5, list.path(0L).asDouble());
    EXPECT_EQ(12, list.path(0L).asInt());
    EXPECT_TRUE(list.path(1L).asBoolean());
    EXPECT_FALSE(list.path(2L).asBoolean(true));
    EXPECT_TRUE(list.path(3L).asBoolean(true));
    EXPECT_EQ(7.0, list.path(3L).asDouble(7.0));
    EXPECT_EQ(7, list.path(4L).asInt(7));
    EXPECT_EQ(1.0, list.path(5L).asDouble());
    EXPECT_EQ(1, list.path(5L).asInt());
    EXPECT_STREQ("true", list.path(5L).asText().c_str());
    EXPECT_STREQ("null", list.path(6L).asText().c_str());
    EXPECT_STREQ("none", list.path(6L).asText("none").c_str());
    EXPECT_FALSE(list.path(7L).asBoolean(true));
    EXPECT_STREQ("0", list.path(7L).asText("none").c_str());
    EXPECT_EQ(3.0, list.path(8L).asDouble(3.0));
    EXPECT_EQ(3, list.path(8L).asInt(3));
    EXPECT_STREQ("", list.path(8L).asText().c_str());
    EXPECT_STREQ("none", list.path(9L).asText("none").c_str());
}

/// As in Jackson, the last value of a repeated name stays in the place of the first one
TEST(ObjectMapperTest, repeatedNames) {
    // Action
    const JsonNode object = read(R"({"a": 1, "b": 2, "a": 3})");
    java::Iterator<java::String> names = object.fieldNames();

    // Assert
    EXPECT_EQ(2, object.size());
    EXPECT_EQ(3, object.path("a").asInt());
    EXPECT_STREQ("a", names.next().c_str());
    EXPECT_STREQ("b", names.next().c_str());
    EXPECT_FALSE(names.hasNext());
    EXPECT_FALSE(object.path("a").fieldNames().hasNext());
    EXPECT_EQ(0, object.path("a").size());
}

TEST(ObjectMapperTest, wrongTextsGiveAProblem) {
    const char *texts[] = {
        "{\"a\": 1", "[1, 2", "[1 2]", "{\"a\" 1}", "{a: 1}", "\"abc", "\"abc\\", "\"\\x\"", "\"\\u12\"",
        "\"\\u12G4\"", "\"a\nb\"", "1.", "1.x", "2e", "2e+", "-", "tru", "[,]"};

    for ( const char *text : texts ) {
        // 1. Arrange
        ObjectMapper mapper;

        // Action
        const JsonNode node = mapper.readTree(java::String(text));

        // Assert
        EXPECT_TRUE(node.isMissingNode()) << text;
        EXPECT_FALSE(mapper.getReadProblem().isEmpty()) << text;

        // Action
        // The problem is only the one of the last text
        mapper.readTree(java::String("1"));

        // Assert
        EXPECT_TRUE(mapper.getReadProblem().isEmpty()) << text;
    }
}

TEST(ObjectMapperTest, nodesAreCopied) {
    // 1. Arrange
    JsonNode object = JsonNode::newObject();
    JsonNode number = JsonNode::newIntegralNumber(4);
    object.put("value", number);
    JsonNode copy(object);

    // Action
    object.put("value", JsonNode::newString("changed"));
    number.put("ignored", JsonNode::newNull());
    const JsonNode &same = copy;
    copy = same;

    // Assert
    EXPECT_EQ(4, copy.path("value").asInt());
    EXPECT_STREQ("changed", object.path("value").asText().c_str());
    EXPECT_EQ(0, number.size());
}

/// As in Jackson, whose option to fail on them is off
TEST(ObjectMapperTest, whatFollowsTheValueIsIgnored) {
    // Action / Assert
    EXPECT_EQ(1, read("[1] 2").size());
}

TEST(ObjectMapperTest, halvesOfASurrogatePair) {
    EXPECT_STREQ("\xED\xA0\xBD" "A", read(R"("\ud83d\u0041")").asText().c_str());
    EXPECT_STREQ("\xED\xA0\xBD" "x", read(R"("\ud83dx")").asText().c_str());
    EXPECT_STREQ("\xED\xA0\xBD\xF0\x9F\x98\x80", read(R"("\ud83d\ud83d\ude00")").asText().c_str());
    EXPECT_STREQ("\xED\xB8\x80", read(R"("\ude00")").asText().c_str());
}

/// Jackson keeps the digits of the ones that are not a `long`; C++ gives the nearest one
TEST(ObjectMapperTest, longIntegers) {
    // Action
    const JsonNode list = read("[12345678901234567890, -12345678901234567890, 9223372036854775807, 2147483648,"
        "9007199254740993]");

    // Assert: `asInt` gives the low bits
    EXPECT_STREQ("9223372036854775807", list.path(0L).asText().c_str());
    EXPECT_STREQ("-9223372036854775808", list.path(1L).asText().c_str());
    EXPECT_TRUE(list.path(0L).isIntegralNumber());
    EXPECT_STREQ("9223372036854775807", list.path(2L).asText().c_str());
    EXPECT_EQ(-1, list.path(2L).asInt());
    EXPECT_EQ(-2147483647 - 1, list.path(3L).asInt());
    EXPECT_EQ(1, list.path(4L).asInt());
}

TEST(ObjectMapperTest, asIntOfTheOtherNumbersAndTexts) {
    // Action
    const JsonNode list = read(R"([1e10, -1e300, 3000000000.5, "99999999999", "1e10", "1.5f", "NaN", "0x10", "inf",
        " +7 ", "-", "1d", "3000000000"])");
    const int expected[] = {2147483647, -2147483647 - 1, 2147483647, 5, 2147483647, 1, 0, 5, 5, 7, 5, 1, 5};

    // Assert
    ASSERT_EQ(13, list.size());
    for ( long i = 0; i < 13; i++ ) {
        EXPECT_EQ(expected[i], list.path(i).asInt(5)) << i;
    }
    EXPECT_EQ(5.0, list.path(7L).asDouble(5.0));
    EXPECT_EQ(5.0, list.path(8L).asDouble(5.0));
    EXPECT_EQ(1.5, list.path(5L).asDouble());
    EXPECT_STREQ("3.0000000005E9", list.path(2L).asText().c_str());
}

TEST(ObjectMapperTest, moreWrongTexts) {
    for ( const char *text : {"01", "-01", "[00]", "\"\\u12", "\"\\u"} ) {
        ObjectMapper mapper;
        EXPECT_TRUE(mapper.readTree(java::String(text)).isMissingNode()) << text;
        EXPECT_FALSE(mapper.getReadProblem().isEmpty()) << text;
    }
    ObjectMapper mapper;
    EXPECT_TRUE(mapper.readTree(java::String(" \n")).isMissingNode());
    EXPECT_TRUE(mapper.readTree(java::String("")).isMissingNode());
}

TEST(ObjectMapperTest, aStreamIsReadToItsEnd) {
    // Arrange: more than one block
    const std::string text = "[\"" + std::string(10000, 'a') + "\", 2]";
    java::ByteArrayInputStream source(reinterpret_cast<const unsigned char *>(text.data()),
        static_cast<int>(text.size()));
    ObjectMapper mapper;

    // Action
    const JsonNode list = mapper.readTree(&source);

    // Assert
    ASSERT_EQ(2, list.size());
    EXPECT_EQ(10000, list.path(0L).asText().length());
    EXPECT_EQ(2, list.path(1L).asInt());
}

TEST(ObjectMapperTest, theExceptionOfJacksonIsOneOfTheInput) {
    try {
        throw jackson::core::JsonProcessingException("reason");
    }
    catch ( const java::IOException &problem ) {
        EXPECT_STREQ("reason", problem.getMessage().c_str());
    }
}
