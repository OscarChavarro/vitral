#include <gtest/gtest.h>

#include <string>

#include "vsdk/toolkit/io/json/JsonWriter.h"
#include "vsdk/toolkit/io/network/mcp/McpDispatcher.h"
#include "vsdk/toolkit/io/network/mcp/McpProtocol.h"
#include "McpTestTools.h"

using jackson::databind::JsonNode;

namespace {

class McpDispatcherTest : public testing::Test {
protected:
    McpToolRegistry registry;
    /// BORROW: owned by `registry`
    McpAddTestTool *addRef;
    McpDispatcher dispatcher;
    McpSession session;

    McpDispatcherTest() : addRef(new McpAddTestTool()), dispatcher(registry, "tests", "1.0")
    {
        registry.add(addRef);
        registry.add(new McpFailingTestTool());
    }

    JsonNode send(const std::string &text)
    {
        return dispatcher.dispatch(java::String(text.c_str()), session).getMessage();
    }

    std::string sendText(const std::string &text)
    {
        return JsonWriter::toString(send(text)).c_str();
    }

    void initialize(const char *version)
    {
        session = McpSession();
        send(std::string("{\"jsonrpc\":\"2.0\",\"id\":0,\"method\":\"initialize\",\"params\":"
            "{\"protocolVersion\":\"") + version + "\",\"capabilities\":{},\"clientInfo\":{}}}");
        ASSERT_STREQ(version, session.getProtocolVersion().c_str());
    }

    long errorOf(const std::string &text)
    {
        return static_cast<long>(send(text).path("error").path("code").asDouble());
    }
};

const char *const CALL =
    "{\"jsonrpc\":\"2.0\",\"id\":\"c\",\"method\":\"tools/call\",\"params\":"
    "{\"name\":\"add\",\"arguments\":{\"a\":1,\"b\":0.5}}}";

/// A request of the revision without handshake
std::string stateless(const std::string &method, const std::string &params, const char *version = "2026-07-28")
{
    return "{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"" + method + "\",\"params\":{" + params +
        "\"_meta\":{\"io.modelcontextprotocol/protocolVersion\":\"" + version +
        "\",\"io.modelcontextprotocol/clientCapabilities\":{}}}}";
}

}

TEST_F(McpDispatcherTest, given_supportedVersions_when_initialized_then_theSameIsAgreed)
{
    dispatcher.setInstructions("Draw");
    for ( const char *const version : {"2024-11-05", "2025-03-26", "2025-06-18", "2025-11-25"} ) {
        session = McpSession();
        EXPECT_EQ(std::string("{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"protocolVersion\":\"") + version +
            "\",\"capabilities\":{\"tools\":{}},\"serverInfo\":{\"name\":\"tests\",\"version\":\"1.0\"},"
            "\"instructions\":\"Draw\"}}",
            sendText(std::string("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":"
            "{\"protocolVersion\":\"") + version + "\"}}"));
    }
}

TEST_F(McpDispatcherTest, given_anotherVersion_when_initialized_then_theLatestIsOffered)
{
    const JsonNode answer = send("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":"
        "{\"protocolVersion\":\"1999-01-01\"}}");
    EXPECT_STREQ("2025-11-25", answer.path("result").path("protocolVersion").asText().c_str());
}

TEST_F(McpDispatcherTest, given_aClientWithoutSession_when_itAsks_then_onlyPingIsAnswered)
{
    EXPECT_EQ(McpProtocol::INVALID_REQUEST, errorOf(CALL));
    EXPECT_EQ(McpProtocol::INVALID_REQUEST, errorOf("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/list\"}"));
    EXPECT_EQ("{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{}}",
        sendText("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"ping\"}"));
    EXPECT_EQ(McpProtocol::INVALID_PARAMS,
        errorOf("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{}}"));
    EXPECT_FALSE(session.isInitialized());
    EXPECT_EQ(0, addRef->getCalls());
}

