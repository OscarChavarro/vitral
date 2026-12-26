#ifndef __MCP_PENDING_CALL__
#define __MCP_PENDING_CALL__

#include "jackson/databind/JsonNode.h"
#include "vsdk/toolkit/io/network/mcp/McpTool.h"
#include "vsdk/toolkit/io/network/mcp/McpToolResult.h"

/**
A call inside a `McpRequestQueue`. Its state is protected by the lock of the
queue; the result is written by the main thread before the state is
`FINISHED`.
*/
class McpPendingCall {
public:
    /// ABANDONED: nobody waits for the result of a running call; the main
    /// thread deletes it
    enum State { WAITING, RUNNING, FINISHED, ABANDONED };

private:
    /// BORROW: tool of the registry; must outlive this call; never deleted here.
    McpTool *toolRef;
    jackson::databind::JsonNode arguments;
    McpToolResult result;
    State state;

    McpPendingCall(const McpPendingCall &);
    McpPendingCall &operator=(const McpPendingCall &);

public:
    /// BORROW: `toolRef`: tool of the registry; must outlive this call; never deleted here.
    McpPendingCall(McpTool *toolRef, const jackson::databind::JsonNode &arguments)
        : toolRef(toolRef), arguments(arguments), state(WAITING) {}

    void run() { result = toolRef->callSafely(arguments); }

    const McpToolResult &getResult() const { return result; }
    State getState() const { return state; }
    void setState(State value) { state = value; }
};

#endif
