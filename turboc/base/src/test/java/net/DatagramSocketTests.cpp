#include "vsdk/toolkit/common/VSDK.h"
#include "VitralTest.h"

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Thread.h"
#include "java/net/BindException.h"
#include "java/net/DatagramSocket.h"
#include "java/net/UnknownHostException.h"

TEST(DatagramSocketTests, addresses)
{
    EXPECT_STREQ("127.0.0.1", InetAddress::getByName("127.0.0.1").getHostAddress().c_str());
    EXPECT_STREQ("127.0.0.1", InetAddress::getByName("").getHostAddress().c_str());
    EXPECT_STREQ("255.255.255.255", InetAddress::getByName("255.255.255.255").getHostAddress().c_str());
    EXPECT_TRUE(InetAddress::getByName("localhost").isLoopbackAddress());
    EXPECT_TRUE(InetAddress::getByName("0.0.0.0").isAnyLocalAddress());
    EXPECT_TRUE(InetAddress::getByName("127.0.0.1").equals(InetAddress::getLoopbackAddress()));
    EXPECT_FALSE(InetAddress::getByName("10.1.2.3").equals(InetAddress::getByName("10.1.2.4")));
    // The values of Java
    EXPECT_EQ(2130706433, InetAddress::getLoopbackAddress().hashCode());
    EXPECT_EQ(-1, InetAddress::getByName("255.255.255.255").hashCode());
    EXPECT_THROW(InetAddress::getByName("no.such.host.invalid"), UnknownHostException);

    const unsigned char bytes[] = {10, 1, 2, 250};
    const InetAddress address = InetAddress::getByAddress(bytes, 4);
    EXPECT_STREQ("10.1.2.250", address.getHostAddress().c_str());
    EXPECT_EQ(250, address.getAddress()[3]);
    EXPECT_THROW(InetAddress::getByAddress(bytes, 3), UnknownHostException);
}

TEST(DatagramSocketTests, sendsAndReceives)
{
    DatagramSocket a;
    DatagramSocket b;
    EXPECT_GT(a.getLocalPort(), 0);
    EXPECT_NE(a.getLocalPort(), b.getLocalPort());

    unsigned char data[] = {1, 2, 3, 4, 5, 6};
    unsigned char buffer[] = {0, 0, 0, 0, 99};
    DatagramPacket received(buffer, 4);
    EXPECT_TRUE(received.getAddress() == NULL);

    // What does not fit is lost
    a.send(DatagramPacket(data, 1, 5, InetAddress::getLoopbackAddress(), b.getLocalPort()));
    b.receive(received);
    EXPECT_EQ(4, received.getLength());
    EXPECT_EQ(2, buffer[0]);
    EXPECT_EQ(5, buffer[3]);
    EXPECT_EQ(99, buffer[4]);
    EXPECT_TRUE(received.getAddress()->isLoopbackAddress());
    EXPECT_EQ(a.getLocalPort(), received.getPort());

    // A short datagram does not limit the next one; setLength does
    const DatagramPacket two(data, 2, InetAddress::getLoopbackAddress(), b.getLocalPort());
    const DatagramPacket four(data, 4, InetAddress::getLoopbackAddress(), b.getLocalPort());
    a.send(two);
    b.receive(received);
    EXPECT_EQ(2, received.getLength());
    a.send(four);
    b.receive(received);
    EXPECT_EQ(4, received.getLength());
    received.setLength(1);
    a.send(four);
    b.receive(received);
    EXPECT_EQ(1, received.getLength());

    // The received packet goes back to its sender
    b.send(received);
    DatagramPacket answer(buffer, 4);
    a.receive(answer);
    EXPECT_EQ(1, answer.getLength());
    EXPECT_EQ(b.getLocalPort(), answer.getPort());
}

TEST(DatagramSocketTests, wrongArguments)
{
    DatagramSocket socket;
    unsigned char data[2] = {0, 0};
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
TEST(DatagramSocketTests, closeEndsTheReceptions)
{
    DatagramSocket socket;
#ifndef VITRAL_WITHOUT_PTHREADS
    DatagramSocketTestReceiver first(&socket);
    DatagramSocketTestReceiver second(&socket);
    Thread firstThread(&first);
    Thread secondThread(&second);
    firstThread.start();
    secondThread.start();
    Thread::sleep(50);
    socket.close();
    firstThread.join();
    secondThread.join();
    EXPECT_TRUE(first.hasEnded());
    EXPECT_TRUE(second.hasEnded());
#else
    socket.close();
#endif

    EXPECT_TRUE(socket.isClosed());
    EXPECT_EQ(-1, socket.getLocalPort());
    unsigned char data[1] = {0};
    DatagramPacket packet(data, 1, InetAddress::getLoopbackAddress(), 9);
    EXPECT_THROW(socket.send(packet), SocketException);
    EXPECT_THROW(socket.receive(packet), SocketException);
    socket.close();
}

VITRAL_TEST_MAIN()
