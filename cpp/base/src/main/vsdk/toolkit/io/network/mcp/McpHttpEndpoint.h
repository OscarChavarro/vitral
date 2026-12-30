#ifndef __MCP_HTTP_ENDPOINT__
#define __MCP_HTTP_ENDPOINT__

#include "java/lang/String.h"
#include "jackson/databind/JsonNode.h"
#include "vsdk/toolkit/io/network/mcp/McpDispatcher.h"
#include "vsdk/toolkit/io/network/mcp/McpHttpRequest.h"
#include "vsdk/toolkit/io/network/mcp/McpHttpResponse.h"
#include "vsdk/toolkit/io/network/mcp/McpSessionTable.h"

/**
The rules of the Streamable HTTP transport for the endpoint `/mcp`, without
sockets: which requests are refused, the sessions of the revisions with
handshake, and the headers of the revision without it. Several threads can
use it.

A web page of another site could make the browser of the user send requests
to this server, also with a name of its own that points to 127.0.0.1 (DNS
rebinding). So the `Host` must be a name of this computer, and so must the
`Origin`, that the browsers send; the other programs do not send it.
*/
class McpHttpEndpoint {
private:
    static const long MAXIMUM_SESSIONS = 64;

    /// BORROW: dispatcher of the caller; must outlive this object; never deleted here.
    const McpDispatcher &dispatcher;
    McpSessionTable sessions;

    McpHttpEndpoint(const McpHttpEndpoint &);
    McpHttpEndpoint &operator=(const McpHttpEndpoint &);

    /// @return true for a host of this computer, with a port or without it
    static bool isLocalAuthority(const java::String &authority);
    static bool isLocalOrigin(const java::String &origin);
    static java::String findStatelessProblem(const McpHttpRequest &request,
        const jackson::databind::JsonNode &message);
    static McpHttpResponse toResponse(const McpReply &reply);

    McpHttpResponse answerPost(const McpHttpRequest &request);
    McpHttpResponse answerStateless(const McpHttpRequest &request,
        const jackson::databind::JsonNode &message);
    McpHttpResponse answerInitialize(const jackson::databind::JsonNode &message);
    McpHttpResponse answerInSession(const McpHttpRequest &request,
        const jackson::databind::JsonNode &message);
    McpHttpResponse answerDelete(const McpHttpRequest &request);

public:
    static const int ACCEPTED = 0;

    /// @param dispatcher must outlive this endpoint
    explicit McpHttpEndpoint(const McpDispatcher &dispatcher);

    /**
    Checks a request before its body is read.
    @return a response of status `ACCEPTED`, or the one that refuses it
    */
    McpHttpResponse checkHead(const McpHttpRequest &request) const;

    /**
    Answers a request, with its body, that `checkHead` accepted.
    */
    McpHttpResponse answer(const McpHttpRequest &request);

    void closeSessions();
};

#endif
