#ifndef __SKETCHPAD_APPLICATION_OPTIONS__
#define __SKETCHPAD_APPLICATION_OPTIONS__

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

/**
The options of all the variants of the application.
*/
class SketchpadApplicationOptions : public CommandLineOptionGroup {
  private:
    static const CommandLineChoice MODES[];
    static const int DEFAULT_MCP_PORT = 8963;

    ChoiceOption mode;
    StringOption scene;
    StringOption demo;
    StringOption scenes;
    StringOption outputDir;
    FlagOption mcp;
    IntegerOption mcpPort;

  public:
    /** Scenes that come with the program, from its folder */
    static const char *const SHIPPED_SCENES;

    SketchpadApplicationOptions();

    int getMode() const { return mode.getValue(); }
    bool isModeGiven() const { return mode.isGiven(); }
    java::String getScene() const { return scene.isGiven() ? scene.getValue() : java::String(""); }
    java::String getDemo() const { return demo.isGiven() ? demo.getValue() : java::String(""); }
    java::String getSceneFolder() const { return scenes.getValue(); }
    java::String getOutputFolder() const { return outputDir.getValue(); }
    bool isServing() const { return mcp.getValue(); }
    int getPort() const { return mcpPort.getValue(); }
};

#endif
