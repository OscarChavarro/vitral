#include <gtest/gtest.h>

#include <string>

#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"
#include "java/lang/Thread.h"
#include "java/net/ServerSocket.h"
#include "java/net/Socket.h"
#include "java/net/http/_WebSocketConnection.h"
#include "java/net/http/WebSocket.h"

/**
The frames that _WebSocketConnection reads and writes (RFC 6455), and its
handshake, with a server of the test on the loopback interface, at a free
port. There is no such class
in the Java port, which uses the client of the JDK.
*/

using java::net::http::_WebSocketConnection;

namespace {

const char TEXT = static_cast<char>(0x81);
const char BINARY = static_cast<char>(0x82);
const char PING = static_cast<char>(0x89);
const char CLOSE = static_cast<char>(0x88);

/// A frame that is not masked, with its length in 7, 16 or 64 bits
std::string frameOf(char start, const std::string &payload, int lengthBytes)
{
    std::string frame(1, start);
    const unsigned long long length = payload.size();
    if ( lengthBytes == 1 ) {
        return frame + static_cast<char>(length) + payload;
    }
    frame += static_cast<char>(lengthBytes == 2 ? 126 : 127);
    for ( int i = lengthBytes - 1; i >= 0; i-- ) {
        frame += static_cast<char>((length >> (8 * i)) & 0xFF);
    }
    return frame + payload;
}

std::string textOf(_WebSocketConnection &client)
{
    java::String text;
    return client.readText(&text) ? std::string(text.c_str()) : std::string("(nothing)");
}

/// A server of one connection that answers the handshake with a text; the
/// connection can then be used by the test, and ends with the server
class HandshakeServer {
  private:
    java::net::ServerSocket server;
    std::string response;
    std::string request;
    java::net::Socket *connection;
    bool kept;
    java::Runnable task;
    java::Thread thread;

    void serve()
    {
        connection = server.accept();
        if ( connection == nullptr ) {
            return;
        }
        int c;
        while ( request.find("\r\n\r\n") == std::string::npos && (c = connection->getInputStream()->read()) >= 0 ) {
            request += static_cast<char>(c);
        }
        if ( !response.empty() ) {
            send(response);
        }
        if ( !kept ) {
            connection->close();
        }
    }

  public:
    HandshakeServer(const std::string &response, bool kept)
        : server(0), response(response), connection(nullptr), kept(kept), task([this]() { serve(); }), thread(&task)
    {
        thread.start();
    }

    ~HandshakeServer()
    {
        thread.join();
        delete connection;
    }

    java::String url(const char *path) const
    {
        return java::String("ws://127.0.0.1:") + java::String::valueOf(server.getLocalPort()) + path;
    }

    const std::string &waitForTheRequest()
    {
        thread.join();
        return request;
    }

    void send(const std::string &bytes)
    {
        connection->getOutputStream()->write(reinterpret_cast<const unsigned char *>(bytes.data()), 0,
                                             static_cast<int>(bytes.size()));
        connection->getOutputStream()->flush();
    }

    /// What the client wrote until it closed the connection
    std::string receive()
    {
        std::string bytes;
        int c;
        while ( (c = connection->getInputStream()->read()) >= 0 ) {
            bytes += static_cast<char>(c);
        }
        return bytes;
    }

    void close() { connection->close(); }
};

const char *const ACCEPTED = "HTTP/1.1 101 Switching Protocols\r\n\r\n";

/// A client and the other end of its connection
class Connection {
  private:
    HandshakeServer server;
    _WebSocketConnection *client;

  public:
    Connection() : server(ACCEPTED, true), client(_WebSocketConnection::connect(server.url("/")))
    {
        server.waitForTheRequest();
    }

    ~Connection() { delete client; }

    _WebSocketConnection &getClient() { return *client; }

    void send(const std::string &bytes) { server.send(bytes); }

    void closeTheOtherEnd() { server.close(); }

    std::string receive() { return server.receive(); }
};

}

