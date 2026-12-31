#include <string>
#include <memory>

#include <gtest/gtest.h>

#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/lang/RuntimeException.h"
#include "java/net/InetAddress.h"
#include "java/net/ServerSocket.h"
#include "java/net/Socket.h"
#include "java/net/SocketTimeoutException.h"
#include "java/lang/ResourceLimit.h"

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

TEST(SocketTest, given_theLoopbackAddress_when_itIsBound_then_onlyItAcceptsClients)
{
    // 1. Arrange
    java::net::ServerSocket server(0, 4, java::net::InetAddress::getLoopbackAddress());
    ASSERT_TRUE(server.isBound());

    // Action
    const java::net::Socket client("127.0.0.1", server.getLocalPort());
    // Another address of this computer: a server on all of them accepts it
    const java::net::Socket other("127.0.0.2", server.getLocalPort());

    // Assert
    EXPECT_TRUE(client.isConnected());
    EXPECT_FALSE(other.isConnected());
}

TEST(SocketTest, given_aTimeLimit_when_nothingArrives_then_theWaitEndsAndTheSocketsWork)
{
    // 1. Arrange
    java::net::ServerSocket server(0);
    server.setSoTimeout(20);

    // Action, Assert
    EXPECT_THROW(delete server.accept(), java::net::SocketTimeoutException);
    java::net::Socket client("127.0.0.1", server.getLocalPort());
    const std::unique_ptr<java::net::Socket> accepted(server.accept());
    ASSERT_NE(nullptr, accepted);
    client.setSoTimeout(20);
    EXPECT_THROW(client.getInputStream()->read(), java::net::SocketTimeoutException);
    accepted->getOutputStream()->write('a');
    client.setSoTimeout(0);
    EXPECT_EQ('a', client.getInputStream()->read());
}

TEST(SocketTest, given_aClosedOutput_when_theOtherSideReads_then_itFindsTheEndAndCanAnswer)
{
    // 1. Arrange
    java::net::ServerSocket server(0);
    java::net::Socket client("127.0.0.1", server.getLocalPort());
    const std::unique_ptr<java::net::Socket> accepted(server.accept());
    ASSERT_NE(nullptr, accepted);

    // Action
    client.shutdownOutput();

    // Assert
    EXPECT_EQ(-1, accepted->getInputStream()->read());
    accepted->getOutputStream()->write('b');
    EXPECT_EQ('b', client.getInputStream()->read());
    client.shutdownInput();
    EXPECT_EQ(-1, client.getInputStream()->read());
}

/// It would end the program with a SIGPIPE
TEST(SocketTest, given_aClientThatIsGone_when_theServerWrites_then_anExceptionIsThrown)
{
    // 1. Arrange
    java::net::ServerSocket server(0);
    std::unique_ptr<java::net::Socket> client(
        new java::net::Socket("127.0.0.1", server.getLocalPort()));
    const std::unique_ptr<java::net::Socket> accepted(server.accept());
    ASSERT_NE(nullptr, accepted);
    client.reset();

    // Action, Assert
    EXPECT_THROW({
        for ( int i = 0; i < 1000; i++ ) {
            accepted->getOutputStream()->write('c');
            java::Thread::sleep(1);
        }
    }, java::RuntimeException);
}

/// Waits for a connection and keeps what `accept` gives.
class Acceptor : public java::Runnable {
  private:
    /// BORROW: server of the test; must outlive this object; never deleted here.
    java::net::ServerSocket *serverRef;

  public:
    bool isEnded;
    bool hasClient;

    /// BORROW: `serverRef`: server of the test; must outlive this object; never deleted here.
    explicit Acceptor(java::net::ServerSocket *serverRef) :
        serverRef(serverRef), isEnded(false), hasClient(false) {}

    void
    run() override
    {
        /// OWN: deleted in this function.
        java::net::Socket *client = serverRef->accept();
        hasClient = client != nullptr;
        delete client;
        isEnded = true;
    }
};

