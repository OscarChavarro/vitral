#ifndef __AUDIO_AGENT_OPTIONS__
#define __AUDIO_AGENT_OPTIONS__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

class CommandLineParser;

/**
The options of the agent: where it listens, to whom, and where its sounds are
*/
class AudioAgentOptions : public CommandLineOptionGroup
{
  private:
    StringOption address;
    IntegerOption port;
    FileOption keyFile;
    StringOption allowedOrigin;
    FileOption soundFolder;

  public:
    static const int DEFAULT_PORT = 8765;

    AudioAgentOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);
    const java::String &getAddress() const;
    int getPort() const;

    /**
    The file whose first line is the key of the clients, or an empty name
    */
    const java::String &getKeyFile() const;
    const java::String &getAllowedOrigin() const;
    const java::String &getSoundFolder() const;
};

#endif
