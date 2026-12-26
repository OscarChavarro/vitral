#ifndef __MCP_PROTOCOL__
#define __MCP_PROTOCOL__

#include "java/lang/String.h"
#include "jackson/databind/JsonNode.h"

/**
The revisions of the Model Context Protocol that the servers speak, and the
rules that depend on them (https://modelcontextprotocol.io/specification):

- With a handshake: 2024-11-05, 2025-03-26, 2025-06-18 and 2025-11-25. The
  client starts a session with `initialize`, where a revision is agreed.
- Without it: 2026-07-28. Each request says its revision in `_meta`.
*/
class McpProtocol {
public:
    static const int PARSE_ERROR = -32700;
    static const int INVALID_REQUEST = -32600;
    static const int METHOD_NOT_FOUND = -32601;
    static const int INVALID_PARAMS = -32602;
    static const int INTERNAL_ERROR = -32603;
    static const int HEADER_MISMATCH = -32020;
    static const int UNSUPPORTED_PROTOCOL_VERSION = -32022;

    /// The revision without handshake
    static java::String statelessVersion();

    /// The last revision with handshake
    static java::String latestHandshakeVersion();

    static bool isHandshakeVersion(const java::String &version);
    static bool isSupportedVersion(const java::String &version);

    /// @return true for the only revision with batches of JSON-RPC, 2025-03-26
    static bool hasBatches(const java::String &version);
    static bool hasToolAnnotations(const java::String &version);
    static bool hasStructuredContent(const java::String &version);

    /**
    @return the revision that a request says in its `_meta` (revisions
    without handshake), or the missing node
    */
    static const jackson::databind::JsonNode &versionOf(const jackson::databind::JsonNode &request);

    /**
    @param id identifier of the request, or the missing node if it is not
    known: then the error has no `id`
    */
    static jackson::databind::JsonNode errorMessage(const jackson::databind::JsonNode &id, int code,
        const java::String &message);

    /**
    The error for a revision that the server does not speak, with the ones
    that it does.
    */
    static jackson::databind::JsonNode unsupportedVersionMessage(const jackson::databind::JsonNode &id,
        const java::String &requested);

    /**
    Reads a message: UTF-8 text with only one JSON value, with a limited
    depth.
    @return its tree, or the missing node if the text is not a message
    */
    static jackson::databind::JsonNode parse(const java::String &text);
};

#endif
