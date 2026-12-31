#include <gtest/gtest.h>
#include <string>
#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/net/ConnectException.h"
#include "java/net/InetAddress.h"
#include "java/net/ServerSocket.h"
#include "java/net/Socket.h"
#include "java/net/http/HttpClient.h"
#include "java/net/http/WebSocket.h"
#include "java/util/concurrent/ExecutionException.h"
#include "java/lang/OutOfMemoryError.h"
#include "java/lang/ResourceLimit.h"

using java::net::http::HttpClient;
using java::net::http::HttpRequest;
using java::net::http::HttpResponse;
using java::net::http::WebSocket;

/**
A server on the loopback interface, at a free port, that reads one request, gives
a fixed answer, may wait for more bytes and closes the connection.
*/
class OneAnswerServer : private java::Runnable {
  private:
    java::net::ServerSocket server;
    std::string answer;
    size_t bodyLength;
    int laterBytes;
    std::string request;
    java::Thread thread;

    void
    run() override
    {
        /// OWN: deleted in this function.
        java::net::Socket *connection = nullptr;
        try {
            connection = server.accept();
            std::string text;
            int value = connection->getInputStream()->read();
            while ( value >= 0 ) {
                text += static_cast<char>(value);
                const size_t end = text.find("\r\n\r\n");
                if ( end != std::string::npos && text.size() >= end + 4 + bodyLength ) {
                    break;
                }
                value = connection->getInputStream()->read();
            }
            request = text;
            connection->getOutputStream()->write(reinterpret_cast<const unsigned char *>(answer.data()), 0,
                static_cast<int>(answer.size()));
            connection->getOutputStream()->flush();
            for ( int i = 0; i < laterBytes; i++ ) {
                request += static_cast<char>(connection->getInputStream()->read());
            }
        }
        catch ( const java::Throwable & ) {
            // The test finds an empty request
        }
        delete connection;
    }

  public:
    explicit OneAnswerServer(const std::string &answer, size_t bodyLength = 0, int laterBytes = 0) :
        server(0, 1, java::net::InetAddress::getLoopbackAddress()), answer(answer), bodyLength(bodyLength),
        laterBytes(laterBytes), request(), thread(this)
    {
        server.setSoTimeout(10000);
        thread.start();
    }

    ~OneAnswerServer() override { thread.join(); }

    java::String
    address(const char *startRef) const
    {
        return java::String(startRef) + java::String::valueOf(server.getLocalPort());
    }

    const std::string &
    waitForRequest()
    {
        thread.join();
        return request;
    }
};

static java::String
bodyOf(const std::string &answer)
{
    OneAnswerServer server(answer);
    return HttpClient::newHttpClient().send(HttpRequest(server.address("http://127.0.0.1:"))).body();
}

TEST(HttpClientTest, given_aPost_when_sending_then_theServerReceivesIt)
{
    // Arrange
    OneAnswerServer server("HTTP/1.1 404 Not Found\r\nContent-Length: 2\r\nX-One:  a \r\n\r\nnoEXTRA", 3);
    HttpRequest request(server.address("http://127.0.0.1:") + "/a/b?c=1#part");
    request.header("Accept", "text/plain").method("POST", "xyz");

    // Action
    const HttpResponse response = HttpClient::newBuilder().build().send(request);

    // Assert
    EXPECT_EQ(404, response.statusCode());
    EXPECT_STREQ("no", response.body().c_str());
    EXPECT_STREQ("a", response.firstHeaderValue("x-one").c_str());
    EXPECT_STREQ("", response.firstHeaderValue("missing").c_str());
    const std::string text = server.waitForRequest();
    EXPECT_EQ(0U, text.find("POST /a/b?c=1 HTTP/1.1\r\n"));
    EXPECT_NE(std::string::npos, text.find("\r\nAccept: text/plain\r\n"));
    EXPECT_NE(std::string::npos, text.find("\r\nContent-Length: 3\r\n"));
    EXPECT_NE(std::string::npos, text.find("\r\n\r\nxyz"));
}

TEST(HttpClientTest, given_theWaysToEndABody_when_reading_then_theWholeBody)
{
    EXPECT_STREQ("until the end", bodyOf("HTTP/1.0 200 OK\r\n\r\nuntil the end").c_str());
    EXPECT_STREQ("abcdefghijklmnopqr", bodyOf("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n"
        "2\r\nab\r\n10;x=y\r\ncdefghijklmnopqr\r\n0\r\n\r\n").c_str());
    EXPECT_STREQ("", bodyOf("HTTP/1.1 204 No Content\r\n\r\n").c_str());
    EXPECT_STREQ("ok", bodyOf("HTTP/1.1 100 Continue\r\n\r\nHTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nok").c_str());
}