TEST(SocketTest, given_threadsThatAccept_when_theServerIsClosed_then_theyEndWithoutAClient)
{
    // Arrange
    java::net::ServerSocket server(0);
    Acceptor first(&server);
    Acceptor second(&server);
    java::Thread firstThread(&first);
    java::Thread secondThread(&second);
    firstThread.start();
    secondThread.start();
    java::Thread::sleep(50);

    // Action
    server.close();
    firstThread.join();
    secondThread.join();

    // Assert
    EXPECT_TRUE(first.isEnded && second.isEnded);
    EXPECT_FALSE(first.hasClient || second.hasClient);
    EXPECT_TRUE(server.isClosed());
    EXPECT_EQ(-1, server.getLocalPort());
    EXPECT_EQ(nullptr, server.accept());
}

/// The number of the closed descriptor is the one of the next socket
TEST(SocketTest, given_aClosedStream_when_theSocketIsClosed_then_theNextSocketIsStillOpen)
{
    // Arrange
    java::net::ServerSocket server(0);
    java::net::Socket first("127.0.0.1", server.getLocalPort());

    // Action
    first.getInputStream()->close();
    java::net::Socket second("127.0.0.1", server.getLocalPort());
    first.getOutputStream()->close();
    first.close();

    // Assert
    EXPECT_TRUE(first.isClosed());
    EXPECT_EQ(-1, first.getInputStream()->read());
    EXPECT_THROW(first.getOutputStream()->write('a'), java::RuntimeException);
    delete server.accept();
    java::net::Socket *accepted = server.accept();
    ASSERT_NE(nullptr, accepted);
    second.getOutputStream()->write('b');
    EXPECT_EQ('b', accepted->getInputStream()->read());
    delete accepted;
}

/// Java throws `SocketException`; C++ writes the error, and there is no socket
TEST(SocketTest, given_noDescriptors_when_makingSockets_then_theyAreNotOpen)
{
    java::net::ServerSocket server(0);
    testing::internal::CaptureStderr();
    {
        const FreeDescriptors limit(0);
        const java::net::Socket client("127.0.0.1", server.getLocalPort());
        EXPECT_FALSE(client.isConnected());
        const java::net::ServerSocket other(0);
        EXPECT_FALSE(other.isBound());
    }
    {
        const FreeDescriptors limit(1);
        const java::net::ServerSocket withoutPipe(0);
        EXPECT_FALSE(withoutPipe.isBound());
    }
    const std::string errors = testing::internal::GetCapturedStderr();
    EXPECT_NE(std::string::npos, errors.find("ServerSocket: socket"));
    EXPECT_NE(std::string::npos, errors.find("ServerSocket: pipe"));
}

TEST(SocketTest, given_aFailureOfTheSystem_when_accepting_then_thereIsNoClient)
{
    // Arrange
    java::net::ServerSocket server(0);
    const java::net::Socket client("127.0.0.1", server.getLocalPort());
    ASSERT_TRUE(client.isConnected());
    std::unique_ptr<java::net::Socket> withoutWait;
    std::unique_ptr<java::net::Socket> withoutDescriptor;

    // Action
    testing::internal::CaptureStderr();
    {
        const ResourceLimit limit(RLIMIT_NOFILE, 1);
        withoutWait.reset(server.accept());
    }
    {
        const FreeDescriptors limit(0);
        withoutDescriptor.reset(server.accept());
    }
    const std::string errors = testing::internal::GetCapturedStderr();
    const std::unique_ptr<java::net::Socket> accepted(server.accept());

    // Assert: the client was waiting
    EXPECT_EQ(nullptr, withoutWait);
    EXPECT_EQ(nullptr, withoutDescriptor);
    EXPECT_NE(std::string::npos, errors.find("ServerSocket: accept"));
    EXPECT_NE(nullptr, accepted);
}
