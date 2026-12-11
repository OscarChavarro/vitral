#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "WireframeOfflineOptions.h"

const char *const WireframeOfflineOptions::DEFAULT_OUTPUT_FILE = "output.png";

WireframeOfflineOptions::WireframeOfflineOptions():
    CommandLineOptionGroup("wireframeOffline", "Output options"),
    output("output", "PNG image file to write.", DEFAULT_OUTPUT_FILE)
{
    output.setShortName('o');
    addOption(output);
}

void
WireframeOfflineOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Draws the wireframe of etc/geometry/cow.obj and the visible lines of an arrow, as seen by a fixed camera, and writes the 1024x768 image as PNG.");
    parser.addGroup(*this);
}

const java::String &
WireframeOfflineOptions::getOutputFile() const {
    return output.getValue();
}
