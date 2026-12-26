#ifndef __MCP_TOOL_REGISTRY__
#define __MCP_TOOL_REGISTRY__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "jackson/databind/JsonNode.h"
#include "vsdk/toolkit/io/network/mcp/McpTool.h"

/**
The tools of an application, in the order in which they were added, and their
owner. All of them are added before the servers start: from then on the
registry is read by several threads and must not change.
*/
class McpToolRegistry {
private:
    /// OWN: the elements are deleted in the destructor.
    java::ArrayList<McpTool *> tools;

    McpToolRegistry(const McpToolRegistry &);
    McpToolRegistry &operator=(const McpToolRegistry &);

public:
    McpToolRegistry();
    ~McpToolRegistry();

    /**
    @throws IllegalArgumentException when there is a tool with that name (the
    new one is deleted)
    */
    /// OWN: `tool`: ownership passes to this registry; deleted in the destructor.
    void add(McpTool *tool);

    long size() const;

    /// BORROW (return): tool of this registry; valid while it lives; never deleted by the caller.
    McpTool *get(long index) const;

    /// BORROW (return): tool of this registry, or null if none has the name; valid while it lives;
    /// never deleted by the caller.
    McpTool *find(const java::String &name) const;

    /**
    @return what is wrong in the arguments of a call to the tool, or an empty
    text
    */
    static java::String validate(const McpTool &tool, const jackson::databind::JsonNode &arguments);
};

#endif
