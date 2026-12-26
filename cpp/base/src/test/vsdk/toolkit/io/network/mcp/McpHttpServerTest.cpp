#include <gtest/gtest.h>

#include <memory>
#include <string>

#include "jackson/databind/ObjectMapper.h"
#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/lang/Runnable.h"
#include "java/lang/System.h"
#include "java/lang/Thread.h"
#include "java/net/Socket.h"
#include "vsdk/toolkit/io/network/mcp/McpHttpServer.h"
#include "McpTestTools.h"

// Real connections of this computer with itself, at a free port.

using jackson::databind::JsonNode;

namespace {

const int TIMEOUT = 30000;

struct Answer {
    int status;
    std::string head;
    std::string body;

    JsonNode json() const
    {
        jackson::databind::ObjectMapper mapper;
        return mapper.readTree(body.c_str());
    }

    int error() const { return json().path("error").path("code").asInt(); }
};

/// A client of HTTP that can also send wrong requests
class Client {
private:
    java::net::Socket socket;
    int port;

public:
    explicit Client(int port) : socket("127.0.0.1", port), port(port) { socket.setSoTimeout(TIMEOUT); }

    java::net::Socket &getSocket() { return socket; }

    void send(const std::string &text)
    {
        socket.getOutputStream()->write(reinterpret_cast<const unsigned char *>(text.data()), 0,
            static_cast<int>(text.size()));
    }

    Answer receive()
    {
        Answer answer;
        int c = 0;
        while ( answer.head.find("\r\n\r\n") == std::string::npos && (c = socket.getInputStream()->read()) >= 0 ) {
            answer.head += static_cast<char>(c);
        }
        answer.status = answer.head.size() > 12 ? std::stoi(answer.head.substr(9, 3)) : 0;
        const size_t place = answer.head.find("Content-Length: ");
        const size_t length = place == std::string::npos ? 0 : std::stoul(answer.head.substr(place + 16));
        while ( answer.body.size() < length && (c = socket.getInputStream()->read()) >= 0 ) {
            answer.body += static_cast<char>(c);
        }
        return answer;
    }

    /// @return true if the server closed the connection
    bool isClosed() { return socket.getInputStream()->read() < 0; }

    std::string head(const std::string &method, const std::string &more)
    {
        return method + " /mcp HTTP/1.1\r\nHost: 127.0.0.1:" + std::to_string(port) + "\r\n" + more;
    }

