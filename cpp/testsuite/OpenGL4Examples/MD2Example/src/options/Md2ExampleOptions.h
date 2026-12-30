#ifndef __MD2_EXAMPLE_OPTIONS__
#define __MD2_EXAMPLE_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "options/HostPortOption.h"
#include "options/TextPairOption.h"

class CommandLineParser;
class CommandLineParseResult;

/**
The options of the MD2 model viewer and of its connections with external
tools (`doc/agents/modularVisualizerPluginsPlan.md`); the model is the operand of
the command line (`[options] [MODEL.md2]`)
*/
class Md2ExampleOptions : public CommandLineOptionGroup {
  private:
    // Relative to the directory of this program, where it is meant to be run
    static const char *const DEFAULT_MODEL_FILE;

    FileOption events;
    FileOption commands;
    HostPortOption connect;
    TextPairOption select;
    java::String modelFile;

  public:
    Md2ExampleOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    /**
    Takes the model from the operands of a parse that succeeded
    */
    void takeOperands(const CommandLineParseResult &result);

    const java::String &getModelFile() const;

    /**
    The file of the NDJSON events of reading the model, or empty for none
    */
    const java::String &getEventsFile() const;

    /**
    The file polled for `GuiViewerCommand` lines, or empty for none
    */
    const java::String &getCommandsFile() const;

    /**
    Whether the viewer connects to an external tool (`getConnectHost`,
    `getConnectPort`)
    */
    bool shouldConnect() const;
    const java::String &getConnectHost() const;
    int getConnectPort() const;

    /**
    Whether one element is selected at start (`getSelectElementName`,
    `getSelectType`)
    */
    bool shouldSelect() const;
    const java::String &getSelectElementName() const;
    const java::String &getSelectType() const;
};

#endif
