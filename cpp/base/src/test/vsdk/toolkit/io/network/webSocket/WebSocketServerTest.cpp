#include <gtest/gtest.h>

#include <string>

#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/net/Socket.h"
#include "java/net/http/_WebSocketConnection.h"
#include "vsdk/toolkit/io/network/webSocket/WebSocketMessageHandler.h"
#include "vsdk/toolkit/io/network/webSocket/WebSocketServer.h"
#include "vsdk/toolkit/io/network/webSocket/WebSocketServerConnection.h"

/**
The server of WebSocket on the loopback interface, at a free port, with the
client of `java.net.http` and with frames written by hand.
*/
class WebSocketServerTest : public ::testing::Test
{
  protected:
    /**
    Answers each text between brackets, and nothing to an empty one
    */
    class Echo : public WebSocketMessageHandler
    {
      public:
        java::String handleText(const java::String &message) override
        {
            return message.length() == 0 ? java::String() : java::String("[") + message + "]";
        }
    };

    static const int BYTES = 4096;

    Echo echo;
    WebSocketAccessPolicy policy;

    static java::String urlOf(const WebSocketServer &server, const char *target)
    {
        return java::String("ws://127.0.0.1:") + java::String::valueOf(server.getPort()) + target;
    }

    static void send(java::net::Socket &socket, const std::string &bytes)
    {
        socket.getOutputStream()->write(reinterpret_cast<const unsigned char *>(bytes.data()), 0,
                                        static_cast<int>(bytes.size()));
    }

    static std::string receive(java::net::Socket &socket, size_t size)
    {
        std::string text;
        while (text.size() < size)
        {
            const int value = socket.getInputStream()->read();
            if (value < 0)
            {
                break;
            }
            text += static_cast<char>(value);
        }
        return text;
    }

    static std::string request(const std::string &target, const std::string &extra)
    {
        return "GET " + target + " HTTP/1.1\r\nHost: x\r\nUpgrade: WebSocket\r\nConnection: Upgrade\r\n" +
               "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n" + extra + "\r\n";
    }

    static std::string statusOf(const WebSocketServer &server, const std::string &text)
    {
        java::net::Socket socket("127.0.0.1", server.getPort());
        socket.setSoTimeout(5000);
        send(socket, text);
        return receive(socket, 12).substr(9);
    }

    static std::string frame(int start, const std::string &payload)
    {
        const std::string mask = "\x11\x22\x33\x44";
        std::string bytes(1, static_cast<char>(start));
        bytes += static_cast<char>(0x80 | payload.size());
        bytes += mask;
        for (size_t i = 0; i < payload.size(); i++)
        {
            bytes += static_cast<char>(payload[i] ^ mask[i % 4]);
        }
        return bytes;
    }

    /**
    What the server sends after the handshake for some frames
    */
    static std::string answerTo(const WebSocketServer &server, const std::string &frames, size_t size)
    {
        java::net::Socket socket("127.0.0.1", server.getPort());
        socket.setSoTimeout(5000);
        send(socket, request("/", ""));
        std::string header;
        while (header.find("\r\n\r\n") == std::string::npos)
        {
            header += receive(socket, 1);
        }
        send(socket, frames);
        return receive(socket, size);
    }
};

/// The example of RFC 6455, section 1.3
TEST_F(WebSocketServerTest, acceptsTheKeyOfTheStandard)
{
    EXPECT_STREQ("s3pPLMBiTxaQ9kYGzzhZRbK+xOo=",
                 WebSocketServerConnection::acceptKeyOf("dGhlIHNhbXBsZSBub25jZQ==").c_str());
}

TEST_F(WebSocketServerTest, answersTheMessagesOfItsClients)
{
    WebSocketServer server(echo, policy);
    EXPECT_EQ(-1, server.getPort());
    ASSERT_TRUE(server.start("127.0.0.1", 0));
    EXPECT_FALSE(server.start("127.0.0.1", 0));
    java::net::http::_WebSocketConnection *clients[2];
    for (int i = 0; i < 2; i++)
    {
        clients[i] = java::net::http::_WebSocketConnection::connect(urlOf(server, "/"));
        ASSERT_NE(nullptr, clients[i]);
    }
    const std::string texts[] = {"hello", std::string(300, 'a'), std::string(70000, 'b')};
    for (const std::string &text : texts)
    {
        for (int i = 0; i < 2; i++)
        {
            ASSERT_TRUE(clients[i]->sendMessage(true, reinterpret_cast<const unsigned char *>(text.data()),
                                                static_cast<int>(text.size())));
            java::String answer;
            ASSERT_TRUE(clients[i]->readText(&answer));
            EXPECT_EQ("[" + text + "]", answer.c_str());
        }
    }
    server.stop();
    java::String answer;
    EXPECT_FALSE(clients[0]->readText(&answer));
    delete clients[0];
    delete clients[1];
    EXPECT_FALSE(server.isRunning());
}

TEST_F(WebSocketServerTest, onlyAcceptsWhoThePolicyAccepts)
{
    policy.setKey("secret");
    policy.allowOrigin("http://localhost:4200");
    WebSocketServer server(echo, policy);
    ASSERT_TRUE(server.start("127.0.0.1", 0));
    EXPECT_EQ("101", statusOf(server, request("/?key=secret", "")));
    EXPECT_EQ("101", statusOf(server, request("/?a=b&key=secret", "Origin: http://localhost:4200\r\n")));
    EXPECT_EQ("403", statusOf(server, request("/", "")));
    EXPECT_EQ("403", statusOf(server, request("/?key=secreT", "")));
    EXPECT_EQ("403", statusOf(server, request("/?key=secret", "Origin: http://example.com\r\n")));
    EXPECT_EQ("400", statusOf(server, "GET / HTTP/1.1\r\nHost: x\r\n\r\n"));
}

TEST_F(WebSocketServerTest, readsFragmentsAndAnswersPings)
{
    WebSocketServer server(echo, policy);
    ASSERT_TRUE(server.start("127.0.0.1", 0));
    const std::string frames = frame(0x01, "he") + frame(0x89, "ping") + frame(0x80, "llo") + frame(0x88, "");
    EXPECT_EQ(std::string("\x8A\x04ping") + "\x81\x07[hello]" + std::string("\x88\x02\x03\xE8", 4),
              answerTo(server, frames, BYTES));
}

/// A frame without mask, a continuation of nothing, and a binary one
TEST_F(WebSocketServerTest, endsTheConnectionsThatDoNotFollowTheProtocol)
{
    WebSocketServer server(echo, policy);
    ASSERT_TRUE(server.start("127.0.0.1", 0));
    EXPECT_EQ(std::string("\x88\x02\x03\xEA", 4), answerTo(server, std::string("\x81\x02hi"), BYTES).substr(0, 4));
    EXPECT_EQ(std::string("\x88\x02\x03\xEA", 4), answerTo(server, frame(0x80, "x"), BYTES).substr(0, 4));
    EXPECT_EQ(std::string("\x88\x02\x03\xEB", 4), answerTo(server, frame(0x82, "x"), BYTES).substr(0, 4));
}
