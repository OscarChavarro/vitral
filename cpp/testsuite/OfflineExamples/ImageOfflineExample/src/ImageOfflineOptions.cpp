#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "ImageOfflineOptions.h"

const char *const ImageOfflineOptions::DEFAULT_OUTPUT_FILE = "output.png";

ImageOfflineOptions::ImageOfflineOptions():
    CommandLineOptionGroup("imageOffline", "Output options"),
    output("output", "PNG image file to write.", DEFAULT_OUTPUT_FILE)
{
    output.setShortName('o');
    addOption(output);
}

void
ImageOfflineOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Reads etc/images/render.jpg, paints its upper left quarter red and writes the result as a PNG image.");
    parser.addGroup(*this);
}

const java::String &
ImageOfflineOptions::getOutputFile() const {
    return output.getValue();
}
