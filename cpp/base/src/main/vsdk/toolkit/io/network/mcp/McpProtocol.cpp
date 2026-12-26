#include "java/util/ArrayList.txx"
#include "jackson/databind/ObjectMapper.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"
#include "vsdk/toolkit/io/network/mcp/McpProtocol.h"

using jackson::databind::JsonNode;

const int McpProtocol::PARSE_ERROR;
const int McpProtocol::INVALID_REQUEST;
const int McpProtocol::METHOD_NOT_FOUND;
const int McpProtocol::INVALID_PARAMS;
const int McpProtocol::INTERNAL_ERROR;
const int McpProtocol::HEADER_MISMATCH;
const int McpProtocol::UNSUPPORTED_PROTOCOL_VERSION;

namespace {

const char *const STATELESS_VERSION = "2026-07-28";

// From the oldest to the latest
const char *const HANDSHAKE_VERSIONS[] = {"2024-11-05", "2025-03-26", "2025-06-18", "2025-11-25"};
const int HANDSHAKE_VERSION_COUNT = 4;

// The reader of JSON is recursive: this protects the stack of the thread
const int MAXIMUM_DEPTH = 64;

/**
@return true if the text has one array or object, closed, with an acceptable
depth and only blanks after it
*/
bool isOneContainer(const java::String &text)
{
    int depth = 0;
    bool isInString = false;
    bool isClosed = false;
    const int length = text.length();
    for ( int i = 0; i < length; i++ ) {
        const char c = text.charAt(i);
        if ( isInString ) {
            if ( c == '\\' ) {
                i++;
            }
            else if ( c == '"' ) {
                isInString = false;
            }
            continue;
        }
        if ( c == ' ' || c == '\t' || c == '\r' || c == '\n' ) {
            continue;
        }
        if ( isClosed ) {
            return false;
        }
        if ( c == '{' || c == '[' ) {
            depth++;
            if ( depth > MAXIMUM_DEPTH ) {
                return false;
            }
        }
        else if ( c == '}' || c == ']' ) {
            depth--;
            isClosed = depth <= 0;
        }
        else if ( depth == 0 ) {
            return false;
        }
        else if ( c == '"' ) {
            isInString = true;
        }
    }
    return isClosed;
}

}

java::String
McpProtocol::statelessVersion()
{
    return STATELESS_VERSION;
}

java::String
McpProtocol::latestHandshakeVersion()
{
    return HANDSHAKE_VERSIONS[HANDSHAKE_VERSION_COUNT - 1];
}

bool
McpProtocol::isHandshakeVersion(const java::String &version)
{
    for ( int i = 0; i < HANDSHAKE_VERSION_COUNT; i++ ) {
        if ( version.equals(HANDSHAKE_VERSIONS[i]) ) {
            return true;
        }
    }
    return false;
}

bool
McpProtocol::isSupportedVersion(const java::String &version)
{
    return version.equals(STATELESS_VERSION) || isHandshakeVersion(version);
}

bool
McpProtocol::hasBatches(const java::String &version)
{
    return version.equals("2025-03-26");
}

// The names of the revisions are dates: they follow the order of the texts

bool
McpProtocol::hasToolAnnotations(const java::String &version)
{
    return version.compareTo("2025-03-26") >= 0;
}

bool
McpProtocol::hasStructuredContent(const java::String &version)
{
    return version.compareTo("2025-06-18") >= 0;
}

const JsonNode &
McpProtocol::versionOf(const JsonNode &request)
{
    return request.path("params").path("_meta").path("io.modelcontextprotocol/protocolVersion");
}

JsonNode
McpProtocol::errorMessage(const JsonNode &id, int code, const java::String &message)
{
    JsonNode error = JsonNode::newObject();
    error.put("code", JsonNode::newIntegralNumber(code));
    error.put("message", JsonNode::newString(message));
    JsonNode result = JsonNode::newObject();
    result.put("jsonrpc", JsonNode::newString("2.0"));
    if ( !id.isMissingNode() ) {
        result.put("id", id);
    }
    result.put("error", error);
    return result;
}

JsonNode
McpProtocol::unsupportedVersionMessage(const JsonNode &id, const java::String &requested)
{
    JsonNode supported = JsonNode::newArray();
    supported.add(JsonNode::newString(STATELESS_VERSION));
    JsonNode data = JsonNode::newObject();
    data.put("supported", supported);
    data.put("requested", JsonNode::newString(requested));
    JsonNode result = errorMessage(id, UNSUPPORTED_PROTOCOL_VERSION, "Unsupported protocol version");
    JsonNode error = result.path("error");
    error.put("data", data);
    result.put("error", error);
    return result;
}

JsonNode
McpProtocol::parse(const java::String &text)
{
    if ( !JsonWriter::isUtf8Text(text.c_str(), text.length()) || !isOneContainer(text) ) {
        return JsonNode::missingNode();
    }
    jackson::databind::ObjectMapper mapper;
    return mapper.readTree(text);
}
