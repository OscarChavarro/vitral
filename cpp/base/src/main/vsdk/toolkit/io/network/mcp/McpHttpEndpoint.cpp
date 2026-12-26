#include "java/lang/IllegalArgumentException.h"
#include "java/lang/StringBuilder.h"
#include "java/lang/Throwable.h"
#include "java/util/ArrayList.txx"
#include "java/util/Base64.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"
#include "vsdk/toolkit/io/network/mcp/McpHttpEndpoint.h"
#include "vsdk/toolkit/io/network/mcp/McpProtocol.h"

using jackson::databind::JsonNode;

const int McpHttpEndpoint::ACCEPTED;

namespace {

const char *const PATH = "/mcp";
const char *const VERSION_HEADER = "mcp-protocol-version";
const char *const SESSION_HEADER = "mcp-session-id";
const char *const METHOD_HEADER = "mcp-method";
const char *const NAME_HEADER = "mcp-name";

/**
@return the value of a header that may be in Base64, as "=?base64?...?="
@throws IllegalArgumentException if it is wrong
*/
java::String decodeHeader(const java::String &value)
{
    const java::String PREFIX = "=?base64?";
    const java::String SUFFIX = "?=";
    if ( !value.startsWith(PREFIX.c_str()) || !value.endsWith(SUFFIX) ||
         value.length() < PREFIX.length() + SUFFIX.length() ) {
        return value;
    }
    const java::ArrayList<unsigned char> bytes = java::Base64::getDecoder().decode(
        value.substring(PREFIX.length(), value.length() - SUFFIX.length()));
    java::StringBuilder text;
    for ( long i = 0; i < bytes.size(); i++ ) {
        if ( bytes.get(i) == 0 ) {
            throw java::IllegalArgumentException("Null character in a header");
        }
        text.append(static_cast<char>(bytes.get(i)));
    }
    return text.toString();
}

/// @return true for the header of the name one time, with the value
bool isMirrored(const McpHttpRequest &request, const char *nameRef, const java::String &value)
{
    if ( request.countHeader(nameRef) != 1 ) {
        return false;
    }
    try {
        return decodeHeader(request.getHeader(nameRef)).equals(value);
    }
    catch ( const java::IllegalArgumentException & ) {
        return false;
    }
}

}

McpHttpEndpoint::McpHttpEndpoint(const McpDispatcher &dispatcher)
    : dispatcher(dispatcher), sessions(MAXIMUM_SESSIONS)
{
}

/**
@param authority a host and, optionally, a port. Any port is good: it is
another one when the connection comes through a tunnel
*/
bool
McpHttpEndpoint::isLocalAuthority(const java::String &authority)
{
    static const char *const HOSTS[] = {"localhost", "127.0.0.1", "[::1]"};
    const java::String text = authority.toLowerCase();
    for ( int i = 0; i < 3; i++ ) {
        if ( !text.startsWith(HOSTS[i]) ) {
            continue;
        }
        const java::String port = text.substring(java::String(HOSTS[i]).length());
        if ( port.isEmpty() ) {
            return true;
        }
        if ( port.charAt(0) != ':' || port.length() < 2 || port.length() > 6 ) {
            return false;
        }
        for ( int j = 1; j < port.length(); j++ ) {
            if ( port.charAt(j) < '0' || port.charAt(j) > '9' ) {
                return false;
            }
        }
        return true;
    }
    return false;
}

bool
McpHttpEndpoint::isLocalOrigin(const java::String &origin)
{
    const java::String text = origin.toLowerCase();
    if ( text.startsWith("http://") ) {
        return isLocalAuthority(text.substring(7));
    }
    if ( text.startsWith("https://") ) {
        return isLocalAuthority(text.substring(8));
    }
    return false;
}

McpHttpResponse
McpHttpEndpoint::checkHead(const McpHttpRequest &request) const
{
    if ( request.countHeader("host") != 1 ) {
        return McpHttpResponse::error(400, "The request needs one Host");
    }
    if ( !isLocalAuthority(request.getHeader("host")) ) {
        return McpHttpResponse::error(403, "The Host is not this computer");
    }
    const int origins = request.countHeader("origin");
    if ( origins > 1 || (origins == 1 && !isLocalOrigin(request.getHeader("origin"))) ) {
        return McpHttpResponse::error(403, "The Origin is not allowed");
    }
    if ( !request.getPath().equals(PATH) ) {
        return McpHttpResponse::error(404, "The endpoint is /mcp");
    }
    const bool isPost = request.getMethod().equals("POST");
    if ( !isPost && !request.getMethod().equals("DELETE") ) {
        // GET asks for a stream of events, that this server does not offer
        McpHttpResponse response = McpHttpResponse::error(405, "The methods are POST and DELETE");
        response.addHeader("Allow", "POST, DELETE");
        return response;
    }
    // A web page can not send this type to another site without permission
    if ( isPost && (request.countHeader("content-type") != 1 ||
         !request.hasToken("content-type", "application/json")) ) {
        return McpHttpResponse::error(415, "The Content-Type must be application/json");
    }
    if ( isPost && request.countHeader("accept") > 0 && !request.hasToken("accept", "application/json") &&
         !request.hasToken("accept", "application/*") && !request.hasToken("accept", "*/*") ) {
        return McpHttpResponse::error(406, "The answers are application/json");
    }
    return McpHttpResponse(ACCEPTED);
}

