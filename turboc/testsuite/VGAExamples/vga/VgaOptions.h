#ifndef __PROGRAMS_VGA_OPTIONS__
#define __PROGRAMS_VGA_OPTIONS__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

class CommandLineParser;

// The options of vga: the video mode to show. Without it, the program offers a menu of the modes.
class VgaOptions : public CommandLineOptionGroup {
  public:
    VgaOptions();

    // Declares the command line of the program on parser (not copied: the options must outlive it).
    void configure(CommandLineParser &parser);

    BOOLEAN isVideoModeGiven() const;
    // The mode as written: an svgalib name (G640x480x16), a number, text, or list.
    const String &getVideoMode() const;

  private:
    StringOption videoMode;
};

#endif
