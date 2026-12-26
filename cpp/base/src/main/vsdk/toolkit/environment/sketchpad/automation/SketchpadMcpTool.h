#ifndef __SKETCHPAD_MCP_TOOL__
#define __SKETCHPAD_MCP_TOOL__

#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadCommand.h"
#include "vsdk/toolkit/io/network/mcp/McpTool.h"

class McpToolRegistry;
class SketchpadWorkspace;

/**
A command of `SketchpadCommandInterpreter` as a tool for the agents.
*/
class SketchpadMcpTool : public McpTool {
  private:
    SketchpadWorkspace &workspace;

    McpToolResult capture(const jackson::databind::JsonNode &arguments);

  public:
    SketchpadMcpTool(const SketchpadCommand &command, SketchpadWorkspace &inWorkspace);

    McpToolResult call(const jackson::databind::JsonNode &arguments) override;

    /**
    Gives all the commands to a registry
    @param workspace must live longer than the registry
    */
    static void addAll(McpToolRegistry &registry, SketchpadWorkspace &workspace);
    /** @return what a client must know before it uses the tools */
    static const char *getInstructions();
};

#endif