McpHttpResponse
McpHttpEndpoint::answer(const McpHttpRequest &request)
{
    try {
        return request.getMethod().equals("DELETE") ? answerDelete(request) : answerPost(request);
    }
    catch ( const java::Throwable & ) {
        // The message is not given: it may have details of this computer
        return McpHttpResponse(500, JsonWriter::toString(McpProtocol::errorMessage(
            JsonNode::missingNode(), McpProtocol::INTERNAL_ERROR, "Internal error")));
    }
}

McpHttpResponse
McpHttpEndpoint::toResponse(const McpReply &reply)
{
    if ( !reply.hasMessage() ) {
        return McpHttpResponse(reply.getHttpStatus());
    }
    return McpHttpResponse(reply.getHttpStatus(), JsonWriter::toString(reply.getMessage()));
}

McpHttpResponse
McpHttpEndpoint::answerPost(const McpHttpRequest &request)
{
    const JsonNode message = McpProtocol::parse(request.getBody());
    if ( message.isMissingNode() ) {
        McpSession none;
        return toResponse(dispatcher.dispatch(message, none));
    }
    if ( request.countHeader(VERSION_HEADER) > 1 || request.countHeader(SESSION_HEADER) > 1 ) {
        return McpHttpResponse::error(400, "A header of the protocol is repeated");
    }
    const java::String method = message.path("method").asText();
    if ( !McpProtocol::versionOf(message).isMissingNode() || method.equals("server/discover") ||
         (request.getHeader(VERSION_HEADER).equals(McpProtocol::statelessVersion()) &&
          !method.equals("initialize")) ) {
        return answerStateless(request, message);
    }
    if ( request.countHeader(VERSION_HEADER) == 1 &&
         !McpProtocol::isSupportedVersion(request.getHeader(VERSION_HEADER)) ) {
        return McpHttpResponse(400, JsonWriter::toString(McpProtocol::unsupportedVersionMessage(
            message.path("id"), request.getHeader(VERSION_HEADER))));
    }
    if ( method.equals("initialize") && !message.path("id").isMissingNode() ) {
        return answerInitialize(message);
    }
    return answerInSession(request, message);
}

/**
@return what header does not repeat its field of the message, or an empty
text
*/
java::String
McpHttpEndpoint::findStatelessProblem(const McpHttpRequest &request, const JsonNode &message)
{
    const java::String version = McpProtocol::versionOf(message).asText();
    if ( !isMirrored(request, VERSION_HEADER, version) ) {
        return "MCP-Protocol-Version";
    }
    if ( !version.equals(McpProtocol::statelessVersion()) ) {
        // The dispatcher refuses it; the other headers are of this revision
        return "";
    }
    if ( !isMirrored(request, METHOD_HEADER, message.path("method").asText()) ) {
        return "Mcp-Method";
    }
    if ( message.path("method").asText().equals("tools/call") &&
         !isMirrored(request, NAME_HEADER, message.path("params").path("name").asText()) ) {
        return "Mcp-Name";
    }
    return "";
}

McpHttpResponse
McpHttpEndpoint::answerStateless(const McpHttpRequest &request, const JsonNode &message)
{
    McpSession none;
    if ( !message.isObject() || message.path("id").isMissingNode() ) {
        // A batch is refused; the notifications have no rules for headers
        return toResponse(dispatcher.dispatch(message, none));
    }
    if ( !McpProtocol::versionOf(message).isString() ) {
        return McpHttpResponse(400, JsonWriter::toString(McpProtocol::errorMessage(message.path("id"),
            McpProtocol::INVALID_PARAMS, "The request has no protocol version in its _meta")));
    }
    const java::String problem = findStatelessProblem(request, message);
    if ( !problem.isEmpty() ) {
        return McpHttpResponse(400, JsonWriter::toString(McpProtocol::errorMessage(message.path("id"),
            McpProtocol::HEADER_MISMATCH, "Header mismatch: " + problem +
            " is absent or is not equal to its value in the message")));
    }
    return toResponse(dispatcher.dispatch(message, none));
}

McpHttpResponse
McpHttpEndpoint::answerInitialize(const JsonNode &message)
{
    McpSession session;
    McpHttpResponse response = toResponse(dispatcher.dispatch(message, session));
    if ( session.isInitialized() ) {
        response.addHeader("Mcp-Session-Id", sessions.add(session));
    }
    return response;
}

McpHttpResponse
McpHttpEndpoint::answerInSession(const McpHttpRequest &request, const JsonNode &message)
{
    if ( request.countHeader(SESSION_HEADER) == 0 ) {
        return McpHttpResponse::error(400, "The request needs a Mcp-Session-Id: start with initialize");
    }
    McpSession session;
    if ( !sessions.find(request.getHeader(SESSION_HEADER), session) ) {
        return McpHttpResponse::error(404, "The session does not exist: start with initialize");
    }
    return toResponse(dispatcher.dispatch(message, session));
}

McpHttpResponse
McpHttpEndpoint::answerDelete(const McpHttpRequest &request)
{
    if ( request.countHeader(SESSION_HEADER) != 1 ) {
        return McpHttpResponse::error(400, "The request needs one Mcp-Session-Id");
    }
    if ( !sessions.remove(request.getHeader(SESSION_HEADER)) ) {
        return McpHttpResponse::error(404, "The session does not exist");
    }
    return McpHttpResponse(200);
}

void
McpHttpEndpoint::closeSessions()
{
    sessions.clear();
}
