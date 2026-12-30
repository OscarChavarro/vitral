#include <cstdio>

#include "AgentClientListener.h"
#include "AgentClientOptions.h"
#include "java/io/IOException.h"
#include "java/lang/System.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"

int
main(int argc, char **argv)
{
    AgentClientOptions options;
    CommandLineParser parser("DistributedAudioAgentClient", "[options] MESSAGE...");
    options.configure(parser);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if (CommandLineParser::reportOutcome(parser, result, &exitCode))
    {
        return exitCode;
    }

    AgentClientListener listener;
    java::net::http::WebSocket socket(options.getUrl(), &listener);
    if (!listener.waitForConnection())
    {
        std::fprintf(stderr, "Error: the agent does not answer or does not accept this client\n");
        return 1;
    }
    try
    {
        for (int i = 0; i < result.getOperandCount(); i++)
        {
            const long long start = java::System::nanoTime();
            socket.sendText(result.getOperand(i));
            java::String answer;
            if (!listener.waitForAnswer(answer))
            {
                std::fprintf(stderr, "Error: the agent ended the connection\n");
                return 1;
            }
            const long long elapsed = java::System::nanoTime() - start;
            std::printf("%s\n", answer.c_str());
            std::fflush(stdout);
            if (options.isTimed())
            {
                std::fprintf(stderr, "%lld\n", elapsed);
            }
        }
        socket.sendClose();
    }
    catch (const java::IOException &e)
    {
        std::fprintf(stderr, "Error: %s\n", e.getMessage().c_str());
        return 1;
    }
    return 0;
}
