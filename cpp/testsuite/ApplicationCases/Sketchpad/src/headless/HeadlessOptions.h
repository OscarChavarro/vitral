#ifndef __HEADLESS_OPTIONS__
#define __HEADLESS_OPTIONS__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"

/**
The options of the variant without a window.
*/
class HeadlessOptions : public CommandLineOptionGroup {
  private:
    static const int DEFAULT_CAPTURE_SIZE = 1024;

    FlagOption mcpStdio;
    FileOption commands;
    FileOption capture;
    IntegerOption captureSize;
    FileOption plot;

  public:
    HeadlessOptions();

    bool isServingStdio() const { return mcpStdio.getValue(); }
    bool hasCommands() const { return commands.isGiven(); }
    const java::String &getCommandFile() const { return commands.getValue(); }
    bool hasCapture() const { return capture.isGiven(); }
    const java::String &getCaptureFile() const { return capture.getValue(); }
    int getCaptureSize() const { return captureSize.getValue(); }
    bool hasPlot() const { return plot.isGiven(); }
    const java::String &getPlotFile() const { return plot.getValue(); }
};

#endif
