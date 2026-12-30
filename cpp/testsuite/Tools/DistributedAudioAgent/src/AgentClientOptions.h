#ifndef __AGENT_CLIENT_OPTIONS__
#define __AGENT_CLIENT_OPTIONS__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

class CommandLineParser;

/**
The options of the client of the agent
*/
class AgentClientOptions : public CommandLineOptionGroup
{
  private:
    StringOption url;
    FlagOption timed;

  public:
    AgentClientOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);
    const java::String &getUrl() const;
    bool isTimed() const;
};

#endif
