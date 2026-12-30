#include "AgentClientOptions.h"

#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"

AgentClientOptions::AgentClientOptions()
    : CommandLineOptionGroup("agentClient", "Client options"),
      url("url", "URL", "Address of the agent, with its key if it has one (?key=...).", "ws://127.0.0.1:8765/"),
      timed("times", "Write how long each answer took, in nanoseconds, to the standard error.", false, false)
{
    url.setShortName('u');
    timed.setShortName('t');
    addOption(url);
    addOption(timed);
}

void AgentClientOptions::configure(CommandLineParser &parser)
{
    parser.setDescription("Sends messages to a DistributedAudioAgent, one after the other, and writes each answer in "
                          "a line. Each message is a JSON object, as '{\"command\": \"listDevices\"}'.");
    parser.setOperandCount(1, 1000);
    parser.addGroup(*this);
}

const java::String &AgentClientOptions::getUrl() const
{
    return url.getValue();
}

bool AgentClientOptions::isTimed() const
{
    return timed.getValue();
}
