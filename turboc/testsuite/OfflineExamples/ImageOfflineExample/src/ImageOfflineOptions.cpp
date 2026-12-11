#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "ImageOfflineOptions.h"

const char *const ImageOfflineOptions::DEFAULT_OUTPUT_FILE = "output.ppm";

ImageOfflineOptions::ImageOfflineOptions():
    CommandLineOptionGroup("imageOffline", "Output options"),
    output("output", "PPM image file to write.", DEFAULT_OUTPUT_FILE)
{
    output.setShortName('o');
    addOption(output);
}

void
ImageOfflineOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Reads etc/images/render.jpg, resizes it to 320x240, paints its upper left quarter red and writes the result "
        "as a PPM image.");
    parser.addGroup(*this);
}

const String &
ImageOfflineOptions::getOutputFile() const {
    return output.getValue();
}