TEST(HttpClientTest, given_badAnswers_when_reading_then_ioException)
{
    EXPECT_THROW(bodyOf("HTTP/1.1 200 OK\r\nContent-Length: 9\r\n\r\nshort"), java::IOException);
    EXPECT_THROW(bodyOf("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\nzz\r\n"), java::IOException);
    EXPECT_THROW(bodyOf("SSH-2.0-x\r\n"), java::IOException);
    EXPECT_THROW(bodyOf(""), java::IOException);
}

TEST(HttpClientTest, given_badRequests_when_sending_then_exceptions)
{
    const HttpClient client = HttpClient::newHttpClient();
    java::String closed;
    {
        java::net::ServerSocket server(0, 1, java::net::InetAddress::getLoopbackAddress());
        closed = java::String("http://127.0.0.1:") + java::String::valueOf(server.getLocalPort());
    }
    EXPECT_THROW(client.send(HttpRequest("https://127.0.0.1/")), java::IllegalArgumentException);
    EXPECT_THROW(client.send(HttpRequest("http://127.0.0.1:99999/")), java::IllegalArgumentException);
    EXPECT_THROW(client.send(HttpRequest("http://127.0.0.1/a b")), java::IllegalArgumentException);
    EXPECT_THROW(HttpRequest("http://a").header("A", "b\r\nC: d"), java::IllegalArgumentException);
    EXPECT_THROW(client.send(HttpRequest(closed)), java::net::ConnectException);
    EXPECT_THROW(client.sendAsync(HttpRequest(closed)).toCompletableFuture().get(), java::ExecutionException);
}

TEST(HttpClientTest, given_sendAsync_when_chaining_then_theBody)
{
    OneAnswerServer server("HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nhello");
    const java::CompletionStage<int> length = HttpClient::newHttpClient()
        .sendAsync(HttpRequest(server.address("http://127.0.0.1:")))
        .thenApply<int>(java::Function<HttpResponse, int>([](const HttpResponse &response) {
            return response.body().length();
        }));
    EXPECT_EQ(5, length.toCompletableFuture().get());
}

class RecordingListener : public WebSocket::Listener {
  private:
    std::string events;

  public:
    void
    onOpen(WebSocket &socket) override
    {
        events += "open;";
        socket.sendText("hi");
        const unsigned char bytes[] = {1, 2, 3};
        socket.sendBinary(bytes, 3);
    }

    void onText(WebSocket &, const java::String &text) override { events += std::string(text.c_str()) + ";"; }

    void
    onClose(WebSocket &, int statusCode, const java::String &reason) override
    {
        events += "close " + std::to_string(statusCode) + " " + reason.c_str() + ";";
    }

    void onError(WebSocket &, const java::Throwable &) override { events += "error;"; }
    const std::string &getEvents() const { return events; }
};

static void
waitUntilClosed(const WebSocket &socket)
{
    for ( int i = 0; i < 1000 && !socket.isOutputClosed(); i++ ) {
        java::Thread::sleep(10);
    }
}

TEST(WebSocketTest, given_aServer_when_connected_then_theListenerIsTold)
{
    // Arrange: the masked text "hi" has 8 bytes, and the three bytes 9
    OneAnswerServer server(std::string("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n\r\n") +
        "\x81\x02yo" + "\x88\x05\x03\xe9" "bye", 0, 17);
    RecordingListener listener;

    // Action
    {
        WebSocket socket(server.address("ws://127.0.0.1:"), &listener);
        waitUntilClosed(socket);
        EXPECT_TRUE(socket.isOutputClosed());
        EXPECT_THROW(socket.sendText("late"), java::IOException);
        EXPECT_THROW(socket.sendClose(), java::IOException);
    }

    // Assert
    EXPECT_EQ("open;yo;close 1001 bye;", listener.getEvents());
    const std::string &sent = server.waitForRequest();
    EXPECT_EQ(std::string("\x81\x82\0\0\0\0hi\x82\x83\0\0\0\0\1\2\3", 17), sent.substr(sent.size() - 17));
}

class ThrowingListener : public RecordingListener {
  public:
    void onText(WebSocket &, const java::String &) override { throw java::IOException("mine"); }
};

TEST(WebSocketTest, given_aListenerThatThrows_when_aMessageArrives_then_onError)
{
    OneAnswerServer server("HTTP/1.1 101 Switching Protocols\r\n\r\n\x81\x02yo\x81\x02yo", 0, 17);
    ThrowingListener listener;
    {
        WebSocket socket(server.address("ws://127.0.0.1:"), &listener);
        waitUntilClosed(socket);
    }
    EXPECT_EQ("open;error;", listener.getEvents());
}

