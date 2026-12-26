#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/json/JsonWriter.h"
#include "vsdk/toolkit/io/network/mcp/McpToolResult.h"

using jackson::databind::JsonNode;

TEST(McpToolResultTest, given_data_when_itIsTheResult_then_itIsAlsoText)
{
    // 1. Arrange
    JsonNode data = JsonNode::newObject();
    data.put("id", JsonNode::newIntegralNumber(3));

    // Action
    const McpToolResult result = McpToolResult::json(data);

    // Assert
    EXPECT_FALSE(result.isError());
    EXPECT_STREQ("[{\"type\":\"text\",\"text\":\"{\\\"id\\\":3}\"}]",
        JsonWriter::toString(result.getContent()).c_str());
    EXPECT_STREQ("{\"id\":3}", JsonWriter::toString(result.getStructuredContent()).c_str());
}

TEST(McpToolResultTest, given_anImage_when_added_then_itIsBase64Png)
{
    // 1. Arrange
    const unsigned char bytes[] = {0x89, 'P', 'N', 'G'};
    McpToolResult result;

    // Action
    result.addText("The view").addPngImage(bytes, 4);

    // Assert
    ASSERT_EQ(2, result.getContent().size());
    EXPECT_STREQ("{\"type\":\"image\",\"data\":\"iVBORw==\",\"mimeType\":\"image/png\"}",
        JsonWriter::toString(result.getContent().path(1L)).c_str());
    EXPECT_TRUE(result.getStructuredContent().isMissingNode());
}

TEST(McpToolResultTest, given_aFailureWithData_when_made_then_itIsAnErrorWithBoth)
{
    // 1. Arrange
    JsonNode data = JsonNode::newObject();
    data.put("code", JsonNode::newString("unknown_id"));

    // Action
    const McpToolResult result = McpToolResult::error("Unknown id", data);

    // Assert
    EXPECT_TRUE(result.isError());
    EXPECT_STREQ("Unknown id", result.getContent().path(0L).path("text").asText().c_str());
    EXPECT_STREQ("unknown_id", result.getStructuredContent().path("code").asText().c_str());
}
