#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Runnable.h"
#include "java/lang/StringBuilder.h"
#include "java/lang/Thread.h"
#include "java/net/ConnectException.h"
#include "java/net/InetAddress.h"
#include "java/net/ServerSocket.h"
#include "java/net/Socket.h"
#include "java/net/http/HttpClient.h"
#include "java/net/http/WebSocket.h"
#include "java/util/concurrent/ExecutionException.h"

// The server of the test and the requests in the background need threads
#ifndef VITRAL_WITHOUT_PTHREADS

/**
A server on the loopback interface, at a free port, that reads one request, gives
a fixed answer, may wait for more bytes and closes the connection.
*/
class OneAnswerServer : private Runnable {
  private:
    ServerSocket server;
    String answer;
    int bodyLength;
    int laterBytes;
    String request;
    Thread thread;

    void
    run()
    {
        /// OWN: deleted in this function.
        Socket *connection = NULL;
        try {
            connection = server.accept();
            StringBuilder text;
            int value = connection->getInputStream()->read();
            while ( value >= 0 ) {
                const char byte = (char)value;
                text.append(byte);
                const int end = text.toString().indexOf("\r\n\r\n");
                if ( end != -1 && text.length() >= end + 4 + bodyLength ) {
                    break;
                }
                value = connection->getInputStream()->read();
            }
            request = text.toString();
            connection->getOutputStream()->write(((const unsigned char *)(answer.c_str())), 0,
                ((int)(answer.length())));
            connection->getOutputStream()->flush();
            for ( int i = 0; i < laterBytes; i++ ) {
                // The zeros would end the text
                const int later = connection->getInputStream()->read();
                const char byte = later == 0 ? '.' : (char)later;
                text.append(byte);
            }
            request = text.toString();
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const Throwable & ) {
            // The test finds an empty request
        }
#endif
        delete connection;
    }

  public:
    explicit OneAnswerServer(const String &answer, int bodyLength = 0, int laterBytes = 0) :
        server(0, 1, InetAddress::getLoopbackAddress()), answer(answer), bodyLength(bodyLength),
        laterBytes(laterBytes), request(), thread(this)
    {
        server.setSoTimeout(10000);
        thread.start();
    }

    ~OneAnswerServer() { thread.join(); }

    String
    address(const char *startRef) const
    {
        return String(startRef) + String::valueOf(server.getLocalPort());
    }

    const String &
    waitForRequest()
    {
        thread.join();
        return request;
    }
};

static String
bodyOf(const String &answer)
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
    const String text = server.waitForRequest();
    EXPECT_EQ(0, text.indexOf("POST /a/b?c=1 HTTP/1.1\r\n"));
    EXPECT_NE(-1, text.indexOf("\r\nAccept: text/plain\r\n"));
    EXPECT_NE(-1, text.indexOf("\r\nContent-Length: 3\r\n"));
    EXPECT_NE(-1, text.indexOf("\r\n\r\nxyz"));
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
    EXPECT_THROW(bodyOf("HTTP/1.1 200 OK\r\nContent-Length: 9\r\n\r\nshort"), IOException);
    EXPECT_THROW(bodyOf("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\nzz\r\n"), IOException);
    EXPECT_THROW(bodyOf("SSH-2.0-x\r\n"), IOException);
    EXPECT_THROW(bodyOf(""), IOException);
}

TEST(HttpClientTest, given_badRequests_when_sending_then_exceptions)
{
    const HttpClient client = HttpClient::newHttpClient();
    String closed;
    {
        ServerSocket server(0, 1, InetAddress::getLoopbackAddress());
        closed = String("http://127.0.0.1:") + String::valueOf(server.getLocalPort());
    }
    EXPECT_THROW(client.send(HttpRequest("https://127.0.0.1/")), IllegalArgumentException);
    EXPECT_THROW(client.send(HttpRequest("http://127.0.0.1:99999/")), IllegalArgumentException);
    EXPECT_THROW(client.send(HttpRequest("http://127.0.0.1/a b")), IllegalArgumentException);
    EXPECT_THROW(HttpRequest("http://a").header("A", "b\r\nC: d"), IllegalArgumentException);
    EXPECT_THROW(client.send(HttpRequest(closed)), ConnectException);
    EXPECT_THROW(client.sendAsync(HttpRequest(closed)).toCompletableFuture().get(), ExecutionException);
}

