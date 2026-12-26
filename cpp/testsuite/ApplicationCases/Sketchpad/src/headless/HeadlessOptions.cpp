#include "headless/HeadlessOptions.h"

HeadlessOptions::HeadlessOptions()
    : CommandLineOptionGroup("headless", "Options without a window"),
      mcpStdio("mcp-stdio", "Serve an AI agent over the standard input and output, until the input ends.", false,
          false),
      commands("commands", "Run commands and exit: a JSON file {commands: [{command, arguments}]}. The "
          "answers go to the standard output, one in each line.", nullptr),
      capture("capture", "Write the drawing as a PNG image at the end.", nullptr),
      captureSize("capture-size", "N", "Side of the image of --capture, in pixels.", DEFAULT_CAPTURE_SIZE),
      plot("plot", "Write the drawing as SVG at the end.", nullptr)
{
    captureSize.setRange(16, 8192);
    addOption(mcpStdio);
    addOption(commands);
    addOption(capture);
    addOption(captureSize);
    addOption(plot);
}
