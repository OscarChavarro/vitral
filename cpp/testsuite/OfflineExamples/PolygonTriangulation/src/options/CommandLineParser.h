#ifndef __COMMAND_LINE_PARSER__
#define __COMMAND_LINE_PARSER__

#include "java/lang/String.h"
#include "options/CommandLineOptions.h"

class CommandLineParser {
  private:
    // Relative to the directory of this program, where it is meant to be run.
    static const char* const DEFAULT_INPUT_FILE;
    static const char* const DEFAULT_OUTPUT_DIRECTORY;
    static const int DEFAULT_ZONE_WIDTH = 512;
    static const int DEFAULT_ZONE_HEIGHT = 512;

    static java::String requireValue(int argc, char* argv[], int index, const java::String& option);
    static int parsePositiveInt(const java::String& value, const java::String& option);
    static double parsePositiveDouble(const java::String& value, const java::String& option);
    static java::String parseAlgorithmName(const java::String& value);
    static java::String baseNameOf(const java::String& path);
    static bool isNumber(const java::String& text);
    static java::String deriveOutputFileName(const java::String& inputFileName);
    static java::String resolve(const java::String& directory, const java::String& fileName);

  public:
    /// Throws a VSDKFatalException if the arguments are not valid.
    static CommandLineOptions parse(int argc, char* argv[]);
    static void printUsage();
};

#endif
