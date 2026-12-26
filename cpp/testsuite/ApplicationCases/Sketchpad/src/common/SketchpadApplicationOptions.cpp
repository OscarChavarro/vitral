#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadMode.h"

#include "common/SketchpadApplicationOptions.h"

const char *const SketchpadApplicationOptions::SHIPPED_SCENES = "../../../../etc/sketchpad/scenes";

const CommandLineChoice SketchpadApplicationOptions::MODES[] = {
    {"historical-1963", SketchpadMode::HISTORICAL_1963, "Only what the thesis of Sutherland has"},
    {"synthesis-1963", SketchpadMode::SYNTHESIS_1963, "Also the drawings in space and the solids of 1963"},
    {"vitral", SketchpadMode::VITRAL, "Everything, with undo"}
};

SketchpadApplicationOptions::SketchpadApplicationOptions()
    : CommandLineOptionGroup("sketchpad", "Sketchpad options"),
      mode("mode", "NAME", "How near the program stays to those of 1963.", MODES, 3, SketchpadMode::VITRAL),
      scene("scene", "NAME", "Scene of the library to start with.", nullptr),
      demo("demo", "NAME", "Demo of the library to play at the start.", nullptr),
      scenes("scenes", "DIR", "Folder of the scenes and demos of the user. Those of the program can also be used, "
          "and are not changed.", "output/scenes"),
      outputDir("output-dir", "DIR", "Folder of the drawings made with PLOT.", "output"),
      mcp("mcp", "Start the MCP server for AI agents, only for this computer and without a password.", false, false),
      mcpPort("mcp-port", "N", "Port of the MCP server (0: any free one).", DEFAULT_MCP_PORT)
{
    mcpPort.setRange(0, 65535);
    addOption(mode);
    addOption(scene);
    addOption(demo);
    addOption(scenes);
    addOption(outputDir);
    addOption(mcp);
    addOption(mcpPort);
}
