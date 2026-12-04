#ifndef __COMMAND_LINE_PARSER__
#define __COMMAND_LINE_PARSER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "options/CommandLineOptions.h"

class CommandLineParser {
  private:
    // Relative to the directory of this program, where it is meant to be run.
    static const char* const DEFAULT_INPUT_FILE;
    static const char* const DEFAULT_OUTPUT_DIRECTORY;
#ifdef __TURBOC__
    // Two zones side by side: a 320x240 image, for the memory of the DOS guests
    enum { DEFAULT_ZONE_WIDTH = 160, DEFAULT_ZONE_HEIGHT = 240 };
#else
    enum { DEFAULT_ZONE_WIDTH = 512, DEFAULT_ZONE_HEIGHT = 512 };
#endif

    static String requireValue(int argc, char* argv[], int index, const String& option);
    static int parsePositiveInt(const String& value, const String& option);
    static double parsePositiveDouble(const String& value, const String& option);
    static String parseAlgorithmName(const String& value);
    static String baseNameOf(const String& path);
    static BOOLEAN isNumber(const String& text);
    static String deriveOutputFileName(const String& inputFileName);
    static String resolve(const String& directory, const String& fileName);

  public:
    /// Throws a VSDKFatalException if the arguments are not valid.
    static CommandLineOptions parse(int argc, char* argv[]);
    static void printUsage();
};

#endif
