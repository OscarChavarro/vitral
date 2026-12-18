#ifndef __SOUND_PLAYER_OPTIONS__
#define __SOUND_PLAYER_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"

class CommandLineParser;

/**
The options of the program: the wave file it writes, if any
*/
class SoundPlayerOptions : public CommandLineOptionGroup {
  private:
    FileOption output;

  public:
    SoundPlayerOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    /**
    The wave file to write, or an empty name to play the sound
    */
    const java::String &getOutputFile() const;
};

#endif
