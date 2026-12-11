#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "Rasterizer2DOptions.h"

const char *const Rasterizer2DOptions::DEFAULT_OUTPUT_FILE = "output1.png";

const CommandLineChoice Rasterizer2DOptions::MODES[] = {
    {"line", Rasterizer2DOptions::LINE, "A star of red lines from the point (320, 240)"},
    {"polygon", Rasterizer2DOptions::POLYGON, "A filled polygon with a hole, with a yellow border"},
    {"smooth", Rasterizer2DOptions::SMOOTH, "A polygon with a hole filled with interpolated vertex colors, over a "
        "test pattern"}
};

Rasterizer2DOptions::Rasterizer2DOptions():
    CommandLineOptionGroup("rasterizer2D", "Rasterizer options"),
    mode("mode", "MODE", "Drawing to make.", MODES, MODE_COUNT, LINE),
    output("output", "PNG image file to write.", DEFAULT_OUTPUT_FILE),
    width("width", "N", "Width of the image, in pixels.", DEFAULT_OUTPUT_WIDTH),
    height("height", "N", "Height of the image, in pixels.", DEFAULT_OUTPUT_HEIGHT)
{
    output.setShortName('o');
    width.setMinimum(1);
    height.setMinimum(1);
    addOption(mode);
    addOption(output);
    addOption(width);
    addOption(height);
}

void
Rasterizer2DOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Draws lines or polygons with the VITRAL 2D rasterizer and writes the image as PNG.");
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

Rasterizer2DOptions::Mode
Rasterizer2DOptions::getMode() const {
    return static_cast<Mode>(mode.getValue());
}

const java::String &
Rasterizer2DOptions::getOutputFile() const {
    return output.getValue();
}

int
Rasterizer2DOptions::getWidth() const {
    return width.getValue();
}

int
Rasterizer2DOptions::getHeight() const {
    return height.getValue();
}
