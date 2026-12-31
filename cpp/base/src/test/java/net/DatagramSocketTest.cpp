#include <sys/mman.h>
#include <vector>
#include <gtest/gtest.h>
#include <unistd.h>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Thread.h"
#include "java/net/BindException.h"
#include "java/net/DatagramSocket.h"
#include "java/net/UnknownHostException.h"
#include "java/lang/ResourceLimit.h"
#include "java/net/SocketException.h"

using java::net::DatagramPacket;
using java::net::DatagramSocket;
using java::net::InetAddress;

TEST(DatagramSocketTest, AddressesOfPrivateNetworks)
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

// The values of Java
TEST(DatagramSocketTest, NameThatAnAddressWasMadeWith)
{
    // Action / Assert
    EXPECT_STREQ("localhost", InetAddress::getLoopbackAddress().getHostName().c_str());
    EXPECT_STREQ("localhost", InetAddress::getByName("").getHostName().c_str());
    EXPECT_STREQ("LocalHost", InetAddress::getByName("LocalHost").getHostName().c_str());
    EXPECT_TRUE(InetAddress::getByName("LocalHost").equals(InetAddress::getByName("127.0.0.1")));
}

TEST(DatagramSocketTest, NameOfAnAddressMadeWithoutIt)
{
    // Arrange
    const unsigned char loopback[] = {127, 0, 0, 1};

    // Action
    const java::String name = InetAddress::getByName("127.0.0.1").getHostName();

    // Assert: it is a name that has the address, or the address itself
    EXPECT_TRUE(InetAddress::getByName(name).equals(InetAddress::getLoopbackAddress()));
    EXPECT_STREQ(name.c_str(), InetAddress::getByAddress(loopback, 4).getHostName().c_str());
    EXPECT_STREQ("0.0.0.0", InetAddress::getByName("0.0.0.0").getHostName().c_str());
}

TEST(DatagramSocketTest, LocalHost)
{
    // Arrange
    char name[256] = "";
    ASSERT_EQ(0, gethostname(name, sizeof(name) - 1));

    // Action / Assert
    try {
        const InetAddress local = InetAddress::getLocalHost();
        EXPECT_STREQ(name, local.getHostName().c_str());
        EXPECT_TRUE(local.equals(InetAddress::getByName(name)));
    }
    catch ( const java::net::UnknownHostException &e ) {
        // The name of this machine has no address
        EXPECT_TRUE(e.getMessage().startsWith((java::String(name) + ": " + name + ": ").c_str()));
    }
}

TEST(DatagramSocketTest, addresses)
{
    // 1. Arrange
    const unsigned char bytes[] = {10, 1, 2, 250};
    const InetAddress address = InetAddress::getByAddress(bytes, 4);

    // Action
    const java::String hostAddress1 = InetAddress::getByName("127.0.0.1").getHostAddress();
    const java::String hostAddress2 = InetAddress::getByName("").getHostAddress();
    const java::String hostAddress3 = InetAddress::getByName("255.255.255.255").getHostAddress();
    const bool isLoopbackAddress = InetAddress::getByName("localhost").isLoopbackAddress();
    const bool isAnyLocalAddress = InetAddress::getByName("0.0.0.0").isAnyLocalAddress();
    const bool equal1 =
        InetAddress::getByName("127.0.0.1").equals(InetAddress::getLoopbackAddress());
    const bool equal2 =
        InetAddress::getByName("10.1.2.3").equals(InetAddress::getByName("10.1.2.4"));
    // The values of Java
    const int hashCode1 = InetAddress::getLoopbackAddress().hashCode();
    const int hashCode2 = InetAddress::getByName("255.255.255.255").hashCode();
    const java::String hostAddress4 = address.getHostAddress();
    const unsigned char* address2 = address.getAddress();

    // Assert
    EXPECT_STREQ("127.0.0.1", hostAddress1.c_str());
    EXPECT_STREQ("127.0.0.1", hostAddress2.c_str());
    EXPECT_STREQ("255.255.255.255", hostAddress3.c_str());
    EXPECT_TRUE(isLoopbackAddress);
    EXPECT_TRUE(isAnyLocalAddress);
    EXPECT_TRUE(equal1);
    EXPECT_FALSE(equal2);
    EXPECT_EQ(2130706433, hashCode1);
    EXPECT_EQ(-1, hashCode2);

    // Action / Assert
    EXPECT_THROW(InetAddress::getByName("no.such.host.invalid"), java::net::UnknownHostException);

    // Assert
    EXPECT_STREQ("10.1.2.250", hostAddress4.c_str());
    EXPECT_EQ(250, address2[3]);

    // Action / Assert
    EXPECT_THROW(InetAddress::getByAddress(bytes, 3), java::net::UnknownHostException);
}

