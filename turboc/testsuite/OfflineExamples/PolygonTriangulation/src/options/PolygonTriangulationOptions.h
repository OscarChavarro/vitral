#ifndef __POLYGON_TRIANGULATION_OPTS__
#define __POLYGON_TRIANGULATION_OPTS__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"
#include "options/CommandLineOptions.h"

class CommandLineParser;
class CommandLineParseResult;

/**
The command line of the program, `[options] [INPUT.polygon]`: after the
parse, `toCommandLineOptions` gives the settings it means.
*/
class PolygonTriangulationOptions : public CommandLineOptionGroup {
  private:
    // Relative to the directory of this program, where it is meant to be run.
    static const char* const DEFAULT_INPUT_FILE;
    static const char* const DEFAULT_OUTPUT_DIRECTORY;
#ifdef __TURBOC__
    // Two zones side by side: a 320x240 image, for the memory of the DOS guests
    enum { DEFAULT_ZONE_WIDTH = 160, DEFAULT_ZONE_HEIGHT = 240 };
#else
    enum { DEFAULT_ZONE_WIDTH = 512 };
    enum { DEFAULT_ZONE_HEIGHT = 512 };
#endif

    FileOption output;
    StringOption outputDirectory;
    IntegerOption zoneWidth;
    IntegerOption zoneHeight;
    ChoiceOption algorithm;
    IntegerOption triangles;
    DoubleOption edgeLength;

    static String baseNameOf(const String& path);
    static BOOLEAN isNumber(const String& text);
    static String deriveOutputFileName(const String& inputFileName);
    static String resolve(const String& directory, const String& fileName);

  public:
    PolygonTriangulationOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser& parser);

    /**
    The settings of a parse that succeeded, with the input file of its
    operand
    */
    CommandLineOptions toCommandLineOptions(const CommandLineParseResult& result) const;
};

#endif
