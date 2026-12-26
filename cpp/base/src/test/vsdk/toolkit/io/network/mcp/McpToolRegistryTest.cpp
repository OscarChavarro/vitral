#include <gtest/gtest.h>

#include "jackson/databind/ObjectMapper.h"
#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"
#include "vsdk/toolkit/io/network/mcp/McpToolRegistry.h"
#include "McpTestTools.h"

using jackson::databind::JsonNode;

namespace {

/// A tool with any name and schema
class AnyTool : public McpTool {
public:
    AnyTool(const char *name, const char *schema) : McpTool(name, "", schema, false, false) {}
    McpToolResult call(const JsonNode &) override { return McpToolResult(); }
};

java::String validate(const char *schema, const char *arguments)
{
    const AnyTool tool("any", schema);
    jackson::databind::ObjectMapper mapper;
    return McpToolRegistry::validate(tool, mapper.readTree(arguments));
}

const char *const SCHEMA =
    "{\"type\":\"object\",\"properties\":{"
    "\"kind\":{\"type\":\"string\",\"enum\":[\"line\",\"arc\"]},"
    "\"count\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":10},"
    "\"label\":{\"type\":[\"string\",\"null\"]},"
    "\"points\":{\"type\":\"array\",\"items\":{\"type\":\"object\",\"properties\":{"
    "\"x\":{\"type\":\"number\"}},\"required\":[\"x\"]}},"
    "\"data\":{\"type\":\"object\"},"
    "\"open\":{\"type\":\"object\",\"properties\":{},\"additionalProperties\":true}},"
    "\"required\":[\"kind\"]}";

}

TEST(McpToolRegistryTest, given_someTools_when_added_then_theyKeepTheirOrderAndAreFound)
{
    // 1. Arrange
    McpToolRegistry registry;

    // Action
    registry.add(new McpFailingTestTool());
    registry.add(new McpAddTestTool());

    // Assert
    ASSERT_EQ(2, registry.size());
    EXPECT_STREQ("fail", registry.get(0)->getName().c_str());
    EXPECT_EQ(registry.get(1), registry.find("add"));
    EXPECT_EQ(nullptr, registry.find("Add"));
    EXPECT_TRUE(registry.find("add")->isReadOnly());
    EXPECT_TRUE(registry.find("fail")->isDestructive());
}

TEST(McpToolRegistryTest, given_aRepeatedName_when_added_then_anExceptionIsThrown)
{
    McpToolRegistry registry;
    registry.add(new McpAddTestTool());
    EXPECT_THROW(registry.add(new McpAddTestTool()), java::IllegalArgumentException);
    EXPECT_EQ(1, registry.size());
}

TEST(McpToolRegistryTest, given_wrongToolDefinitions_when_made_then_anExceptionIsThrown)
{
    EXPECT_THROW(AnyTool("with space", ""), java::IllegalArgumentException);
    EXPECT_THROW(AnyTool("", ""), java::IllegalArgumentException);
    EXPECT_THROW(AnyTool("a", "{"), java::IllegalArgumentException);
    EXPECT_THROW(AnyTool("a", "[]"), java::IllegalArgumentException);
    EXPECT_THROW(AnyTool("a", "{\"type\":\"string\"}"), java::IllegalArgumentException);
    EXPECT_THROW(AnyTool("a", "{\"type\":\"object\",\"properties\":{\"b\":{\"type\":\"float\"}}}"),
        java::IllegalArgumentException);
    // A rule that would not be checked
    EXPECT_THROW(AnyTool("a", "{\"type\":\"object\",\"properties\":{\"b\":{\"pattern\":\"x\"}}}"),
        java::IllegalArgumentException);
    EXPECT_THROW(AnyTool("a", "{\"type\":\"object\",\"required\":[\"b\"]}"),
        java::IllegalArgumentException);
}

TEST(McpToolRegistryTest, given_aSchema_when_theToolGivesIt_then_itSaysThatItIsClosed)
{
    EXPECT_STREQ("{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}",
        JsonWriter::toString(AnyTool("a", "").getInputSchema()).c_str());
    const JsonNode schema = AnyTool("a", SCHEMA).getInputSchema();
    EXPECT_FALSE(schema.path("properties").path("points").path("items")
        .path("additionalProperties").asBoolean(true));
    EXPECT_TRUE(schema.path("properties").path("data").path("additionalProperties").isMissingNode());
    EXPECT_TRUE(schema.path("properties").path("open").path("additionalProperties").asBoolean());
}

TEST(McpToolRegistryTest, given_goodArguments_when_validated_then_thereIsNoProblem)
{
    EXPECT_STREQ("", validate(SCHEMA, "{\"kind\":\"arc\"}").c_str());
    EXPECT_STREQ("", validate(SCHEMA, "{\"kind\":\"line\",\"count\":10.0,\"label\":null,"
        "\"points\":[{\"x\":1},{\"x\":2.5}],\"data\":{\"any\":1},\"open\":{\"any\":1}}").c_str());
}

TEST(McpToolRegistryTest, given_wrongArguments_when_validated_then_theProblemSaysWhere)
{
    EXPECT_STREQ("arguments must be of type object", validate(SCHEMA, "[]").c_str());
    EXPECT_STREQ("arguments.kind is required", validate(SCHEMA, "{}").c_str());
    EXPECT_STREQ("arguments.kind must be one of [\"line\",\"arc\"]",
        validate(SCHEMA, "{\"kind\":\"circle\"}").c_str());
    EXPECT_STREQ("arguments.count must be of type integer",
        validate(SCHEMA, "{\"kind\":\"arc\",\"count\":1.5}").c_str());
    EXPECT_STREQ("arguments.count must be at least 1",
        validate(SCHEMA, "{\"kind\":\"arc\",\"count\":0}").c_str());
    EXPECT_STREQ("arguments.count must be at most 10",
        validate(SCHEMA, "{\"kind\":\"arc\",\"count\":11}").c_str());
    EXPECT_STREQ("arguments.label must be of type string or null",
        validate(SCHEMA, "{\"kind\":\"arc\",\"label\":3}").c_str());
    EXPECT_STREQ("arguments.points[1].x is required",
        validate(SCHEMA, "{\"kind\":\"arc\",\"points\":[{\"x\":1},{}]}").c_str());
    EXPECT_STREQ("arguments.points[0].y is not a known property",
        validate(SCHEMA, "{\"kind\":\"arc\",\"points\":[{\"x\":1,\"y\":2}]}").c_str());
    EXPECT_STREQ("arguments.other is not a known property",
        validate(SCHEMA, "{\"kind\":\"arc\",\"other\":2}").c_str());
    // It is read as an infinite number
    EXPECT_STREQ("arguments.points[0].x must be of type number",
        validate(SCHEMA, "{\"kind\":\"arc\",\"points\":[{\"x\":1e999}]}").c_str());
}
