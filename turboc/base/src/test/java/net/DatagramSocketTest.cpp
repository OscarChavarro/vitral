#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <string.h>
#include <unistd.h>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Thread.h"
#include "java/net/BindException.h"
#include "java/net/DatagramSocket.h"
#include "java/net/UnknownHostException.h"

TEST(DatagramSocketTest, addresses)
{
    // Action
    const InetAddress numeric = InetAddress::getByName("127.0.0.1");
    const InetAddress empty = InetAddress::getByName("");
    const InetAddress broadcast = InetAddress::getByName("255.255.255.255");
    const InetAddress localhost = InetAddress::getByName("localhost");
    const InetAddress any = InetAddress::getByName("0.0.0.0");
    const InetAddress first = InetAddress::getByName("10.1.2.3");
    const InetAddress second = InetAddress::getByName("10.1.2.4");

    // Assert
    EXPECT_STREQ("127.0.0.1", numeric.getHostAddress().c_str());
    EXPECT_STREQ("127.0.0.1", empty.getHostAddress().c_str());
    EXPECT_STREQ("255.255.255.255", broadcast.getHostAddress().c_str());
    EXPECT_TRUE(localhost.isLoopbackAddress());
    EXPECT_TRUE(any.isAnyLocalAddress());
    EXPECT_TRUE(numeric.equals(InetAddress::getLoopbackAddress()));
    EXPECT_FALSE(first.equals(second));
    // The values of Java
    EXPECT_EQ(2130706433, InetAddress::getLoopbackAddress().hashCode());
    EXPECT_EQ(-1, broadcast.hashCode());

    // Action / Assert
    EXPECT_THROW(InetAddress::getByName("no.such.host.invalid"), UnknownHostException);
}

// The values of Java
TEST(DatagramSocketTest, nameThatAnAddressWasMadeWith)
{
    // Action
    const InetAddress named = InetAddress::getByName("LocalHost");
    const InetAddress empty = InetAddress::getByName("");

    // Assert
    EXPECT_STREQ("localhost", InetAddress::getLoopbackAddress().getHostName().c_str());
    EXPECT_STREQ("localhost", empty.getHostName().c_str());
    EXPECT_STREQ("LocalHost", named.getHostName().c_str());
    EXPECT_TRUE(named.equals(InetAddress::getByName("127.0.0.1")));
}

TEST(DatagramSocketTest, nameOfAnAddressMadeWithoutIt)
{
    // 1. Arrange
    const unsigned char loopback[] = {127, 0, 0, 1};

    // Action
    const String name = InetAddress::getByName("127.0.0.1").getHostName();
    const String nameOfBytes = InetAddress::getByAddress(loopback, 4).getHostName();
    const String nameOfAny = InetAddress::getByName("0.0.0.0").getHostName();

    // Assert: it is a name that has the address, or the address itself
    EXPECT_TRUE(InetAddress::getByName(name).equals(InetAddress::getLoopbackAddress()));
    EXPECT_STREQ(name.c_str(), nameOfBytes.c_str());
    EXPECT_STREQ("0.0.0.0", nameOfAny.c_str());
}

TEST(DatagramSocketTest, localHost)
{
    // 1. Arrange
    char name[256];
    memset(name, 0, sizeof(name));
    EXPECT_EQ(0, gethostname(name, sizeof(name) - 1));

    // Action / Assert
    try {
        const InetAddress local = InetAddress::getLocalHost();
        EXPECT_STREQ(name, local.getHostName().c_str());
        EXPECT_TRUE(local.equals(InetAddress::getByName(name)));
    }
    catch ( const UnknownHostException &e ) {
        // The name of this machine has no address
        const String start = String(name) + ": " + name + ": ";
        EXPECT_TRUE(e.getMessage().startsWith(start.c_str()));
    }
}

TEST(DatagramSocketTest, addressesOfPrivateNetworks)
{
    // Action / Assert
    EXPECT_TRUE(InetAddress::getByName("10.0.0.1").isSiteLocalAddress());
    EXPECT_FALSE(InetAddress::getByName("172.15.0.1").isSiteLocalAddress());
    EXPECT_TRUE(InetAddress::getByName("172.16.0.1").isSiteLocalAddress());
    EXPECT_TRUE(InetAddress::getByName("172.31.255.1").isSiteLocalAddress());
    EXPECT_FALSE(InetAddress::getByName("172.32.0.1").isSiteLocalAddress());
    EXPECT_FALSE(InetAddress::getByName("192.167.0.1").isSiteLocalAddress());
    EXPECT_TRUE(InetAddress::getByName("192.168.4.5").isSiteLocalAddress());
    EXPECT_FALSE(InetAddress::getByName("127.0.0.1").isSiteLocalAddress());
    EXPECT_FALSE(InetAddress::getByName("8.8.8.8").isSiteLocalAddress());
}

