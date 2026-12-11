#ifndef __VITRAL_RASTERIZER_OPTIONS__
#define __VITRAL_RASTERIZER_OPTIONS__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

class CommandLineParser;

// The options of vitral_rasterizer: the graphics mode it starts in. Without it, the largest available mode.
class VitralRasterizerOptions : public CommandLineOptionGroup {
  public:
    VitralRasterizerOptions();

    // Declares the command line of the program on parser (not copied: the options must outlive it).
    void configure(CommandLineParser &parser);

    BOOLEAN isVideoModeGiven() const;
    // The mode as written: an svgalib name (G640x480x256), a number, or list.
    const String &getVideoMode() const;

  private:
    StringOption videoMode;
};

#endif
