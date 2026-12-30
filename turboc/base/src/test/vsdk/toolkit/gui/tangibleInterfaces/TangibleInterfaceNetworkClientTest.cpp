#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <pthread.h>
#include <unistd.h>
#include <string.h>

#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/net/ServerSocket.h"
#include "java/net/Socket.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/function/Consumer.h"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceListener.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceNetworkClient.h"

/**
Turbo C++ port of `java/base/src/test/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceNetworkClientTest.java`.
The client against a websocket server of the test, on the loopback
interface, that sends the frames given and then reads the first frame of the
client: the server tells the opcode of that frame (8 for a close one), or -1
when the client ends the connection without sending one. The client sends a
fixed key, which the server answers with the accept value of RFC 6455's
example. The events are waited for by polling, as the C++ abstraction layer
has no blocking queue, and the callback of the connection is an object.
Without threads (VITRAL_WITHOUT_PTHREADS) the client does not start, and the
tests are skipped.
*/

static const int TIMEOUT_MS = 10000;

/// Waits up to the timeout for the flag to be set
static BOOLEAN waitFor(const volatile BOOLEAN* flag)
{
    int waited;
    for ( waited = 0; !*flag && waited < TIMEOUT_MS; waited += 10 ) {
        usleep(10 * 1000);
    }
    return *flag;
}

class WebSocketServer {
public:
    explicit WebSocketServer(const ArrayList<String>& frames)
        : frames(frames), server(0), opcode(-2), finished(FALSE)
    {
        pthread_create(&thread, 0, serve, this);
    }

    ~WebSocketServer()
    {
        pthread_join(thread, 0);
    }

    String url() const
    {
        return String("ws://127.0.0.1:") + String::valueOf((long)server.getLocalPort()) +
            "/v1/values";
    }

    /// @return the opcode of the first frame of the client, or -1
    int clientOpcode() const
    {
        waitFor(&finished);
        return opcode;
    }

private:
    ArrayList<String> frames;
    ServerSocket server;
    int opcode;
    volatile BOOLEAN finished;
    pthread_t thread;

    static void* serve(void* argument)
    {
        WebSocketServer* self = (WebSocketServer*)(argument);
        Socket* connection = self->server.accept();
        if ( connection != 0 ) {
            InputStream* input = connection->getInputStream();
            OutputStream* output = connection->getOutputStream();
            char request[4096];
            int length = 0;
            int c;
            while ( length < 4095 && (c = input->read()) >= 0 ) {
                request[length++] = (char)(c);
                if ( length >= 4 && memcmp(request + length - 4, "\r\n\r\n", 4) == 0 ) {
                    break;
                }
            }
            String response = "HTTP/1.1 101 Switching Protocols\r\n"
                "Upgrade: websocket\r\nConnection: Upgrade\r\n"
                "Sec-WebSocket-Accept: s3pPLMBiTxaQ9kYGzzhZRbK+xOo=\r\n\r\n";
            output->write((const unsigned char*)(response.c_str()), 0,
                          response.length());
            long i;
    for ( i = 0; i < self->frames.size(); i++ ) {
                const String& frame = self->frames.get(i);
                output->write((const unsigned char*)(frame.c_str()), 0,
                              frame.length());
            }
            output->flush();
            int first = input->read();
            self->opcode = first < 0 ? -1 : (first & 0x0F);
            connection->close();
            delete connection;
        }
        self->finished = TRUE;
        return 0;
    }
};

// Only the tests that run with POSIX threads send frames
#ifndef VITRAL_WITHOUT_PTHREADS
/// A frame of the server (not masked) of less than 126 bytes
static String frame(BOOLEAN last, int opcode, const String& text)
{
    char header[3] = {(char)((last ? 0x80 : 0) | opcode),
                      (char)(text.length()), 0};
    return String(header) + text;
}

static String pose(const char* label, const char* position, const char* quaternion)
{
    return String("{\"label\":\"") + label + "\",\"position\":[" + position +
        "],\"quaternion\":[" + quaternion + "]}";
}
#endif

class EventList : public TangibleInterfaceListener {
public:
    EventList() { pthread_mutex_init(&mutex, 0); }
    ~EventList() { pthread_mutex_destroy(&mutex); }

    void tangibleInterfaceEventReceived(const TangibleInterfaceEvent& event)
    {
        pthread_mutex_lock(&mutex);
        events.add(event);
        pthread_mutex_unlock(&mutex);
    }

    /// Waits up to the timeout for the event `index`
    BOOLEAN waitFor(long index)
    {
        int waited;
    for ( waited = 0; waited < TIMEOUT_MS; waited += 10 ) {
            if ( size() > index ) {
                return TRUE;
            }
            usleep(10 * 1000);
        }
        return FALSE;
    }

    long size()
    {
        pthread_mutex_lock(&mutex);
        long count = events.size();
        pthread_mutex_unlock(&mutex);
        return count;
    }