TEST(DatagramSocketTest, addressesFromBytes)
{
    // 1. Arrange
    const unsigned char bytes[] = {10, 1, 2, 250};

    // Action
    const InetAddress address = InetAddress::getByAddress(bytes, 4);

    // Assert
    EXPECT_STREQ("10.1.2.250", address.getHostAddress().c_str());
    EXPECT_EQ(250, address.getAddress()[3]);

    // Action / Assert
    EXPECT_THROW(InetAddress::getByAddress(bytes, 3), UnknownHostException);
}

TEST(DatagramSocketTest, sendsAndReceives)
{
    // 1. Arrange
    unsigned char data[] = {1, 2, 3, 4, 5, 6};
    unsigned char buffer[] = {0, 0, 0, 0, 99};
    DatagramPacket received(buffer, 4);

    // Action
    DatagramSocket a;
    DatagramSocket b;

    // Assert
    EXPECT_GT(a.getLocalPort(), 0);
    EXPECT_NE(a.getLocalPort(), b.getLocalPort());

    EXPECT_TRUE(received.getAddress() == NULL);

    // Action
    // What does not fit is lost
    a.send(DatagramPacket(data, 1, 5, InetAddress::getLoopbackAddress(), b.getLocalPort()));
    b.receive(received);

    // Assert
    EXPECT_EQ(4, received.getLength());
    EXPECT_EQ(2, buffer[0]);
    EXPECT_EQ(5, buffer[3]);
    EXPECT_EQ(99, buffer[4]);
    EXPECT_TRUE(received.getAddress()->isLoopbackAddress());
    EXPECT_EQ(a.getLocalPort(), received.getPort());

    // Action
    // A short datagram does not limit the next one; setLength does
    const DatagramPacket two(data, 2, InetAddress::getLoopbackAddress(), b.getLocalPort());
    const DatagramPacket four(data, 4, InetAddress::getLoopbackAddress(), b.getLocalPort());
    a.send(two);
    b.receive(received);

    // Assert
    EXPECT_EQ(2, received.getLength());

    // Action
    a.send(four);
    b.receive(received);

    // Assert
    EXPECT_EQ(4, received.getLength());

    // Action
    received.setLength(1);
    a.send(four);
    b.receive(received);

    // Assert
    EXPECT_EQ(1, received.getLength());

    // Action
    // The received packet goes back to its sender
    b.send(received);
    DatagramPacket answer(buffer, 4);
    a.receive(answer);

    // Assert
    EXPECT_EQ(1, answer.getLength());
    EXPECT_EQ(b.getLocalPort(), answer.getPort());
}

TEST(DatagramSocketTest, wrongArguments)
{
    // 1. Arrange
    DatagramSocket socket;
    unsigned char data[2] = {0, 0};

    // Action / Assert
    EXPECT_THROW(DatagramSocket(70000), IllegalArgumentException);
    EXPECT_THROW(DatagramSocket(socket.getLocalPort()), BindException);
    EXPECT_THROW(DatagramPacket(data, -1), IllegalArgumentException);
    EXPECT_THROW(DatagramPacket(data, 1, InetAddress::getLoopbackAddress(), 70000), IllegalArgumentException);
    EXPECT_THROW(socket.send(DatagramPacket(data, 2)), IllegalArgumentException);
}

#ifndef VITRAL_WITHOUT_PTHREADS
// Waits for a datagram that never arrives, until the socket is closed
class DatagramSocketTestReceiver : public Runnable {
  private:
    DatagramSocket *socket;
    BOOLEAN ended;

  public:
    explicit DatagramSocketTestReceiver(DatagramSocket *s): socket(s), ended(FALSE) {}

    BOOLEAN
    hasEnded() const
    {
        return ended;
    }

    void
    run()
    {
        unsigned char data[1];
        DatagramPacket packet(data, 1);
        try {
            socket->receive(packet);
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const SocketException & ) {
            ended = TRUE;
        }
#endif
    }
};
#endif

/*
C++ port note: the receptions in progress need threads, so without POSIX threads
(VITRAL_WITHOUT_PTHREADS) only the closed socket is tested.
*/
TEST(DatagramSocketTest, closeEndsTheReceptions)
{
    // 1. Arrange
    DatagramSocket socket;
    unsigned char data[1] = {0};
    DatagramPacket packet(data, 1, InetAddress::getLoopbackAddress(), 9);
#ifndef VITRAL_WITHOUT_PTHREADS
    DatagramSocketTestReceiver first(&socket);
    DatagramSocketTestReceiver second(&socket);
    Thread firstThread(&first);
    Thread secondThread(&second);
    firstThread.start();
    secondThread.start();
    Thread::sleep(50);
#endif

    // Action
    socket.close();
#ifndef VITRAL_WITHOUT_PTHREADS
    firstThread.join();
    secondThread.join();
#endif

    // Assert
#ifndef VITRAL_WITHOUT_PTHREADS
    EXPECT_TRUE(first.hasEnded());
    EXPECT_TRUE(second.hasEnded());
#endif
    EXPECT_TRUE(socket.isClosed());
    EXPECT_EQ(-1, socket.getLocalPort());

    // Action / Assert
    EXPECT_THROW(socket.send(packet), SocketException);
    EXPECT_THROW(socket.receive(packet), SocketException);
    socket.close();
}

VITRAL_TEST_MAIN()
