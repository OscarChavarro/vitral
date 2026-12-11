#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "VitralRasterizerOptions.h"

VitralRasterizerOptions::VitralRasterizerOptions()
    : CommandLineOptionGroup("vitralRasterizer", "Video options"),
      videoMode("video-mode", "NAME",
                "Graphics mode to start in: an svgalib mode name (G640x480x256) or number, or list to choose one "
                "from the list of modes. Without it, the largest available mode.",
                NULL) {
    addOption(videoMode);
}

void
VitralRasterizerOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Draws the examples of the VITRAL rasterizer full screen; the arrows change the example "
                          "and the mode, Escape quits.");
    parser.addGroup(*this);
}

BOOLEAN
VitralRasterizerOptions::isVideoModeGiven() const {
    return videoMode.isGiven();
}

const String &
VitralRasterizerOptions::getVideoMode() const {
    return videoMode.getValue();
}
