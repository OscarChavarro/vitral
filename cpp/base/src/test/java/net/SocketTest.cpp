#include <memory>

#include <gtest/gtest.h>

#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/net/ServerSocket.h"
#include "java/net/Socket.h"

// Connections of this computer with itself, at a free port.

TEST(SocketTest, bytesGoInBothDirections)
{
    // 1. Arrange
    java::net::ServerSocket server(0);
    ASSERT_TRUE(server.isBound());
    java::net::Socket client("127.0.0.1", server.getLocalPort());
    ASSERT_TRUE(client.isConnected());
    const std::unique_ptr<java::net::Socket> accepted(server.accept());
    ASSERT_NE(nullptr, accepted);
    const unsigned char text[] = {'x', 'a', 'b', 'c'};
    unsigned char received[3] = {};

    // Action
    client.getOutputStream()->write(200);
    client.getOutputStream()->write(text, 1, 3);
    client.getOutputStream()->flush();
    const int first = accepted->getInputStream()->read();
    int count = 0;
    while ( count < 3 ) {
        const int n = accepted->getInputStream()->read(received, count, 3 - count);
        ASSERT_GT(n, 0);
        count += n;
    }
    accepted->getOutputStream()->write('!');
    const int answer = client.getInputStream()->read();
    accepted->close();
    const int end = client.getInputStream()->read();

    // Assert
    EXPECT_EQ(200, first);
    EXPECT_EQ('a', received[0]);
    EXPECT_EQ('c', received[2]);
    EXPECT_EQ('!', answer);
    EXPECT_EQ(-1, end);
    EXPECT_TRUE(accepted->isClosed());
}

/// Java throws `BindException`; C++ writes the error and the socket is not bound
TEST(SocketTest, aPortHasOneServer)
{
    // 1. Arrange
    java::net::ServerSocket first(0);
    ASSERT_TRUE(first.isBound());

    // Action
    testing::internal::CaptureStderr();
    java::net::ServerSocket second(first.getLocalPort());
    testing::internal::GetCapturedStderr();

    // Assert
    EXPECT_FALSE(second.isBound());
    EXPECT_TRUE(second.isClosed());
    EXPECT_EQ(-1, second.getLocalPort());
}

/// Java throws `ConnectException` or `UnknownHostException`; C++ gives a closed socket
TEST(SocketTest, withoutServerThereIsNoConnection)
{
    // 1. Arrange
    int port;
    {
        java::net::ServerSocket server(0);
        port = server.getLocalPort();
    }

    // Action
    java::net::Socket socket("127.0.0.1", port);
    java::net::Socket withoutHost("not a host name", port);

    // Assert
    EXPECT_TRUE(socket.isClosed());
    EXPECT_FALSE(socket.isConnected());
    EXPECT_TRUE(withoutHost.isClosed());
}
