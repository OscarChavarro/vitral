#ifndef __MCP_TOOL_RESULT__
#define __MCP_TOOL_RESULT__

#include "java/lang/String.h"
#include "jackson/databind/JsonNode.h"

/**
What a tool gives to the agent that called it: a list of contents (texts and
images), optional structured data, and if the call failed. It is used by
value.

A failed call is also a result, that the agent reads and can correct: use
`error` with a text that says what was wrong and what to do.
*/
class McpToolResult {
private:
    // An array with the items of `content` of the protocol
    jackson::databind::JsonNode content;
    // The missing node when there is none
    jackson::databind::JsonNode structuredContent;
    bool isErrorResult;

public:
    /// A result without contents, which is a success
    McpToolResult();

    static McpToolResult text(const java::String &message);

    /**
    @param data an object, given as structured content and also as text, for
    the clients that do not read the first one
    */
    static McpToolResult json(const jackson::databind::JsonNode &data);

    static McpToolResult error(const java::String &message);

    /**
    A failure with data: for example, the code of the error and the
    diagnostic of a solver.
    */
    static McpToolResult error(const java::String &message, const jackson::databind::JsonNode &data);

    McpToolResult &addText(const java::String &message);

    /**
    @param length number of bytes of the PNG file in memory, as
    `ImagePersistence::exportPNG` writes it on a `ByteArrayOutputStream`
    */
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    McpToolResult &addPngImage(const unsigned char *bytesRef, int length);

    McpToolResult &setStructuredContent(const jackson::databind::JsonNode &data);
    McpToolResult &setError(bool isError);

    const jackson::databind::JsonNode &getContent() const { return content; }
    const jackson::databind::JsonNode &getStructuredContent() const { return structuredContent; }
    bool isError() const { return isErrorResult; }
};

#endif
