#ifndef __IMAGE_OFFLINE_OPTIONS__
#define __IMAGE_OFFLINE_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"

class CommandLineParser;

/**
The options of the program: the image file it writes
*/
class ImageOfflineOptions : public CommandLineOptionGroup {
  private:
    static const char *const DEFAULT_OUTPUT_FILE;

    FileOption output;

  public:
    ImageOfflineOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    const java::String &getOutputFile() const;
};

#endif