TEST(WebSocketTest, given_noServer_when_connecting_then_onlyOnError)
{
    java::String closed;
    {
        java::net::ServerSocket server(0, 1, java::net::InetAddress::getLoopbackAddress());
        closed = java::String("ws://127.0.0.1:") + java::String::valueOf(server.getLocalPort());
    }
    RecordingListener listener;
    {
        WebSocket socket(closed, &listener);
        waitUntilClosed(socket);
    }
    EXPECT_EQ("error;", listener.getEvents());
}

TEST(HttpClientTest, given_theAddressOfIpv6_when_sending_then_itsPortIsAfterTheBrackets)
{
    int port;
    {
        java::net::ServerSocket server(0, 1, java::net::InetAddress::getLoopbackAddress());
        port = server.getLocalPort();
    }
    const HttpRequest request(java::String("http://[::1]:") + java::String::valueOf(port) + "/");
    EXPECT_THROW(HttpClient::newHttpClient().send(request), java::net::ConnectException);
}

/// @return the message of the exception
static java::String
headerMessage(const char *name, const char *value)
{
    try {
        HttpRequest("http://a").header(name, value);
    }
    catch ( const java::IllegalArgumentException &problem ) {
        return problem.getMessage();
    }
    return "no exception";
}

static java::String
methodMessage(const char *name)
{
    try {
        HttpRequest("http://a").method(name, "");
    }
    catch ( const java::IllegalArgumentException &problem ) {
        return problem.getMessage();
    }
    return "no exception";
}

TEST(HttpClientTest, given_namesAndValues_when_makingARequest_then_theOnesThatJavaAccepts)
{
    for ( const char *name : {"a b", "a:b", "", "A(b", "A\xC3\xA9", "a\n"} ) {
        EXPECT_STREQ((java::String("invalid header name: \"") + name + "\"").c_str(), headerMessage(name, "v").c_str());
    }
    for ( const char *value : {"a\x01", "a\x7f", "a\nb", "\r"} ) {
        EXPECT_THROW(HttpRequest("http://a").header("A", value), java::IllegalArgumentException);
    }
    EXPECT_STREQ("illegal method \"A B\"", methodMessage("A B").c_str());
    EXPECT_STREQ("illegal method <empty string>", methodMessage("").c_str());

    HttpRequest request("http://a");
    request.header("Az09!#$%&'*+-.^_`|~", "a\tb \xC3\xA9").header("B", "").method("PATCH", "x");
    EXPECT_STREQ("Az09!#$%&'*+-.^_`|~: a\tb \xC3\xA9\r\nB: \r\n", request.getHeaders().c_str());
    EXPECT_STREQ("PATCH", request.method().c_str());
}

TEST(HttpClientTest, given_linesOfAHeader_when_askingForAValue_then_alsoTheLastOne)
{
    const HttpResponse response(200, "A: 1\r\nno colon\r\nB: 2", "");
    EXPECT_STREQ("1", response.firstHeaderValue("a").c_str());
    EXPECT_STREQ("2", response.firstHeaderValue("b").c_str());
    EXPECT_STREQ("", response.firstHeaderValue("c").c_str());
}

/// The methods of a listener do nothing until it replaces them
TEST(WebSocketTest, given_aListenerWithoutMethods_when_messagesArrive_then_theConnectionEnds)
{
    WebSocket::Listener listener;
    {
        OneAnswerServer server("HTTP/1.1 101 Switching Protocols\r\n\r\n\x81\x02yo\x88\x02\x03\xe8", 0, 0);
        WebSocket socket(server.address("ws://127.0.0.1:"), &listener);
        waitUntilClosed(socket);
        EXPECT_TRUE(socket.isOutputClosed());
    }
    WebSocket wrong("http://127.0.0.1/", &listener);
    waitUntilClosed(wrong);
    EXPECT_TRUE(wrong.isOutputClosed());
}

TEST(WebSocketTest, given_noThreads_when_connecting_then_exception)
{
    if ( geteuid() == 0 ) {
        GTEST_SKIP() << "the limit is not for the administrator";
    }
    RecordingListener listener;
    const ResourceLimit limit(RLIMIT_NPROC, 0);
    EXPECT_THROW(WebSocket("ws://127.0.0.1:1/", &listener), java::OutOfMemoryError);
    EXPECT_EQ("", listener.getEvents());
}
