#include <cstdio>

#include "AudioAgent.h"
#include "AudioAgentCommands.h"
#include "AudioAgentOptions.h"
#include "java/io/BufferedReader.h"
#include "java/io/FileReader.h"
#include "java/io/IOException.h"
#include "java/lang/Thread.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/io/network/webSocket/WebSocketServer.h"

/// The milliseconds between two looks at whether a client asked for the end
static const int STOP_PERIOD = 50;

/// The first line of a file, without blanks around it
static java::String
readKey(const java::String &fileName)
{
    java::FileReader file(fileName.c_str());
    java::BufferedReader reader(&file);
    java::String line;
    reader.readLine(line);
    reader.close();
    return line.trim();
}

static bool
isLoopback(const java::String &address)
{
    return address.startsWith("127.") || address.equals("localhost");
}

int
main(int argc, char **argv)
{
    AudioAgentOptions options;
    CommandLineParser parser("DistributedAudioAgent", "[options]");
    options.configure(parser);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if (CommandLineParser::reportOutcome(parser, result, &exitCode))
    {
        return exitCode;
    }

    WebSocketAccessPolicy policy;
    if (options.getKeyFile().length() > 0)
    {
        try
        {
            policy.setKey(readKey(options.getKeyFile()));
        }
        catch (const java::IOException &e)
        {
            std::fprintf(stderr, "Error: %s\n", e.getMessage().c_str());
            return 1;
        }
        if (!policy.hasKey())
        {
            std::fprintf(stderr, "Error: the key file has no key in its first line\n");
            return 1;
        }
    }
    if (!isLoopback(options.getAddress()) && !policy.hasKey())
    {
        std::fprintf(stderr, "Error: to listen to the network, the agent needs --key-file\n");
        return 1;
    }
    if (options.getAllowedOrigin().length() > 0)
    {
        policy.allowOrigin(options.getAllowedOrigin());
    }

    AudioAgent agent(options.getSoundFolder());
    AudioAgentCommands commands(agent);
    WebSocketServer server(commands, policy);
    if (!server.start(options.getAddress(), options.getPort()))
    {
        std::fprintf(stderr, "Error: can not listen on %s, port %d\n", options.getAddress().c_str(),
                     options.getPort());
        return 1;
    }
    std::printf("Listening on ws://%s:%d/\n", options.getAddress().c_str(), server.getPort());
    std::fflush(stdout);
    while (!commands.isStopRequested())
    {
        java::Thread::sleep(STOP_PERIOD);
    }
    server.stop();
    return 0;
}