    TangibleInterfaceEvent get(long index)
    {
        pthread_mutex_lock(&mutex);
        TangibleInterfaceEvent event = events.get(index);
        pthread_mutex_unlock(&mutex);
        return event;
    }

private:
    ArrayList<TangibleInterfaceEvent> events;
    pthread_mutex_t mutex;
};

class Connection : public Consumer<BOOLEAN> {
public:
    volatile BOOLEAN reported;
    volatile BOOLEAN connected;

    Connection() : reported(FALSE), connected(FALSE) {}

    void accept(BOOLEAN value)
    {
        connected = value;
        reported = TRUE;
    }
};


TEST(TangibleInterfaceNetworkClientTest, given_serverStreamingPoses_when_listening_then_notifiesAnEventByMarkerGroup)
{
#ifndef VITRAL_WITHOUT_PTHREADS
    // 1. Arrange
    // A message in two frames, with a group without position and one with a
    // missing coordinate, that are skipped
    String message = String("[") + pose("one", "1,2,3", "1,0,0,0") + "," +
        "{\"label\":\"none\"}," + pose("short", "1,2", "1,0,0,0") + "," +
        pose("two", "4, 5, 6", "0,0,1,0") + "]";
    int half = message.length() / 2;
    ArrayList<String> frames;
    frames.add(frame(FALSE, 1, message.substring(0, half)));
    frames.add(frame(TRUE, 0, message.substring(half)));
    frames.add(frame(TRUE, 1, String("[") + pose("three", "7,8,9", "1,0,0,0") + "]"));
    WebSocketServer server(frames);
    EventList events;
    EventList removed;
    Connection connection;
    TangibleInterfaceNetworkClient client(server.url());
    client.addListener(&events);
    client.addListener(0);
    client.addListener(&removed);
    client.removeListener(&removed);

    // Action
    client.run(&connection);
    BOOLEAN received = events.waitFor(2);
    // The events may arrive before the connection is reported
    BOOLEAN reported = waitFor(&connection.reported);
    client.disconnect();

    // Assert
    ASSERT_TRUE(received);
    ASSERT_TRUE(reported);
    EXPECT_TRUE(connection.connected);
    TangibleInterfaceEvent one = events.get(0);
    TangibleInterfaceEvent two = events.get(1);
    TangibleInterfaceEvent three = events.get(2);
    EXPECT_STREQ(one.getId().c_str(), "one");
    EXPECT_TRUE(one.getPosition() == Vector3Dd(1, 2, 3));
    EXPECT_STREQ(two.getId().c_str(), "two");
    EXPECT_TRUE(two.getPosition() == Vector3Dd(4, 5, 6));
    // The quaternions are given as [w, x, y, z]
    EXPECT_TRUE(two.getRotation().direction() == Vector3Dd(0, 1, 0));
    EXPECT_EQ(two.getRotation().magnitude(), 0.0);
    EXPECT_STREQ(three.getId().c_str(), "three");
    EXPECT_EQ(server.clientOpcode(), 8);
    EXPECT_EQ(events.size(), 3);
    EXPECT_EQ(removed.size(), 0);
#else
    GTEST_SKIP();
#endif
}

TEST(TangibleInterfaceNetworkClientTest, given_poseWithAnInvalidNumber_when_listening_then_theStreamEnds)
{
#ifndef VITRAL_WITHOUT_PTHREADS
    // 1. Arrange
    ArrayList<String> frames;
    frames.add(frame(TRUE, 1, String("[") + pose("bad", "1,x,3", "1,0,0,0") + "]"));
    frames.add(frame(TRUE, 1, String("[") + pose("good", "1,2,3", "1,0,0,0") + "]"));
    WebSocketServer server(frames);
    EventList events;
    TangibleInterfaceNetworkClient client(server.url());
    client.addListener(&events);

    // Action
    client.run();
    int opcode = server.clientOpcode();

    // Assert
    EXPECT_EQ(opcode, -1);
    EXPECT_EQ(events.size(), 0);
#else
    GTEST_SKIP();
#endif
}

TEST(TangibleInterfaceNetworkClientTest, given_serverThatIsNotRunning_when_connecting_then_reportsTheFailure)
{
#ifndef VITRAL_WITHOUT_PTHREADS
    // 1. Arrange
    int port;
    {
        ServerSocket probe(0);
        port = probe.getLocalPort();
    }
    TangibleInterfaceNetworkClient client(String("ws://127.0.0.1:") +
        String::valueOf((long)port) + "/v1/values");
    Connection connection;
    connection.connected = TRUE;

    // Action
    client.run(&connection);
    BOOLEAN reported = waitFor(&connection.reported);
    client.disconnect();

    // Assert
    ASSERT_TRUE(reported);
    EXPECT_FALSE(connection.connected);
#else
    GTEST_SKIP();
#endif
}

VITRAL_TEST_MAIN()