TEST_F(McpDispatcherTest, given_wrongMessages_when_sent_then_theErrorHasItsCode)
{
    initialize("2025-11-25");
    EXPECT_EQ(McpProtocol::PARSE_ERROR, errorOf("{\"jsonrpc\":"));
    EXPECT_EQ(McpProtocol::PARSE_ERROR, errorOf(""));
    EXPECT_EQ(McpProtocol::PARSE_ERROR, errorOf("{} {}"));
    EXPECT_EQ(McpProtocol::PARSE_ERROR, errorOf("{\"a\":\"\xF1\"}"));
    EXPECT_EQ(McpProtocol::PARSE_ERROR, errorOf(std::string(100000, '[') + std::string(100000, ']')));
    EXPECT_EQ(McpProtocol::INVALID_REQUEST, errorOf("{}"));
    EXPECT_EQ(McpProtocol::INVALID_REQUEST, errorOf("{\"id\":1,\"method\":\"ping\"}"));
    EXPECT_EQ(McpProtocol::INVALID_REQUEST, errorOf("{\"jsonrpc\":\"2.0\",\"id\":null,\"method\":\"ping\"}"));
    EXPECT_EQ(McpProtocol::INVALID_REQUEST, errorOf("{\"jsonrpc\":\"2.0\",\"id\":1.5,\"method\":\"ping\"}"));
    EXPECT_EQ(McpProtocol::INVALID_REQUEST, errorOf("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":3}"));
    EXPECT_EQ(McpProtocol::METHOD_NOT_FOUND, errorOf("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"resources/list\"}"));
    EXPECT_EQ(McpProtocol::INVALID_PARAMS, errorOf("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/list\",\"params\":[]}"));
    EXPECT_EQ(McpProtocol::INVALID_PARAMS,
        errorOf("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/call\",\"params\":{\"name\":\"none\"}}"));
    EXPECT_EQ(McpProtocol::INVALID_PARAMS,
        errorOf("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/call\",\"params\":{\"name\":\"add\",\"arguments\":[]}}"));
    // The id is absent when it is not known, and repeated when it is
    EXPECT_TRUE(send("{").path("id").isMissingNode());
    EXPECT_STREQ("x", send("{\"jsonrpc\":\"2.0\",\"id\":\"x\",\"method\":\"none\"}").path("id").asText().c_str());
}

TEST_F(McpDispatcherTest, given_notifications_when_sent_then_thereIsNoAnswerAndNoCall)
{
    initialize("2025-11-25");
    EXPECT_TRUE(send("{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}").isMissingNode());
    EXPECT_TRUE(send("{\"jsonrpc\":\"2.0\",\"method\":\"tools/call\",\"params\":"
        "{\"name\":\"add\",\"arguments\":{\"a\":1,\"b\":1}}}").isMissingNode());
    EXPECT_TRUE(send("{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{}}").isMissingNode());
    EXPECT_EQ(0, addRef->getCalls());
}

TEST_F(McpDispatcherTest, given_theTools_when_listed_then_theyHaveTheFieldsOfTheVersion)
{
    const char *const LIST = "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/list\"}";
    initialize("2025-11-25");
    const JsonNode tools = send(LIST).path("result").path("tools");
    ASSERT_EQ(2, tools.size());
    EXPECT_STREQ("add", tools.path(0L).path("name").asText().c_str());
    EXPECT_STREQ("Adds two numbers", tools.path(0L).path("description").asText().c_str());
    EXPECT_TRUE(tools.path(0L).path("inputSchema").path("properties").isObject());
    EXPECT_STREQ("{\"readOnlyHint\":true,\"destructiveHint\":false}",
        JsonWriter::toString(tools.path(0L).path("annotations")).c_str());
    EXPECT_EQ(McpProtocol::INVALID_PARAMS, errorOf(
        "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/list\",\"params\":{\"cursor\":\"a\"}}"));

    initialize("2024-11-05");
    EXPECT_TRUE(send(LIST).path("result").path("tools").path(0L).path("annotations").isMissingNode());
}

TEST_F(McpDispatcherTest, given_aCall_when_sent_then_theResultHasTheFieldsOfTheVersion)
{
    initialize("2025-06-18");
    EXPECT_EQ("{\"jsonrpc\":\"2.0\",\"id\":\"c\",\"result\":{\"content\":[{\"type\":\"text\",\"text\":"
        "\"{\\\"sum\\\":1.5}\"}],\"structuredContent\":{\"sum\":1.5},\"isError\":false}}", sendText(CALL));
    initialize("2025-03-26");
    EXPECT_TRUE(send(CALL).path("result").path("structuredContent").isMissingNode());
    EXPECT_EQ(2, addRef->getCalls());
}

TEST_F(McpDispatcherTest, given_callsThatFail_when_sent_then_theAgentReadsTheErrorInTheResult)
{
    initialize("2025-11-25");
    const JsonNode invalid = send("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/call\",\"params\":"
        "{\"name\":\"add\",\"arguments\":{\"a\":1}}}").path("result");
    EXPECT_TRUE(invalid.path("isError").asBoolean());
    EXPECT_STREQ("Invalid arguments: arguments.b is required",
        invalid.path("content").path(0L).path("text").asText().c_str());
    EXPECT_EQ(0, addRef->getCalls());

    const JsonNode failed = send("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/call\",\"params\":"
        "{\"name\":\"fail\"}}").path("result");
    EXPECT_TRUE(failed.path("isError").asBoolean());
    EXPECT_STREQ("There is no picture with id 7", failed.path("content").path(0L).path("text").asText().c_str());
}

TEST_F(McpDispatcherTest, given_aBatch_when_sent_then_onlyItsVersionAnswersIt)
{
    const std::string PING = "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"ping\"}";
    const std::string NOTE = "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}";
    initialize("2025-03-26");
    EXPECT_EQ(2, send("[" + PING + "," + NOTE + "," + CALL + "]").size());
    EXPECT_TRUE(send("[" + NOTE + "]").isMissingNode());
    EXPECT_EQ(McpProtocol::INVALID_REQUEST, errorOf("[]"));
    EXPECT_EQ(McpProtocol::INVALID_REQUEST,
        send("[3]").path(0L).path("error").path("code").asInt());
    for ( const char *const version : {"2024-11-05", "2025-06-18", "2025-11-25"} ) {
        initialize(version);
        EXPECT_EQ(McpProtocol::INVALID_REQUEST, errorOf("[" + PING + "]"));
    }
}

TEST_F(McpDispatcherTest, given_theVersionWithoutHandshake_when_itAsks_then_noSessionIsNeeded)
{
    EXPECT_EQ("{\"jsonrpc\":\"2.0\",\"id\":5,\"result\":{\"supportedVersions\":[\"2026-07-28\"],"
        "\"capabilities\":{\"tools\":{}},\"ttlMs\":0,\"cacheScope\":\"private\",\"resultType\":\"complete\","
        "\"_meta\":{\"io.modelcontextprotocol/serverInfo\":{\"name\":\"tests\",\"version\":\"1.0\"}}}}",
        sendText(stateless("server/discover", "")));
    const JsonNode list = send(stateless("tools/list", "")).path("result");
    EXPECT_EQ(2, list.path("tools").size());
    EXPECT_STREQ("complete", list.path("resultType").asText().c_str());
    EXPECT_TRUE(list.path("ttlMs").isIntegralNumber());
    const JsonNode call = send(stateless("tools/call",
        "\"name\":\"add\",\"arguments\":{\"a\":2,\"b\":2},")).path("result");
    EXPECT_DOUBLE_EQ(4.0, call.path("structuredContent").path("sum").asDouble());
    EXPECT_FALSE(session.isInitialized());
}

TEST_F(McpDispatcherTest, given_theVersionWithoutHandshake_when_itIsWrong_then_theErrorsHaveTheirStatus)
{
    // Removed in this revision
    McpReply reply = dispatcher.dispatch(java::String(stateless("ping", "").c_str()), session);
    EXPECT_EQ(McpProtocol::METHOD_NOT_FOUND, reply.getMessage().path("error").path("code").asInt());
    EXPECT_EQ(404, reply.getHttpStatus());

    reply = dispatcher.dispatch(java::String(stateless("tools/list", "", "2030-01-01").c_str()), session);
    EXPECT_EQ(400, reply.getHttpStatus());
    EXPECT_STREQ("{\"code\":-32022,\"message\":\"Unsupported protocol version\",\"data\":"
        "{\"supported\":[\"2026-07-28\"],\"requested\":\"2030-01-01\"}}",
        JsonWriter::toString(reply.getMessage().path("error")).c_str());

    EXPECT_EQ(McpProtocol::INVALID_PARAMS,
        errorOf("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"server/discover\"}"));
    EXPECT_EQ(McpProtocol::INVALID_PARAMS,
        errorOf("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/list\",\"params\":{\"_meta\":"
        "{\"io.modelcontextprotocol/protocolVersion\":\"2026-07-28\"}}}"));
}
