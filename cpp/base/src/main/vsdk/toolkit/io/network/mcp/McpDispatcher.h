#ifndef __MCP_DISPATCHER__
#define __MCP_DISPATCHER__

#include "java/lang/String.h"
#include "jackson/databind/JsonNode.h"
#include "vsdk/toolkit/io/network/mcp/McpReply.h"
#include "vsdk/toolkit/io/network/mcp/McpRequestQueue.h"
#include "vsdk/toolkit/io/network/mcp/McpSession.h"
#include "vsdk/toolkit/io/network/mcp/McpToolRegistry.h"

/**
Answers the messages of the Model Context Protocol, JSON-RPC 2.0, for the
tools of a registry: `initialize`, `server/discover`, `ping`, `tools/list`
and `tools/call`. It does not know about transports.

It is configured before the servers start; then it does not change, and
several threads can use it. Only the tools need the main thread: with a
queue, the calls go through it, and the rest is answered at once even if the
application is busy.

Arguments that do not follow the schema of the tool, as the failures of the
tools, are results with `isError`, that the agent reads; an unknown tool is a
JSON-RPC error.
*/
class McpDispatcher {
private:
    /// BORROW: registry of tools of the caller; must outlive this object; never deleted here.
    const McpToolRegistry &registry;
    java::String serverName;
    java::String serverVersion;
    java::String instructions;
    /// BORROW: queue of the application; must outlive this dispatcher; null to run the tools in the
    /// thread of the message; never deleted here.
    McpRequestQueue *queueRef;

    McpDispatcher(const McpDispatcher &);
    McpDispatcher &operator=(const McpDispatcher &);

    McpReply dispatchBatch(const jackson::databind::JsonNode &messages, McpSession &session) const;
    McpReply dispatchOne(const jackson::databind::JsonNode &message, McpSession &session,
        bool isInBatch) const;
    McpReply dispatchStateless(const jackson::databind::JsonNode &request) const;
    McpReply dispatchInSession(const jackson::databind::JsonNode &request, McpSession &session,
        bool isInBatch) const;
    McpReply initialize(const jackson::databind::JsonNode &request, McpSession &session) const;
    McpReply discover(const jackson::databind::JsonNode &request) const;
    McpReply listTools(const jackson::databind::JsonNode &request, const java::String &version) const;
    McpReply callTool(const jackson::databind::JsonNode &request, const java::String &version) const;
    jackson::databind::JsonNode serverInformation() const;
    McpReply success(const jackson::databind::JsonNode &request,
        const jackson::databind::JsonNode &result, const java::String &version) const;

public:
    /**
    @param registry the tools; must outlive this dispatcher
    @param serverName name of the application for the clients
    @param serverVersion its version
    */
    McpDispatcher(const McpToolRegistry &registry, const java::String &serverName,
        const java::String &serverVersion);

    /**
    @param text what an agent should know to use the tools together
    */
    void setInstructions(const java::String &text);

    /// BORROW: `queueRef`: must outlive this dispatcher; null for none; never deleted here.
    void setRequestQueue(McpRequestQueue *queueRef);

    /// BORROW (return): queue of the application, or null; never deleted by the caller.
    McpRequestQueue *getRequestQueue() const { return queueRef; }

    /**
    Answers a message, or a batch of them in the revision that has batches.
    @param message tree of the message, as `McpProtocol::parse` gives it; the
    missing node is answered as a text that can not be read
    @param session state of the client; `initialize` changes it
    */
    McpReply dispatch(const jackson::databind::JsonNode &message, McpSession &session) const;

    /**
    As the other one, for a text.
    */
    McpReply dispatch(const java::String &text, McpSession &session) const;
};

#endif
