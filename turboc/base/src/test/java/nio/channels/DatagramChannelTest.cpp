#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Thread.h"
#include "java/net/BindException.h"
#include "java/net/StandardSocketOptions.h"
#include "java/nio/channels/AlreadyBoundException.h"
#include "java/nio/channels/AsynchronousCloseException.h"
#include "java/nio/channels/DatagramChannel.h"

/*
C++ port note: the objects that a channel gives belong to the caller, and there
are no smart pointers.
*/
static DatagramChannel *
openLocal()
{
    DatagramChannel *channel = DatagramChannel::open();
    const InetSocketAddress anyPort(InetAddress::getLoopbackAddress(), 0);
    channel->bind(&anyPort);
    return channel;
}

TEST(DatagramChannelTest, datagramsGoFromOneChannelToAnother)
{
    // 1. Arrange
    DatagramChannel *sender = openLocal();
    DatagramChannel *receiver = openLocal();
    InetSocketAddress *from = sender->getLocalAddress();
    InetSocketAddress *to = receiver->getLocalAddress();
    unsigned char message[] = {1, 2, 3, 4};
    unsigned char bytes[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    ByteBuffer source = ByteBuffer::wrap(message, 4);
    ByteBuffer destination = ByteBuffer::wrap(bytes, 8);
    source.position(1);

    // Action
    const int sent = sender->send(source, *to);
    InetSocketAddress *origin = receiver->receive(destination);

    // Assert
    EXPECT_EQ(3, sent);
    EXPECT_FALSE(source.hasRemaining());
    EXPECT_EQ(3, destination.position());
    EXPECT_EQ(2, bytes[0]);
    EXPECT_EQ(4, bytes[2]);
    EXPECT_EQ(0, bytes[3]);
    EXPECT_TRUE(origin->equals(*from));

    delete origin;
    delete to;
    delete from;
    delete receiver;
    delete sender;
}

TEST(DatagramChannelTest, theRestOfALongDatagramIsLost)
{
    // 1. Arrange
    DatagramChannel *channel = openLocal();
    InetSocketAddress *address = channel->getLocalAddress();
    unsigned char message[] = {1, 2, 3, 4};
    unsigned char bytes[2] = {0, 0};
    ByteBuffer source = ByteBuffer::wrap(message, 4);
    ByteBuffer destination = ByteBuffer::wrap(bytes, 2);

    // Action
    channel->send(source, *address);
    InetSocketAddress *first = channel->receive(destination);
    channel->configureBlocking(FALSE);
    destination.clear();
    InetSocketAddress *second = channel->receive(destination);

    // Assert
    EXPECT_TRUE(first != NULL);
    EXPECT_EQ(2, bytes[1]);
    EXPECT_TRUE(second == NULL);
    EXPECT_EQ(0, destination.position());

    delete second;
    delete first;
    delete address;
    delete channel;
}

TEST(DatagramChannelTest, theFirstOperationBindsTheChannel)
{
    // 1. Arrange
    DatagramChannel *channel = DatagramChannel::open();
    unsigned char bytes[2];
    ByteBuffer buffer = ByteBuffer::wrap(bytes, 2);

    // Assert
    EXPECT_TRUE(channel->isBlocking());
    EXPECT_TRUE(channel->getLocalAddress() == NULL);

    // Action
    channel->configureBlocking(FALSE);
    InetSocketAddress *sender = channel->receive(buffer);
    InetSocketAddress *local = channel->getLocalAddress();

    // Assert
    EXPECT_TRUE(sender == NULL);
    EXPECT_TRUE(local->getAddress().isAnyLocalAddress());
    EXPECT_GT(local->getPort(), 0);
    EXPECT_THROW(channel->bind(NULL), AlreadyBoundException);

    delete local;
    delete sender;
    delete channel;
}

TEST(DatagramChannelTest, aPortHasOneChannel)
{
    // 1. Arrange
    DatagramChannel *first = openLocal();
    DatagramChannel *second = DatagramChannel::open();
    InetSocketAddress *address = first->getLocalAddress();

    // Action / Assert
    EXPECT_THROW(second->bind(address), BindException);
    EXPECT_THROW(InetSocketAddress(65536), IllegalArgumentException);

    delete address;
    delete second;
    delete first;
}

TEST(DatagramChannelTest, broadcastNeedsItsOption)
{
    // 1. Arrange
    DatagramChannel *channel = openLocal();
    const InetSocketAddress everybody(InetAddress::getByName("255.255.255.255"), 9);
    unsigned char bytes[1] = {0};
    ByteBuffer source = ByteBuffer::wrap(bytes, 1);

    // Action / Assert
    EXPECT_THROW(channel->send(source, everybody), SocketException);
    EXPECT_EQ(1, source.remaining());
    channel->setOption(StandardSocketOptions::SO_BROADCAST_OPTION, TRUE);

    delete channel;
}

#ifndef VITRAL_WITHOUT_PTHREADS
// Waits for a datagram that never arrives, until the channel is closed
class DatagramChannelTestReceiver : public Runnable {
  private:
    DatagramChannel *channel;
    BOOLEAN ended;

  public:
    explicit DatagramChannelTestReceiver(DatagramChannel *c): channel(c), ended(FALSE) {}

    BOOLEAN
    hasEnded() const
    {
        return ended;
    }

    void
    run()
    {
        unsigned char bytes[1];
        ByteBuffer buffer = ByteBuffer::wrap(bytes, 1);
        try {
            delete channel->receive(buffer);
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const AsynchronousCloseException & ) {
            ended = TRUE;
        }
#endif
    }
};
#endif

/*
C++ port note: the operation that waits needs threads, so without POSIX threads
(VITRAL_WITHOUT_PTHREADS) only the closed channel is tested.
*/
TEST(DatagramChannelTest, closeEndsTheOperationThatWaits)
{
    // 1. Arrange
    DatagramChannel *channel = openLocal();
#ifndef VITRAL_WITHOUT_PTHREADS
    DatagramChannelTestReceiver receiver(channel);
    Thread thread(&receiver);
    thread.start();
    Thread::sleep(50);
#endif

    // Action
    channel->close();
#ifndef VITRAL_WITHOUT_PTHREADS
    thread.join();
#endif

    // Assert
#ifndef VITRAL_WITHOUT_PTHREADS
    EXPECT_TRUE(receiver.hasEnded());
#endif
    EXPECT_FALSE(channel->isOpen());
    EXPECT_THROW(channel->getLocalAddress(), ClosedChannelException);
    channel->close();

    delete channel;
}

VITRAL_TEST_MAIN()
