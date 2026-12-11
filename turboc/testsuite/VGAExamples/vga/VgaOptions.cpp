#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "programs/vga/VgaOptions.h"

VgaOptions::VgaOptions()
    : CommandLineOptionGroup("vga", "Video options"),
      videoMode("video-mode", "NAME",
                "Video mode to show: an svgalib mode name (G640x480x16) or number, text, or list to choose one from "
                "the list of modes. Without it, a menu offers the modes.",
                NULL) {
    addOption(videoMode);
}

void
VgaOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Shows a test picture in a VGA or SVGA video mode, with the palettes of etc/palettes in "
                          "256 color modes.");
    parser.addGroup(*this);
}

BOOLEAN
VgaOptions::isVideoModeGiven() const {
    return videoMode.isGiven();
}

const String &
VgaOptions::getVideoMode() const {
    return videoMode.getValue();
}
