#include <gtest/gtest.h>

#include <cstring>
#include <string>
#include <vector>

#include "java/io/ByteArrayInputStream.h"
#include "java/io/IOException.h"
#include "java/io/OutputStream.h"
#include "java/net/ServerSocket.h"
#include "java/net/Socket.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "vsdk/toolkit/gui/controllers/RecordingGuiViewer.h"
#include "vsdk/toolkit/io/SocketGuiViewerCommandReceiver.h"

/**
Exercises the thread that reads the commands of a viewer, from a stream and
from a socket of the loopback interface.
*/

namespace {

const long TIMEOUT_MILLISECONDS = 10000;

const char* const COMMANDS =
    "{\"command\":\"selectElement\",\"elementName\":\"md2.triangles.triangle[66]\",\"type\":\"int[][]\"}\n"
    "   \n"
    "this is not a command\n"
    "{\"command\":\"unselectAllElements\"}\n";

const unsigned char* bytesOf(const char* text)
{
    return reinterpret_cast<const unsigned char*>(text);
}

/// The viewer after applying the commands of the queue
std::vector<std::string> callsOf(GuiViewerCommandQueue& queue)
{
    RecordingGuiViewer viewer;

    queue.applyPending(&viewer);
    return viewer.getCalls();
}

std::vector<std::string> expectedCalls()
{
    return {"select md2.triangles.triangle[66] int[][]", "unselect"};
}

/// A stream that can not be read
class FailingInputStream : public java::InputStream {
public:
    int read() override { throw java::IOException("broken stream"); }
    int read(unsigned char*, int, int) override { throw java::IOException("broken stream"); }
    void close() override {}
};

} // namespace

TEST(SocketGuiViewerCommandReceiverTest, given_aStreamOfLines_when_received_then_theValidCommandsAreQueuedInOrder)
{
    // 1. Arrange
    GuiViewerCommandQueue queue;
    java::ByteArrayInputStream stream(bytesOf(COMMANDS), (int)std::strlen(COMMANDS));
    SocketGuiViewerCommandReceiver receiver(&queue, &stream);
    bool runningBefore = receiver.isRunning();

    // Action
    receiver.start();
    bool ended = receiver.awaitEnd(TIMEOUT_MILLISECONDS);
    receiver.close();
    receiver.close();

    // Assert
    EXPECT_FALSE(runningBefore);
    EXPECT_TRUE(ended);
    EXPECT_FALSE(receiver.isRunning());
    EXPECT_EQ(receiver.getReceivedCount(), 2);
    EXPECT_EQ(callsOf(queue), expectedCalls());
}

TEST(SocketGuiViewerCommandReceiverTest, given_aSocket_when_commandsAreSent_then_theyAreQueuedAndCloseStopsTheThread)
{
    // 1. Arrange
    java::net::ServerSocket server(0);
    ASSERT_TRUE(server.isBound());
    java::net::Socket client("127.0.0.1", server.getLocalPort());
    java::net::Socket* connection = server.accept();
    ASSERT_NE(connection, nullptr);
    GuiViewerCommandQueue queue;

    {
        SocketGuiViewerCommandReceiver receiver(&queue, connection);

        // Action
        receiver.start();
        client.getOutputStream()->write(bytesOf(COMMANDS), 0, (int)std::strlen(COMMANDS));
        client.getOutputStream()->flush();
        for ( int i = 0; i < 1000 && receiver.getReceivedCount() < 2; i++ ) {
            receiver.awaitEnd(10);
        }
        // The client is still connected: the thread waits for more
        bool endedWhileOpen = receiver.awaitEnd(1);
        receiver.close();

        // Assert
        EXPECT_FALSE(endedWhileOpen);
        EXPECT_FALSE(receiver.isRunning());
        EXPECT_EQ(receiver.getReceivedCount(), 2);
        EXPECT_EQ(callsOf(queue), expectedCalls());
    }
    client.close();
    delete connection;
}

TEST(SocketGuiViewerCommandReceiverTest, given_aStreamThatFails_when_closed_then_theFailureIsReported)
{
    // 1. Arrange
    GuiViewerCommandQueue queue;
    FailingInputStream stream;
    SocketGuiViewerCommandReceiver receiver(&queue, &stream);

    // Action
    receiver.start();
    bool ended = receiver.awaitEnd(TIMEOUT_MILLISECONDS);
    std::string message;
    try {
        receiver.close();
    }
    catch ( const java::IOException& e ) {
        message = e.getMessage().c_str();
    }

    // Assert
    EXPECT_TRUE(ended);
    EXPECT_EQ(message, "broken stream");
    EXPECT_EQ(receiver.getReceivedCount(), 0);
    EXPECT_TRUE(queue.isEmpty());
}

/// C++ only: the destructor closes the receiver, and does not throw
TEST(SocketGuiViewerCommandReceiverTest, given_aFailedReceiver_when_destroyed_then_theFailureIsNotThrown)
{
    // 1. Arrange
    GuiViewerCommandQueue queue;
    FailingInputStream stream;

    // Action / Assert
    EXPECT_NO_THROW({
        SocketGuiViewerCommandReceiver receiver(&queue, &stream);
        receiver.start();
        receiver.awaitEnd(TIMEOUT_MILLISECONDS);
    });
    EXPECT_TRUE(queue.isEmpty());
}