    Answer post(const std::string &body, const std::string &more = "")
    {
        send(head("POST", "Content-Type: application/json\r\nAccept: application/json, text/event-stream\r\n" +
            more + "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body));
        return receive();
    }

    /// @return the header of the new session
    std::string initialize()
    {
        const Answer answer = post("{\"jsonrpc\":\"2.0\",\"id\":0,\"method\":\"initialize\",\"params\":"
            "{\"protocolVersion\":\"2025-11-25\",\"capabilities\":{},\"clientInfo\":{}}}");
        const std::string NAME = "Mcp-Session-Id: ";
        const size_t place = answer.head.find(NAME);
        return place == std::string::npos ? "" : answer.head.substr(place, NAME.size() + 32) + "\r\n";
    }
};

const std::string PING = "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"ping\"}";
const std::string CALL = "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/call\",\"params\":"
    "{\"name\":\"add\",\"arguments\":{\"a\":1,\"b\":2}}}";
const std::string META = "\"_meta\":{\"io.modelcontextprotocol/protocolVersion\":\"2026-07-28\","
    "\"io.modelcontextprotocol/clientCapabilities\":{}}";
const std::string STATELESS_CALL = "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\",\"params\":"
    "{\"name\":\"add\",\"arguments\":{\"a\":1,\"b\":2}," + META + "}}";

/// Server whose tools run in the thread of each client
class McpHttpServerTest : public testing::Test {
protected:
    McpToolRegistry registry;
    McpDispatcher dispatcher;
    McpHttpServer server;

    McpHttpServerTest() : dispatcher(registry, "tests", "1.0"), server(dispatcher)
    {
        registry.add(new McpAddTestTool());
    }

    void SetUp() override { ASSERT_TRUE(server.start(0)); }

    /// The answer to one request in a new connection, or to something else
    Answer exchange(const std::string &text)
    {
        Client client(server.getPort());
        client.send(text);
        return client.receive();
    }
};

const std::string TYPE = "Content-Type: application/json\r\n";
const std::string BODY = "Content-Length: " + std::to_string(PING.size()) + "\r\n\r\n" + PING;

}

TEST_F(McpHttpServerTest, given_aClient_when_itConverses_then_oneConnectionServesAll)
{
    // 1. Arrange
    Client client(server.getPort());

    // Action, Assert
    const std::string session = client.initialize();
    ASSERT_FALSE(session.empty());
    const std::string VERSION = "MCP-Protocol-Version: 2025-11-25\r\n";
    const Answer note = client.post("{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}", session + VERSION);
    EXPECT_EQ(202, note.status);
    EXPECT_EQ("", note.body);
    EXPECT_EQ(1, client.post("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/list\"}", session)
        .json().path("result").path("tools").size());
    const Answer call = client.post(CALL, session + VERSION);
    EXPECT_EQ(200, call.status);
    EXPECT_NE(std::string::npos, call.head.find("Content-Type: application/json\r\n"));
    EXPECT_EQ(std::string::npos, call.head.find("Access-Control"));
    EXPECT_DOUBLE_EQ(3.0, call.json().path("result").path("structuredContent").path("sum").asDouble());
}

TEST_F(McpHttpServerTest, given_sessions_when_usedAndDeleted_then_theStatusFollowsTheProtocol)
{
    Client client(server.getPort());
    const std::string session = client.initialize();
    EXPECT_NE(session, client.initialize());
    EXPECT_EQ(400, client.post(PING).status);
    EXPECT_EQ(404, client.post(PING, "Mcp-Session-Id: 0123\r\n").status);
    EXPECT_EQ(400, client.post(PING, session + session).status);
    EXPECT_EQ(400, client.post(PING, session + "MCP-Protocol-Version: 1999-01-01\r\n").status);
    EXPECT_EQ(200, client.post(PING, session).status);
    client.send(client.head("DELETE", session + "\r\n"));
    EXPECT_EQ(200, client.receive().status);
    EXPECT_EQ(404, client.post(PING, session).status);
    client.send(client.head("DELETE", session + "\r\n"));
    EXPECT_EQ(404, client.receive().status);
    client.send(client.head("DELETE", "\r\n"));
    EXPECT_EQ(400, client.receive().status);
}

TEST_F(McpHttpServerTest, given_foreignOriginsAndHosts_when_theyAsk_then_theyAreRefused)
{
    for ( const char *const origin : {"http://localhost:3000", "https://127.0.0.1", "http://[::1]:8080"} ) {
        Client client(server.getPort());
        EXPECT_EQ(400, client.post(PING, std::string("Origin: ") + origin + "\r\n").status) << origin;
    }
    for ( const char *const origin : {"https://example.com", "null", "http://localhost.example.com",
            "http://127.0.0.1.example.com:80", "http://localhost@example.com", "file://localhost", "",
            "http://localhost:80/../x"} ) {
        Client client(server.getPort());
        EXPECT_EQ(403, client.post(PING, std::string("Origin: ") + origin + "\r\n").status) << origin;
    }
    // The page of a name that its owner points to 127.0.0.1
    const std::string REBOUND = "POST /mcp HTTP/1.1\r\nHost: attacker.example:80\r\n" + TYPE + BODY;
    EXPECT_EQ(403, exchange(REBOUND).status);
    EXPECT_EQ(400, exchange("POST /mcp HTTP/1.1\r\n" + TYPE + BODY).status);
    EXPECT_EQ(400, exchange("POST /mcp HTTP/1.1\r\nHost: localhost\r\nHost: localhost\r\n" + TYPE + BODY).status);
}

TEST_F(McpHttpServerTest, given_otherMethodsPathsAndTypes_when_asked_then_eachOneHasItsStatus)
{
    Client client(server.getPort());
    client.send(client.head("GET", "Accept: text/event-stream\r\n\r\n"));
    const Answer get = client.receive();
    EXPECT_EQ(405, get.status);
    EXPECT_NE(std::string::npos, get.head.find("Allow: POST, DELETE\r\n"));
    client.send(client.head("OPTIONS", "Origin: http://localhost\r\n\r\n"));
    const Answer options = client.receive();
    EXPECT_EQ(405, options.status);
    EXPECT_EQ(std::string::npos, options.head.find("Access-Control"));
    const std::string HOST = "Host: localhost\r\n";
    EXPECT_EQ(404, exchange("POST /other HTTP/1.1\r\n" + HOST + TYPE + BODY).status);
    EXPECT_EQ(415, exchange("POST /mcp HTTP/1.1\r\n" + HOST + "Content-Type: text/plain\r\n" + BODY).status);
    EXPECT_EQ(415, exchange("POST /mcp HTTP/1.1\r\n" + HOST + BODY).status);
    EXPECT_EQ(406, exchange("POST /mcp HTTP/1.1\r\n" + HOST + TYPE + "Accept: text/html\r\n" + BODY).status);
}

TEST_F(McpHttpServerTest, given_malformedRequests_when_sent_then_theyAreRefusedAndTheConnectionEnds)
{
    const std::string HEAD = "POST /mcp HTTP/1.1\r\nHost: localhost\r\n" + TYPE;
    const struct { int status; std::string text; } CASES[] = {
        {400, "hello\r\n\r\n"},
        {400, "POST  /mcp HTTP/1.1\r\n\r\n"},
        {400, "POST http://localhost/mcp HTTP/1.1\r\n\r\n"},
        {505, "POST /mcp HTTP/2.0\r\n\r\n"},
        {400, HEAD + "No colon\r\n\r\n"},
        {400, HEAD + "Content-Length : 5\r\n\r\n12345"},
        {400, HEAD + "X-Folded: a\r\n b\r\n\r\n"},
        {411, HEAD + "\r\n"},
        {400, HEAD + "Content-Length: -5\r\n\r\n"},
        {400, HEAD + "Content-Length: 5x\r\n\r\n12345"},
        {400, HEAD + "Content-Length: 5\r\nContent-Length: 6\r\n\r\n123456"},
        {400, HEAD + "Content-Length: 5\r\nTransfer-Encoding: chunked\r\n\r\n0\r\n\r\n"},
        {501, HEAD + "Transfer-Encoding: gzip, chunked\r\n\r\n"},
        {400, HEAD + "Transfer-Encoding: chunked\r\n\r\nzz\r\n"},
        {400, HEAD + "Transfer-Encoding: chunked\r\n\r\n2\r\nabcd\r\n0\r\n\r\n"},
        {417, HEAD + "Expect: other\r\nContent-Length: 5\r\n\r\n"},
        {400, HEAD + "Content-Length: 3\r\n\r\n" + std::string("{\0}", 3)},
        {413, HEAD + "Content-Length: 99999999999999999999\r\n\r\n"},
        {413, HEAD + "Transfer-Encoding: chunked\r\n\r\n7fffffff\r\n"},
        {431, HEAD + "X-Long: " + std::string(20000, 'a') + "\r\n\r\n"},
    };
    for ( const auto &one : CASES ) {
        Client client(server.getPort());
        client.send(one.text);
        const Answer answer = client.receive();
        EXPECT_EQ(one.status, answer.status) << one.text.substr(0, 200);
        EXPECT_NE(std::string::npos, answer.head.find("Connection: close\r\n"));
        EXPECT_TRUE(client.isClosed());
    }
    std::string many;
    for ( int i = 0; i < 200; i++ ) {
        many += "A: b\r\n";
    }
    EXPECT_EQ(431, exchange(HEAD + many + "\r\n").status);
}

TEST_F(McpHttpServerTest, given_wrongMessages_when_posted_then_theErrorIsJsonRpc)
{
    Client client(server.getPort());
    const Answer broken = client.post("{\"jsonrpc\":");
    EXPECT_EQ(400, broken.status);
    EXPECT_EQ(-32700, broken.error());
    const std::string session = client.initialize();
    const Answer unknown = client.post("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"none\"}", session);
    EXPECT_EQ(200, unknown.status);
    EXPECT_EQ(-32601, unknown.error());
    EXPECT_EQ(400, client.post("[" + PING + "]", session).status);
}

TEST_F(McpHttpServerTest, given_aChunkedBodyInPieces_when_sent_then_itIsJoined)
{
    // 1. Arrange
    Client client(server.getPort());
    const std::string session = client.initialize();
    char size[16];
    std::snprintf(size, sizeof(size), "%zX", CALL.size() - 10);

    // Action
    client.send(client.head("POST", TYPE + session + "Transfer-Encoding: Chunked\r\n\r\na;x=y\r\n"));
    java::Thread::sleep(10);
    client.send(CALL.substr(0, 4));
    java::Thread::sleep(10);
    client.send(CALL.substr(4, 6) + "\r\n" + size + "\r\n" + CALL.substr(10) + "\r\n0\r\nTrailer: a\r\n\r\n");
    const Answer answer = client.receive();

    // Assert
    EXPECT_EQ(200, answer.status);
    EXPECT_DOUBLE_EQ(3.0, answer.json().path("result").path("structuredContent").path("sum").asDouble());
    EXPECT_EQ(200, client.post(PING, session).status);
}

TEST_F(McpHttpServerTest, given_aClientThatWaitsForContinue_when_itAsks_then_itIsTold)
{
    Client client(server.getPort());
    const std::string session = client.initialize();
    client.send(client.head("POST", TYPE + session + "Expect: 100-continue\r\nContent-Length: " +
        std::to_string(PING.size()) + "\r\n\r\n"));
    EXPECT_EQ(100, client.receive().status);
    client.send(PING);
    EXPECT_EQ(200, client.receive().status);
}

TEST_F(McpHttpServerTest, given_requestsTogether_when_sent_then_theyAreAnsweredInOrder)
{
    Client client(server.getPort());
    const std::string session = client.initialize();
    const std::string request = client.head("POST", TYPE + session + BODY);
    client.send(request + request + client.head("POST", "Connection: close\r\n" + TYPE + session + BODY));
    EXPECT_EQ(200, client.receive().status);
    EXPECT_EQ(200, client.receive().status);
    EXPECT_EQ(200, client.receive().status);
    EXPECT_TRUE(client.isClosed());
}

TEST_F(McpHttpServerTest, given_theVersionWithoutHandshake_when_itCalls_then_theHeadersMustMatch)
{
    const std::string VERSION = "MCP-Protocol-Version: 2026-07-28\r\n";
    const std::string METHOD = "Mcp-Method: tools/call\r\n";
    Client client(server.getPort());
    const Answer good = client.post(STATELESS_CALL, VERSION + METHOD + "Mcp-Name: add\r\n");
    EXPECT_EQ(200, good.status);
    EXPECT_EQ(std::string::npos, good.head.find("Mcp-Session-Id"));
    EXPECT_DOUBLE_EQ(3.0, good.json().path("result").path("structuredContent").path("sum").asDouble());
    EXPECT_EQ(200, client.post(STATELESS_CALL, VERSION + METHOD + "Mcp-Name: =?base64?YWRk?=\r\n").status);

    for ( const std::string &headers : {METHOD + "Mcp-Name: add\r\n", VERSION + "Mcp-Name: add\r\n",
            VERSION + METHOD, VERSION + METHOD + "Mcp-Name: other\r\n",
            VERSION + METHOD + "Mcp-Name: =?base64?*?=\r\n",
            VERSION + "Mcp-Method: tools/list\r\nMcp-Name: add\r\n"} ) {
        const Answer wrong = client.post(STATELESS_CALL, headers);
        EXPECT_EQ(400, wrong.status) << headers;
        EXPECT_EQ(-32020, wrong.error()) << headers;
    }
    const Answer withoutMeta = client.post(CALL, VERSION + METHOD + "Mcp-Name: add\r\n");
    EXPECT_EQ(400, withoutMeta.status);
    EXPECT_EQ(-32602, withoutMeta.error());
    const Answer unknown = client.post("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"none\",\"params\":{" + META + "}}",
        VERSION + "Mcp-Method: none\r\n");
    EXPECT_EQ(404, unknown.status);
    EXPECT_EQ(-32601, unknown.error());
}

TEST_F(McpHttpServerTest, given_clientsThatGoAway_when_theyAreInTheMiddle_then_theServerGoesOn)
{
    for ( int i = 0; i < 20; i++ ) {
        Client client(server.getPort());
        const std::string request = client.head("POST", TYPE + BODY);
        client.send(request.substr(0, request.size() * static_cast<size_t>(i) / 20));
    }
    Client client(server.getPort());
    EXPECT_FALSE(client.initialize().empty());
}

/// Written with the limits of the other tests, the time would be too long
TEST(McpHttpServerLimitsTest, given_smallLimits_when_theyArePassed_then_theClientIsTold)
{
    // 1. Arrange
    McpToolRegistry registry;
    const McpDispatcher dispatcher(registry, "tests", "1.0");
    McpHttpServer server(dispatcher);
    server.setIdleTimeout(400);
    server.setRequestTimeout(150);
    server.setMaximumBodySize(200);
    server.setMaximumConnections(2);
    ASSERT_TRUE(server.start(0));

    // Action, Assert: a slow request
    {
        Client slow(server.getPort());
        slow.send("POST /mcp HT");
        EXPECT_EQ(408, slow.receive().status);
    }
    // A large one, that the client sends whole
    {
        Client large(server.getPort());
        EXPECT_EQ(413, large.post(std::string(100000, ' ')).status);
        EXPECT_TRUE(large.isClosed());
    }
    java::Thread::sleep(200);
    // Two clients that say nothing, and one more
    Client first(server.getPort());
    Client second(server.getPort());
    Client third(server.getPort());
    EXPECT_EQ(503, third.receive().status);
    EXPECT_TRUE(first.isClosed());
    EXPECT_TRUE(second.isClosed());
}

TEST(McpHttpServerQueueTest, given_twoClientsAtTheSameTime_when_theyCall_then_theMainThreadRunsTheTools)
{
    // 1. Arrange
    const int CALLS = 25;
    McpToolRegistry registry;
    McpAddTestTool *const toolRef = new McpAddTestTool();
    registry.add(toolRef);
    McpRequestQueue queue(TIMEOUT);
    McpDispatcher dispatcher(registry, "tests", "1.0");
    dispatcher.setRequestQueue(&queue);
    McpHttpServer server(dispatcher);
    ASSERT_TRUE(server.start(0));
    const int port = server.getPort();
    double sums[2] = {};
    auto converse = [&](int index) {
        Client client(port);
        const std::string session = client.initialize();
        for ( int i = 0; i < CALLS; i++ ) {
            sums[index] += client.post(CALL, session).json().path("result")
                .path("structuredContent").path("sum").asDouble();
        }
    };
    java::Runnable firstTask = [&]() { converse(0); };
    java::Runnable secondTask = [&]() { converse(1); };
    java::Thread first(&firstTask);
    java::Thread second(&secondTask);

    // Action
    first.start();
    second.start();
    int count = 0;
    while ( count < 2 * CALLS && queue.waitForPending(TIMEOUT) ) {
        count += queue.processPending();
    }
    first.join();
    second.join();

    // Assert
    EXPECT_DOUBLE_EQ(3.0 * CALLS, sums[0]);
    EXPECT_DOUBLE_EQ(3.0 * CALLS, sums[1]);
    EXPECT_TRUE(pthread_equal(pthread_self(), toolRef->getLastThread()));
}

TEST(McpHttpServerQueueTest, given_aCallThatWaits_when_theServerStops_then_itIsAnsweredAndNotExecuted)
{
    // 1. Arrange
    McpToolRegistry registry;
    McpAddTestTool *const toolRef = new McpAddTestTool();
    registry.add(toolRef);
    McpRequestQueue queue(TIMEOUT);
    McpDispatcher dispatcher(registry, "tests", "1.0");
    dispatcher.setRequestQueue(&queue);
    McpHttpServer server(dispatcher);
    ASSERT_TRUE(server.start(0));
    const int port = server.getPort();
    EXPECT_FALSE(server.start(0));
    Client idle(port);
    Client client(port);
    client.send(client.head("POST", TYPE + client.initialize() + "Content-Length: " +
        std::to_string(CALL.size()) + "\r\n\r\n" + CALL));
    ASSERT_TRUE(queue.waitForPending(TIMEOUT));

    // Action
    const long long start = java::System::nanoTime();
    server.stop();
    const long long elapsed = java::System::nanoTime() - start;

    // Assert
    EXPECT_LT(elapsed, 5000000000LL);
    EXPECT_FALSE(server.isRunning());
    EXPECT_EQ(-1, server.getPort());
    const Answer answer = client.receive();
    EXPECT_TRUE(answer.json().path("result").path("isError").asBoolean());
    EXPECT_TRUE(idle.isClosed());
    EXPECT_FALSE(java::net::Socket("127.0.0.1", port).isConnected());
    EXPECT_EQ(0, queue.processPending());
    EXPECT_EQ(0, toolRef->getCalls());

    // It starts again, without the old sessions, and the queue is open
    ASSERT_TRUE(server.start(0));
    Client again(server.getPort());
    EXPECT_FALSE(again.initialize().empty());
}

/// The answer does not fit in the buffers of the connection
TEST(McpHttpServerQueueTest, given_aClientThatDoesNotRead_when_theServerStops_then_itEnds)
{
    // 1. Arrange
    McpToolRegistry registry;
    McpDispatcher dispatcher(registry, "tests", "1.0");
    dispatcher.setInstructions(java::String(std::string(30000000, 'a').c_str()));
    McpHttpServer server(dispatcher);
    ASSERT_TRUE(server.start(0));
    Client client(server.getPort());
    const std::string body = "{\"jsonrpc\":\"2.0\",\"id\":0,\"method\":\"initialize\",\"params\":"
        "{\"protocolVersion\":\"2025-11-25\"}}";
    client.send(client.head("POST", TYPE + "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body));
    client.getSocket().getInputStream()->read();

    // Action
    const long long start = java::System::nanoTime();
    server.stop();

    // Assert
    EXPECT_LT(java::System::nanoTime() - start, 10000000000LL);
}