TEST(WebSocketConnectionTest, given_framesWithEachSizeOfLength_when_reading_then_givesTheirTexts)
{
    // Arrange
    Connection connection;
    const std::string medium(300, 'm');
    const std::string large(70000, 'l');

    // Action and assert
    connection.send(frameOf(TEXT, "short", 1));
    EXPECT_EQ("short", textOf(connection.getClient()));
    connection.send(frameOf(TEXT, medium, 2));
    EXPECT_EQ(medium, textOf(connection.getClient()));
    connection.send(frameOf(TEXT, "in 64 bits", 8));
    EXPECT_EQ("in 64 bits", textOf(connection.getClient()));
    connection.send(frameOf(TEXT, large, 8));
    EXPECT_EQ(large, textOf(connection.getClient()));
    EXPECT_TRUE(connection.getClient().isOpen());
}

TEST(WebSocketConnectionTest, given_aMaskedFrame_when_reading_then_unmasksItsText)
{
    // Arrange: the example of RFC 6455, 5.7
    Connection connection;
    connection.send("\x81\x85\x37\xfa\x21\x3d\x7f\x9f\x4d\x51\x58");

    // Action and assert
    EXPECT_EQ("Hello", textOf(connection.getClient()));
}

TEST(WebSocketConnectionTest, given_framesThatAreNotText_when_reading_then_skipsThem)
{
    // Arrange: binary data that is longer than what is discarded at once, a
    // ping, and a text of more than a megabyte
    Connection connection;
    connection.send(frameOf(BINARY, std::string(1500, '\0'), 2));
    connection.send(frameOf(PING, "ping", 1));
    connection.send(frameOf(TEXT, "text", 1));

    // Action and assert
    EXPECT_EQ("text", textOf(connection.getClient()));
}

TEST(WebSocketConnectionTest, given_aTextOfMoreThanAMegabyte_when_reading_then_skipsIt)
{
    // Arrange: more than what the connection keeps, so it is sent while it is read
    Connection connection;
    const std::string tooLong = frameOf(TEXT, std::string(1024 * 1024 + 1, 'x'), 8);
    const std::string next = frameOf(TEXT, "next", 1);
    java::Runnable task([&]() { connection.send(tooLong + next); });
    java::Thread sender(&task);
    sender.start();

    // Action
    const std::string text = textOf(connection.getClient());
    sender.join();

    // Assert
    EXPECT_EQ("next", text);
}

TEST(WebSocketConnectionTest, given_aConnectionThatEndsInsideAFrame_when_reading_then_isNotOpen)
{
    // Arrange: ends without a frame, and in the header, the lengths, the
    // mask, the text and the data to skip
    const std::string frames[] = {"", std::string(1, TEXT), std::string("\x81\x7e\x01", 3),
        std::string("\x81\x7f\x00\x00\x00", 5), "\x81\x85\x37\xfa", frameOf(TEXT, "short", 1).substr(0, 4),
        frameOf(BINARY, "short", 1).substr(0, 4)};

    for ( const std::string &frame : frames ) {
        Connection connection;
        connection.send(frame);
        connection.closeTheOtherEnd();
        EXPECT_TRUE(connection.getClient().isOpen());

        // Action
        const std::string text = textOf(connection.getClient());

        // Assert
        EXPECT_EQ("(nothing)", text) << "frame of " << frame.size() << " bytes";
        EXPECT_FALSE(connection.getClient().isOpen()) << "frame of " << frame.size() << " bytes";
    }
}

TEST(WebSocketConnectionTest, given_aCloseFrame_when_reading_then_isNotOpenNorReadsMore)
{
    // Arrange
    Connection connection;
    connection.send(frameOf(CLOSE, "", 1) + frameOf(TEXT, "after", 1));

    // Action and assert
    EXPECT_EQ("(nothing)", textOf(connection.getClient()));
    EXPECT_FALSE(connection.getClient().isOpen());
    EXPECT_EQ("(nothing)", textOf(connection.getClient()));
    EXPECT_FALSE(connection.getClient().sendClose(1000, "late"));
}

