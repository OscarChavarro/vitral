#include "java/io/ByteArrayOutputStream.h"

#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadCommandInterpreter.h"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadMcpTool.h"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadWorkspace.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadCaptureImage.h"
#include "vsdk/toolkit/io/network/mcp/McpToolRegistry.h"

using jackson::databind::JsonNode;

static const int DEFAULT_IMAGE_SIZE = 700;

SketchpadMcpTool::SketchpadMcpTool(const SketchpadCommand &command, SketchpadWorkspace &inWorkspace)
    : McpTool(command.nameRef, command.descriptionRef, SketchpadCommandInterpreter::getSchema(command),
          command.effect == SketchpadCommand::QUERY, command.effect == SketchpadCommand::DESTRUCTIVE ||
              command.effect == SketchpadCommand::STORE_DESTRUCTIVE),
      workspace(inWorkspace)
{
}

McpToolResult
SketchpadMcpTool::capture(const JsonNode &arguments)
{
    java::ByteArrayOutputStream png;
    const SketchpadDisplayFile &file = workspace.getVisibleSession().getDisplayFile();
    if ( !SketchpadCaptureImage::writePng(file, arguments.path("size").asInt(DEFAULT_IMAGE_SIZE), png) ) {
        return McpToolResult::error("the image could not be made");
    }
    JsonNode data = JsonNode::newObject();
    data.put("stroke_count", JsonNode::newIntegralNumber(file.getStrokes().size()));
    data.put("truncated", JsonNode::newBoolean(file.isTruncated()));
    McpToolResult result = McpToolResult::json(data);
    result.addPngImage(png.toByteArray(), png.size());
    return result;
}

McpToolResult
SketchpadMcpTool::call(const JsonNode &arguments)
{
    if ( getName().equals("view_capture") && arguments.path("format").asText("png").equals("png") ) {
        return capture(arguments);
    }
    SketchpadCommandInterpreter interpreter(nullptr, &workspace);
    JsonNode data;
    const SketchpadResult result = interpreter.execute(getName(), arguments, data);
    if ( result.isOk() ) {
        return McpToolResult::json(data);
    }
    data.put("code", JsonNode::newString(SketchpadResult::getCodeName(result.getCode())));
    return McpToolResult::error(result.getMessage(), data);
}

void
SketchpadMcpTool::addAll(McpToolRegistry &registry, SketchpadWorkspace &workspace)
{
    for ( int i = 0; i < SketchpadCommandInterpreter::getCommandCount(); i++ ) {
        registry.add(new SketchpadMcpTool(SketchpadCommandInterpreter::getCommand(i), workspace));
    }
}

const char *
SketchpadMcpTool::getInstructions()
{
    return "Sketchpad (Sutherland, 1963) over the drawing that the user is seeing. Lengths are inches of the page, "
        "with y up; the default window shows from -3.5 to 3.5. Draw with line_create and arc_create: use the id of "
        "a point to connect to it, since two points at the same place are not connected. Then say what must be "
        "true with constraint_create (see constraint_types) and the drawing changes as little as possible to "
        "satisfy it. A picture can be used inside others with instance_create. Look at the result with "
        "view_capture. Store drawings with scene_save, and present them with demo_save and demo_start; "
        "demo_status says how long the present scene still lasts.";
}