TEST(HttpClientTest, given_sendAsync_when_waiting_then_theBody)
{
    OneAnswerServer server("HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nhello");
    const CompletionStage<HttpResponse> stage =
        HttpClient::newHttpClient().sendAsync(HttpRequest(server.address("http://127.0.0.1:")));
    EXPECT_STREQ("hello", stage.toCompletableFuture().get().body().c_str());
}

class RecordingListener : public WebSocket::Listener {
  private:
    String events;

  public:
    void
    onOpen(WebSocket &socket)
    {
        events += "open;";
        socket.sendText("hi");
        const unsigned char bytes[] = {1, 2, 3};
        socket.sendBinary(bytes, 3);
    }

    void onText(WebSocket &, const String &text) { events += text + ";"; }

    void
    onClose(WebSocket &, int statusCode, const String &reason)
    {
        events += "close " + String::valueOf(statusCode) + " " + reason.c_str() + ";";
    }

    void onError(WebSocket &, const Throwable &) { events += "error;"; }
    const String &getEvents() const { return events; }
};

static void
waitUntilClosed(const WebSocket &socket)
{
    for ( int i = 0; i < 1000 && !socket.isOutputClosed(); i++ ) {
        Thread::sleep(10);
    }
}

TEST(WebSocketTest, given_aServer_when_connected_then_theListenerIsTold)
{
    // Arrange: the masked text "hi" has 8 bytes, and the three bytes 9
    OneAnswerServer server(String("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n\r\n") +
        "\x81\x02yo" + "\x88\x05\x03\xe9" "bye", 0, 17);
    RecordingListener listener;

    // Action
    {
        WebSocket socket(server.address("ws://127.0.0.1:"), &listener);
        waitUntilClosed(socket);
        EXPECT_TRUE(socket.isOutputClosed());
        EXPECT_THROW(socket.sendText("late"), IOException);
        EXPECT_THROW(socket.sendClose(), IOException);
    }

    // Assert
    EXPECT_STREQ("open;yo;close 1001 bye;", listener.getEvents().c_str());
    const String &sent = server.waitForRequest();
    EXPECT_STREQ("\x81\x82....hi\x82\x83....\1\2\3", sent.substring(sent.length() - 17).c_str());
}

class ThrowingListener : public RecordingListener {
  public:
    void onText(WebSocket &, const String &) { throw IOException("mine"); }
};

TEST(WebSocketTest, given_aListenerThatThrows_when_aMessageArrives_then_onError)
{
    OneAnswerServer server("HTTP/1.1 101 Switching Protocols\r\n\r\n\x81\x02yo\x81\x02yo", 0, 17);
    ThrowingListener listener;
    {
        WebSocket socket(server.address("ws://127.0.0.1:"), &listener);
        waitUntilClosed(socket);
    }
    EXPECT_STREQ("open;error;", listener.getEvents().c_str());
}

TEST(WebSocketTest, given_noServer_when_connecting_then_onlyOnError)
{
    String closed;
    {
        ServerSocket server(0, 1, InetAddress::getLoopbackAddress());
        closed = String("ws://127.0.0.1:") + String::valueOf(server.getLocalPort());
    }
    RecordingListener listener;
    {
        WebSocket socket(closed, &listener);
        waitUntilClosed(socket);
    }
    EXPECT_STREQ("error;", listener.getEvents().c_str());
}

#endif

VITRAL_TEST_MAIN()
