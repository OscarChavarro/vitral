#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"
#include "vsdk/toolkit/io/network/mcp/McpStdioServer.h"
#include "McpTestTools.h"

namespace {

std::string serve(const std::string &input, int maximumSize = McpStdioServer::DEFAULT_MAXIMUM_MESSAGE_SIZE)
{
    McpToolRegistry registry;
    registry.add(new McpAddTestTool());
    const McpDispatcher dispatcher(registry, "tests", "1.0");
    java::ByteArrayInputStream in(reinterpret_cast<const unsigned char *>(input.data()),
        static_cast<int>(input.size()));
    java::ByteArrayOutputStream out;
    McpStdioServer server(dispatcher, &in, &out);
    server.setMaximumMessageSize(maximumSize);
    server.run();
    return out.size() == 0 ? "" :
        std::string(reinterpret_cast<const char *>(out.toByteArray()), static_cast<size_t>(out.size()));
}

const std::string INITIALIZE = "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":"
    "{\"protocolVersion\":\"2025-11-25\",\"capabilities\":{},\"clientInfo\":{\"name\":\"t\",\"version\":\"1\"}}}\n";
const std::string PING = "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"ping\"}";
const std::string PONG = "{\"jsonrpc\":\"2.0\",\"id\":2,\"result\":{}}\n";
const std::string PARSE_ERROR = "{\"jsonrpc\":\"2.0\",\"error\":{\"code\":-32700,\"message\":\"The message is not JSON\"}}\n";

}

TEST(McpStdioServerTest, given_aConversation_when_served_then_eachAnswerIsALine)
{
    // Action
    const std::string output = serve(INITIALIZE +
        "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}\n"
        "\r\n"
        "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\",\"params\":"
        "{\"name\":\"add\",\"arguments\":{\"a\":1,\"b\":2}}}\r\n" + PING);

    // Assert
    ASSERT_EQ(3, std::count(output.begin(), output.end(), '\n'));
    EXPECT_NE(std::string::npos, output.find("\"structuredContent\":{\"sum\":3.0}"));
    EXPECT_EQ(PONG, output.substr(output.size() - PONG.size()));
}

TEST(McpStdioServerTest, given_wrongLines_when_served_then_theNextOnesAreAnswered)
{
    EXPECT_EQ(PARSE_ERROR + PONG, serve("not json\n" + PING + "\n"));
    EXPECT_EQ(PARSE_ERROR + PONG, serve(std::string(200, 'x') + "\n" + PING + "\n", 100));
    EXPECT_EQ(PARSE_ERROR + PONG, serve(PING + std::string(1, '\0') + "\n" + PING + "\n"));
    EXPECT_EQ("", serve(""));
}
