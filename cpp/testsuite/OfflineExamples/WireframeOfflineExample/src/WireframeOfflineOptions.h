#ifndef __WIREFRAME_OFFLINE_OPTIONS__
#define __WIREFRAME_OFFLINE_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"

class CommandLineParser;

/**
The options of the program: the image file it writes
*/
class WireframeOfflineOptions : public CommandLineOptionGroup {
  private:
    static const char *const DEFAULT_OUTPUT_FILE;

    FileOption output;

  public:
    WireframeOfflineOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    const java::String &getOutputFile() const;
};

#endif
