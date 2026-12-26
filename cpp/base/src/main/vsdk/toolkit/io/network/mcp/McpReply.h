#ifndef __MCP_REPLY__
#define __MCP_REPLY__

#include "jackson/databind/JsonNode.h"

/**
What the server answers to a message: a JSON-RPC message, or nothing for a
notification. It is used by value.
*/
class McpReply {
private:
    jackson::databind::JsonNode message;
    int httpStatus;

    McpReply(const jackson::databind::JsonNode &message, int httpStatus)
        : message(message), httpStatus(httpStatus) {}

public:
    /// The message was accepted and has no answer
    static McpReply none() { return McpReply(jackson::databind::JsonNode::missingNode(), 202); }

    static McpReply of(const jackson::databind::JsonNode &message, int httpStatus = 200)
    {
        return McpReply(message, httpStatus);
    }

    bool hasMessage() const { return !message.isMissingNode(); }

    /// @return the message, or the missing node if there is none
    const jackson::databind::JsonNode &getMessage() const { return message; }

    /// @return the status that the protocol asks for in the HTTP transport
    int getHttpStatus() const { return httpStatus; }
};

#endif