TEST(DatagramSocketTest, socketsHaveTheirOwnPorts)
{
    // 1. Arrange
    DatagramSocket a;
    DatagramSocket b;

    // Action
    const int portOfA = a.getLocalPort();
    const int portOfB = b.getLocalPort();

    // Assert
    EXPECT_GT(portOfA, 0);
    EXPECT_NE(portOfA, portOfB);
}

TEST(DatagramSocketTest, whatDoesNotFitIsLost)
{
    // 1. Arrange
    DatagramSocket a;
    DatagramSocket b;
    unsigned char data[] = {1, 2, 3, 4, 5, 6};
    unsigned char buffer[] = {0, 0, 0, 0, 99};
    DatagramPacket received(buffer, 4);
    const java::net::InetAddress* addressBefore = received.getAddress();

    // Action
    a.send(DatagramPacket(data, 1, 5, InetAddress::getLoopbackAddress(), b.getLocalPort()));
    b.receive(received);

    // Assert
    EXPECT_EQ(nullptr, addressBefore);
    EXPECT_EQ(4, received.getLength());
    EXPECT_EQ(2, buffer[0]);
    EXPECT_EQ(5, buffer[3]);
    EXPECT_EQ(99, buffer[4]);
    EXPECT_TRUE(received.getAddress()->isLoopbackAddress());
    EXPECT_EQ(a.getLocalPort(), received.getPort());
}

TEST(DatagramSocketTest, sendsAndReceives)
{
    // 1. Arrange
    DatagramSocket a;
    DatagramSocket b;
    unsigned char data[] = {1, 2, 3, 4, 5, 6};
    unsigned char buffer[] = {0, 0, 0, 0, 99};
    DatagramPacket received(buffer, 4);
    DatagramPacket answer(buffer, 4);
    const DatagramPacket five(data, 1, 5, InetAddress::getLoopbackAddress(), b.getLocalPort());
    const DatagramPacket two(data, 2, InetAddress::getLoopbackAddress(), b.getLocalPort());
    const DatagramPacket four(data, 4, InetAddress::getLoopbackAddress(), b.getLocalPort());
    a.send(five);
    b.receive(received);

    // Action
    // A short datagram does not limit the next one; setLength does
    a.send(two);
    b.receive(received);
    const int lengthOfTwo = received.getLength();
    a.send(four);
    b.receive(received);
    const int lengthOfFour = received.getLength();
    received.setLength(1);
    a.send(four);
    b.receive(received);
    const int lengthWithLimit = received.getLength();
    // The received packet goes back to its sender
    b.send(received);
    a.receive(answer);

    // Assert
    EXPECT_EQ(2, lengthOfTwo);
    EXPECT_EQ(4, lengthOfFour);
    EXPECT_EQ(1, lengthWithLimit);
    EXPECT_EQ(1, answer.getLength());
    EXPECT_EQ(b.getLocalPort(), answer.getPort());
}