TEST(WebSocketConnectionTest, given_aReason_when_closing_then_sendsItMaskedAndCutToAControlFrame)
{
    // Arrange
    Connection shortOne;
    Connection longOne;
    const std::string reason(200, 'r');

    // Action
    const bool shortSent = shortOne.getClient().sendClose(1000, "bye");
    shortOne.getClient().close();
    const bool longSent = longOne.getClient().sendClose(1001, reason.c_str());
    longOne.getClient().close();

    // Assert: a mask of zeros, the code 1000 = 0x03E8 (or 1001) and the
    // reason; a control frame has no more than 125 bytes
    EXPECT_TRUE(shortSent);
    EXPECT_TRUE(longSent);
    EXPECT_EQ(std::string("\x88\x85\0\0\0\0\x03\xE8" "bye", 11), shortOne.receive());
    EXPECT_EQ(std::string("\x88\xFD\0\0\0\0\x03\xE9", 8) + reason.substr(0, 123), longOne.receive());
}

TEST(WebSocketConnectionTest, given_noPlaceForTheText_when_reading_then_readsNothing)
{
    // Arrange
    Connection connection;
    connection.send(frameOf(TEXT, "text", 1));

    // Action and assert
    EXPECT_FALSE(connection.getClient().readText(nullptr));
    EXPECT_TRUE(connection.getClient().isOpen());
    EXPECT_EQ("text", textOf(connection.getClient()));
}

TEST(WebSocketConnectionTest, given_aServerThatAccepts_when_connecting_then_asksForThePathOfTheUrl)
{
    // Arrange
    HandshakeServer withPath(ACCEPTED, false);
    HandshakeServer withoutPath(ACCEPTED, false);

    // Action
    _WebSocketConnection *first = _WebSocketConnection::connect(withPath.url("/v1/values"));
    _WebSocketConnection *second = _WebSocketConnection::connect(withoutPath.url(""));

    // Assert
    ASSERT_NE(nullptr, first);
    ASSERT_NE(nullptr, second);
    EXPECT_TRUE(first->isOpen());
    const std::string request = withPath.waitForTheRequest();
    EXPECT_EQ(0u, request.find("GET /v1/values HTTP/1.1\r\n"));
    EXPECT_NE(std::string::npos, request.find("\r\nUpgrade: websocket\r\n"));
    EXPECT_NE(std::string::npos, request.find("\r\nSec-WebSocket-Version: 13\r\n"));
    EXPECT_EQ(0u, withoutPath.waitForTheRequest().find("GET / HTTP/1.1\r\n"));
    delete first;
    delete second;
}

TEST(WebSocketConnectionTest, given_aServerThatDoesNotAccept_when_connecting_then_givesNoClient)
{
    // Arrange: another answer, and the end of the connection without one or inside of it
    for ( const char *response : {"HTTP/1.1 404 Not Found\r\n\r\n", "", "HTTP/1.1 101 Switching\r\n"} ) {
        HandshakeServer server(response, false);

        // Action
        _WebSocketConnection *client = _WebSocketConnection::connect(server.url("/"));
        server.waitForTheRequest();

        // Assert
        EXPECT_EQ(nullptr, client) << response;
        delete client;
    }
}

TEST(WebSocketConnectionTest, given_wrongUrls_when_connecting_then_givesNoClient)
{
    // Arrange: a port where nobody listens any more
    int freePort;
    {
        java::net::ServerSocket server(0);
        freePort = server.getLocalPort();
    }
    const java::String closed = java::String("ws://127.0.0.1:") + java::String::valueOf(freePort) + "/";
    const java::String urls[] = {"http://127.0.0.1/", "", "ws://", "ws:///path", "ws://:80/", "ws://127.0.0.1:port/",
        "ws://127.0.0.1:0/", closed};

    for ( const java::String &url : urls ) {
        // Action
        _WebSocketConnection *client = _WebSocketConnection::connect(url);

        // Assert
        EXPECT_EQ(nullptr, client) << url.c_str();
        delete client;
    }
}

