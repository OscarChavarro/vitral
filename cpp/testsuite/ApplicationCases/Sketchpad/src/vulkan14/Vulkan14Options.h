#ifndef __VULKAN_14_OPTIONS__
#define __VULKAN_14_OPTIONS__

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"

class CrtDisplay;

/**
The options of the variant with the simulated CRT.
*/
class Vulkan14Options : public CommandLineOptionGroup {
  private:
    static const CommandLineChoice PHOSPHORS[];
    static const CommandLineChoice ORDERS[];
    static const int DEFAULT_CAPTURE_FRAMES = 120;

    ChoiceOption phosphor;
    ChoiceOption order;
    FlagOption storage;
    FlagOption tube;
    FlagOption spotRate;
    FlagOption vsync;
    FileOption capture;
    IntegerOption frames;

  public:
    Vulkan14Options();

    void applyTo(CrtDisplay &display) const;
    bool useVsync() const { return vsync.getValue(); }
    bool isCapture() const { return capture.isGiven(); }
    const java::String &getCaptureFile() const { return capture.getValue(); }
    int getCaptureFrames() const { return frames.getValue(); }
};

#endif
