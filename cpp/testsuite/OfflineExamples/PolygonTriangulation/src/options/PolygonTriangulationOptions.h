#ifndef __POLYGON_TRIANGULATION_OPTIONS__
#define __POLYGON_TRIANGULATION_OPTIONS__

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
    static const int DEFAULT_ZONE_WIDTH = 512;
    static const int DEFAULT_ZONE_HEIGHT = 512;

    FileOption output;
    StringOption outputDirectory;
    IntegerOption zoneWidth;
    IntegerOption zoneHeight;
    ChoiceOption algorithm;
    IntegerOption triangles;
    DoubleOption edgeLength;

    static java::String baseNameOf(const java::String& path);
    static bool isNumber(const java::String& text);
    static java::String deriveOutputFileName(const java::String& inputFileName);
    static java::String resolve(const java::String& directory, const java::String& fileName);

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
