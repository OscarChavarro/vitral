#include "java/util/ArrayList.txx"
#include "java/util/Base64.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"
#include "vsdk/toolkit/io/network/mcp/McpToolResult.h"

using jackson::databind::JsonNode;

McpToolResult::McpToolResult()
    : content(JsonNode::newArray()), structuredContent(JsonNode::missingNode()), isErrorResult(false)
{
}

McpToolResult
McpToolResult::text(const java::String &message)
{
    McpToolResult result;
    result.addText(message);
    return result;
}

McpToolResult
McpToolResult::json(const JsonNode &data)
{
    McpToolResult result;
    result.addText(JsonWriter::toString(data));
    result.setStructuredContent(data);
    return result;
}

McpToolResult
McpToolResult::error(const java::String &message)
{
    McpToolResult result = text(message);
    result.setError(true);
    return result;
}

McpToolResult
McpToolResult::error(const java::String &message, const JsonNode &data)
{
    McpToolResult result = error(message);
    result.addText(JsonWriter::toString(data));
    result.setStructuredContent(data);
    return result;
}

McpToolResult &
McpToolResult::addText(const java::String &message)
{
    JsonNode item = JsonNode::newObject();
    item.put("type", JsonNode::newString("text"));
    item.put("text", JsonNode::newString(message));
    content.add(item);
    return *this;
}

McpToolResult &
McpToolResult::addPngImage(const unsigned char *bytesRef, int length)
{
    JsonNode item = JsonNode::newObject();
    item.put("type", JsonNode::newString("image"));
    item.put("data", JsonNode::newString(java::Base64::getEncoder().encodeToString(bytesRef, length)));
    item.put("mimeType", JsonNode::newString("image/png"));
    content.add(item);
    return *this;
}

McpToolResult &
McpToolResult::setStructuredContent(const JsonNode &data)
{
    structuredContent = data;
    return *this;
}

McpToolResult &
McpToolResult::setError(bool isError)
{
    isErrorResult = isError;
    return *this;
}
