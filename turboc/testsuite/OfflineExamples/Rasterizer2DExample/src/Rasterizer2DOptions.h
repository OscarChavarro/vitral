#ifndef __RASTERIZER_2D_OPTIONS__
#define __RASTERIZER_2D_OPTIONS__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"

class CommandLineParser;

/**
The options of the 2D rasterizer example: which drawing to make, and the
file and size of the image it writes

Turbo C++ port note: the image is written as PPM (`output1.ppm`), not as PNG.
*/
class Rasterizer2DOptions : public CommandLineOptionGroup {
  public:
    enum Mode {
        LINE = 0,
        POLYGON = 1,
        SMOOTH = 2
    };

  private:
    static const char *const DEFAULT_OUTPUT_FILE;
    enum { DEFAULT_OUTPUT_WIDTH = 640 };
    enum { DEFAULT_OUTPUT_HEIGHT = 480 };
    static const CommandLineChoice MODES[];
    enum { MODE_COUNT = 3 };

    ChoiceOption mode;
    FileOption output;
    IntegerOption width;
    IntegerOption height;

  public:
    Rasterizer2DOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    Mode getMode() const;
    const String &getOutputFile() const;
    int getWidth() const;
    int getHeight() const;
};

#endif