TEST(DatagramSocketTest, wrongArguments)
{
    // 1. Arrange
    DatagramSocket socket;
    unsigned char data[2] = {0, 0};

    // Action / Assert
    EXPECT_THROW(DatagramSocket(70000), java::IllegalArgumentException);
    EXPECT_THROW(DatagramSocket(socket.getLocalPort()), java::net::BindException);
    EXPECT_THROW(DatagramPacket(data, -1), java::IllegalArgumentException);
    EXPECT_THROW(DatagramPacket(data, 1, InetAddress::getLoopbackAddress(), 70000), java::IllegalArgumentException);
    EXPECT_THROW(socket.send(DatagramPacket(data, 2)), java::IllegalArgumentException);
}

TEST(DatagramSocketTest, closeEndsTheReceptions)
{
    // 1. Arrange
    DatagramSocket socket;
    unsigned char data[1] = {0};
    bool ended[2] = {false, false};
    java::Runnable first = [&]() {
        unsigned char data[1];
        DatagramPacket packet(data, 1);
        try {
            socket.receive(packet);
        }
        catch ( const java::net::SocketException & ) {
            ended[0] = true;
        }
    };
    java::Runnable second = [&]() {
        unsigned char data[1];
        DatagramPacket packet(data, 1);
        try {
            socket.receive(packet);
        }
        catch ( const java::net::SocketException & ) {
            ended[1] = true;
        }
    };
    java::Thread firstThread(&first);
    java::Thread secondThread(&second);
    DatagramPacket packet(data, 1, InetAddress::getLoopbackAddress(), 9);

    // Action
    firstThread.start();
    secondThread.start();
    java::Thread::sleep(50);
    socket.close();
    firstThread.join();
    secondThread.join();

    // Assert
    EXPECT_TRUE(ended[0]);
    EXPECT_TRUE(ended[1]);
    EXPECT_TRUE(socket.isClosed());
    EXPECT_EQ(-1, socket.getLocalPort());

    // Action / Assert
    EXPECT_THROW(socket.send(packet), java::net::SocketException);
    EXPECT_THROW(socket.receive(packet), java::net::SocketException);

    socket.close();
}

TEST(DatagramSocketTest, WithoutDescriptorsThereIsNoSocket)
{
    for ( int count = 0; count < 2; count++ ) {
        const FreeDescriptors limit(count);
        EXPECT_THROW(DatagramSocket(), java::net::SocketException) << count;
        EXPECT_THROW(DatagramSocket(), java::net::SocketException) << "it did not close them, " << count;
    }
}

TEST(DatagramSocketTest, ADatagramThatIsTooLongIsNotSent)
{
    // Arrange: the longest one has 65507 bytes
    DatagramSocket socket;
    std::vector<unsigned char> bytes(65535);
    DatagramPacket packet(bytes.data(), 65535, InetAddress::getLoopbackAddress(), socket.getLocalPort());

    // Action, Assert
    EXPECT_THROW(socket.send(packet), java::net::SocketException);
    EXPECT_THROW(packet.setLength(-1), java::IllegalArgumentException);
    packet.setLength(1);
    socket.send(packet);
    socket.receive(packet);
    EXPECT_EQ(1, packet.getLength());
}

TEST(DatagramSocketTest, AFailureOfTheSystemIsAnException)
{
    // Arrange: a buffer that can not be written
    DatagramSocket socket;
    unsigned char byte = 5;
    const long page = sysconf(_SC_PAGESIZE);
    void *memory = mmap(nullptr, static_cast<size_t>(page), PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    ASSERT_NE(MAP_FAILED, memory);
    DatagramPacket readOnly(static_cast<unsigned char *>(memory), 8);
    socket.send(DatagramPacket(&byte, 1, InetAddress::getLoopbackAddress(), socket.getLocalPort()));

    // Action, Assert
    EXPECT_THROW(socket.receive(readOnly), java::net::SocketException);
    munmap(memory, static_cast<size_t>(page));

    // Action, Assert: the wait is for two descriptors
    DatagramPacket packet(&byte, 1);
    const ResourceLimit limit(RLIMIT_NOFILE, 1);
    EXPECT_THROW(socket.receive(packet), java::net::SocketException);
}
