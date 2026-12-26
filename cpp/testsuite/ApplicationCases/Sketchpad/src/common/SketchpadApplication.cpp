#include <cstdio>

#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadCommandInterpreter.h"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadMcpTool.h"

#include "common/SketchpadApplication.h"
#include "common/SketchpadApplicationOptions.h"

using jackson::databind::JsonNode;

static const char *const PROGRAM_VERSION = "1.0";

SketchpadApplication::SketchpadApplication(const SketchpadApplicationOptions &options, bool asynchronous)
    : workspace(SketchpadSceneLibrary(options.getSceneFolder(), SketchpadApplicationOptions::SHIPPED_SCENES),
          asynchronous),
      shell(workspace, options.getOutputFolder()), dispatcher(registry, "vitral-sketchpad", PROGRAM_VERSION),
      server(dispatcher), startTime(static_cast<double>(java::System::nanoTime()))
{
    SketchpadMcpTool::addAll(registry, workspace);
    dispatcher.setInstructions(SketchpadMcpTool::getInstructions());
    dispatcher.setRequestQueue(&queue);
}

double
SketchpadApplication::getTime() const
{
    return (static_cast<double>(java::System::nanoTime()) - startTime) * 1e-6;
}

bool
SketchpadApplication::start(const SketchpadApplicationOptions &options)
{
    SketchpadCommandInterpreter interpreter(nullptr, &workspace);
    JsonNode data;
    workspace.getUserSession().getDocument().setMode(static_cast<SketchpadMode::Value>(options.getMode()));
    workspace.getUserSession().getDocument().setSaved();
    if ( options.getScene().length() > 0 ) {
        JsonNode arguments = JsonNode::newObject();
        arguments.put("name", JsonNode::newString(options.getScene()));
        const SketchpadResult result = interpreter.execute("scene_load", arguments, data);
        if ( !result.isOk() ) {
            fprintf(stderr, "Scene %s: %s\n", options.getScene().c_str(), result.getMessage().c_str());
            return false;
        }
        if ( options.isModeGiven() ) {
            workspace.getUserSession().getDocument().setMode(static_cast<SketchpadMode::Value>(options.getMode()));
            workspace.getUserSession().getDocument().setSaved();
        }
    }
    if ( options.getDemo().length() > 0 ) {
        workspace.setTime(getTime());
        const SketchpadResult result =
            workspace.getPlayer().start(options.getDemo(), workspace.getTime(), "user");
        if ( !result.isOk() ) {
            fprintf(stderr, "Demo %s: %s\n", options.getDemo().c_str(), result.getMessage().c_str());
            return false;
        }
    }
    if ( options.isServing() ) {
        if ( !server.start(options.getPort()) ) {
            fprintf(stderr, "The MCP server can not use the port %d\n", options.getPort());
            return false;
        }
        shell.setServerStatus(java::String("MCP PORT ") + java::String::valueOf(server.getPort()));
        fprintf(stderr, "MCP server: http://127.0.0.1:%d/mcp\n", server.getPort());
    }
    return true;
}

void
SketchpadApplication::update()
{
    queue.processPending();
    shell.update(getTime());
}