TEST(WebSocketConnectionTest, given_aTextInFragments_when_reading_then_joinsThem)
{
    // Arrange: a ping comes between them
    Connection connection;
    connection.send(frameOf(0x01, "one ", 1) + frameOf(PING, "p", 1) + frameOf(0x00, "two ", 1) +
        frameOf(static_cast<char>(0x80), "three", 1) + frameOf(TEXT, "next", 1));

    // Action, Assert
    EXPECT_EQ("one two three", textOf(connection.getClient()));
    EXPECT_EQ("next", textOf(connection.getClient()));
}

TEST(WebSocketConnectionTest, given_messagesOfEachSize_when_sending_then_theirLengthsAndBytes)
{
    // Arrange: fewer bytes than the ones that the system keeps for the other end
    Connection connection;
    const std::string sizes[] = {std::string(125, 'a'), std::string(300, 'b'), std::string(70000, 'c')};
    const std::string mask(4, '\0');
    const std::string expected = std::string("\x82\xFD", 2) + mask + sizes[0] +
        std::string("\x81\xFE\x01\x2C", 4) + mask + sizes[1] +
        std::string("\x81\xFF\0\0\0\0\0\x01\x11\x70", 10) + mask + sizes[2];
    std::string received;
    java::Runnable task = [&]() { received = connection.receive(); };
    java::Thread reader(&task);
    reader.start();

    // Action
    bool isBinary = true;
    for ( const std::string &text : sizes ) {
        EXPECT_TRUE(connection.getClient().sendMessage(!isBinary,
            reinterpret_cast<const unsigned char *>(text.data()), static_cast<int>(text.size())));
        isBinary = false;
    }
    EXPECT_FALSE(connection.getClient().sendMessage(true, nullptr, -1));
    connection.getClient().close();
    reader.join();

    // Assert
    EXPECT_TRUE(expected == received);
    EXPECT_FALSE(connection.getClient().sendMessage(true, reinterpret_cast<const unsigned char *>("a"), 1));
    EXPECT_FALSE(connection.getClient().sendClose(1000, "late"));
}

TEST(WebSocketConnectionTest, given_aServerThatIsGone_when_sending_then_itTellsIt)
{
    // Arrange
    Connection connection;
    connection.closeTheOtherEnd();
    const unsigned char byte = 1;
    bool isSent = true;

    // Action: the system knows it after the first answer
    for ( int i = 0; i < 1000 && isSent; i++ ) {
        isSent = connection.getClient().sendMessage(false, &byte, 1);
        java::Thread::sleep(1);
    }

    // Assert
    EXPECT_FALSE(isSent);
    EXPECT_FALSE(connection.getClient().sendClose(1000, ""));
}

TEST(WebSocketConnectionTest, given_aServerThatEndsBeforeTheRequest_when_connecting_then_givesNoClient)
{
    // Arrange: a request that does not fit in the buffers of the system
    java::net::ServerSocket server(0);
    java::Runnable task = [&server]() { delete server.accept(); };
    java::Thread thread(&task);
    thread.start();
    const std::string path(16 * 1024 * 1024, 'a');
    const java::String url = java::String("ws://127.0.0.1:") + java::String::valueOf(server.getLocalPort()) + "/" +
        path.c_str();

    // Action
    _WebSocketConnection *client = _WebSocketConnection::connect(url);
    thread.join();

    // Assert
    EXPECT_EQ(nullptr, client);
    delete client;
}

/// Its thread finds, when it is connected, that nobody uses it
TEST(WebSocketConnectionTest, given_aSocketThatIsConnecting_when_deleting_then_itClosesTheConnection)
{
    // Arrange: a server that has not answered
    HandshakeServer server("", true);
    java::net::http::WebSocket *socket = new java::net::http::WebSocket(server.url("/"));
    server.waitForTheRequest();
    java::Runnable task = [&server]() {
        java::Thread::sleep(20);
        server.send(ACCEPTED);
    };
    java::Thread later(&task);
    later.start();

    // Action
    delete socket;
    later.join();

    // Assert
    EXPECT_EQ("", server.receive());
}
