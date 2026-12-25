#ifndef __SOCKET_GUI_VIEWER_COMMAND_RECEIVER__
#define __SOCKET_GUI_VIEWER_COMMAND_RECEIVER__

#include "java/io/BufferedReader.h"
#include "java/io/InputStream.h"
#include "java/io/InputStreamReader.h"
#include "java/lang/Runnable.h"
#include "java/lang/String.h"
#include "java/lang/Thread.h"
#include "java/net/Socket.h"
#include "java/util/concurrent/atomic/AtomicLong.h"

class GuiViewerCommandQueue;

/**
The reverse of Java's `SocketPersistenceEventReporter`: a thread that reads
`GuiViewerCommand` lines (NDJSON) from a TCP socket, or any input stream, and
pushes their commands into a `GuiViewerCommandQueue`, which the thread that
draws the viewer applies. Malformed lines are skipped (see
`GuiViewerCommand::fromJson`).

The thread ends when the stream ends. `close()` closes the stream (and the
socket, when the receiver was built with one) and waits for the thread.

C++ port of Java's `vsdk.toolkit.io.SocketGuiViewerCommandReceiver`. C++
port notes: the queue, the socket and the stream are not owned (they are
closed, not deleted); with a socket, `close()` closes only the socket, which
closes its stream (closing both would close its descriptor twice); and
`awaitEnd` waits in steps of 10 milliseconds, as `java::Thread` has no
timed `join`.
*/
class SocketGuiViewerCommandReceiver {
private:
    /// BORROW: queue of the caller; must outlive this receiver; never deleted here.
    GuiViewerCommandQueue* targetRef;
    java::InputStreamReader reader;
    java::BufferedReader input;
    /// BORROW: socket of the caller, or null; must outlive this receiver, which closes it but never
    /// deletes it.
    java::net::Socket* socketRef;
    java::Runnable task;
    java::Thread thread;
    java::AtomicLong stopping;
    java::AtomicLong running;
    java::AtomicLong started;
    java::AtomicLong closed;
    java::AtomicLong receivedCount;
    java::String failure;
    bool hasFailure;

    void run();

    SocketGuiViewerCommandReceiver(const SocketGuiViewerCommandReceiver& other);
    SocketGuiViewerCommandReceiver& operator=(
        const SocketGuiViewerCommandReceiver& other);

public:
    /// BORROW: `targetRef`: queue of the caller; must outlive this receiver; never deleted here.
    /// BORROW: `socketRef`: socket of the caller; must outlive this receiver, which closes it but
    /// never deletes it.
    SocketGuiViewerCommandReceiver(GuiViewerCommandQueue* targetRef,
                                   java::net::Socket* socketRef);

    /// Reads from a stream, which `close()` closes
    /// BORROW: `targetRef`: queue of the caller; must outlive this receiver; never deleted here.
    /// BORROW: `inputRef`: valid during the call; never deleted here.
    SocketGuiViewerCommandReceiver(GuiViewerCommandQueue* targetRef,
                                   java::InputStream* inputRef);

    /// Closes the receiver, if it was not closed
    ~SocketGuiViewerCommandReceiver();

    /// Starts the thread that reads the commands
    void start();

    /// The commands pushed into the queue so far
    long getReceivedCount() const;

    /// Whether the thread still reads: false once the stream ended
    bool isRunning() const;

    /**
    Waits until the stream ends, up to the timeout.
    @return true when it ended
    */
    bool awaitEnd(long timeoutMilliseconds);

    /**
    Closes the stream, which stops the thread, and the socket.
    @throws java::IOException when the commands could not be read before the
    close
    */
    void close();
};

#endif
