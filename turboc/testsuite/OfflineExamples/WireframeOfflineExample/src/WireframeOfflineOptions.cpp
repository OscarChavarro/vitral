#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "WireframeOfflineOptions.h"

const char *const WireframeOfflineOptions::DEFAULT_OUTPUT_FILE = "output.ppm";

WireframeOfflineOptions::WireframeOfflineOptions():
    CommandLineOptionGroup("wireframeOffline", "Output options"),
    output("output", "PPM image file to write.", DEFAULT_OUTPUT_FILE)
{
    output.setShortName('o');
    addOption(output);
}

void
WireframeOfflineOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Draws the wireframe of etc/geometry/cow.obj and the visible lines of an arrow, as seen by a fixed camera, and writes the 320x240 image as PPM.");
    parser.addGroup(*this);
}

const String &
WireframeOfflineOptions::getOutputFile() const {
    return output.getValue();
}
