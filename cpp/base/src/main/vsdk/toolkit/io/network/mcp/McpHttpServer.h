#ifndef __MCP_HTTP_SERVER__
#define __MCP_HTTP_SERVER__

#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/net/ServerSocket.h"
#include "java/net/Socket.h"
#include "java/util/ArrayList.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/io/network/mcp/McpDispatcher.h"
#include "vsdk/toolkit/io/network/mcp/McpHttpConnection.h"
#include "vsdk/toolkit/io/network/mcp/McpHttpEndpoint.h"

/**
Server of the Model Context Protocol with its Streamable HTTP transport, at
`http://127.0.0.1:<port>/mcp`. It listens only on the loopback address, has a
thread for each client, and writes no log.

Any program of this computer can connect, also of another user of it: there
is no authentication.

The dispatcher should have a queue, so that the tools run in the main thread
(`McpRequestQueue::processPending`); without one they run in the threads of
the clients, several at the same time. The methods of this class are for the
main thread.
*/
class McpHttpServer : public java::Runnable {
private:
    /// BORROW: dispatcher of the caller; must outlive this object; never deleted here.
    const McpDispatcher &dispatcher;
    McpHttpEndpoint endpoint;
    /// OWN: made in `start`, deleted in `stop`.
    java::net::ServerSocket *listener;
    /// OWN: made in `start`, deleted in `stop`.
    java::Thread *thread;
    /// OWN: the elements are deleted in `stop` and, when they end, in `deleteFinished`. Only the
    /// thread of the server uses it while it runs.
    java::ArrayList<McpHttpConnection *> connections;
    java::ReentrantLock lock;
    // Protected by the lock
    bool stopping;
    int idleTimeout;
    int requestTimeout;
    int maximumBodySize;
    int maximumConnections;

    McpHttpServer(const McpHttpServer &);
    McpHttpServer &operator=(const McpHttpServer &);

    bool isStopping();
    void setStopping(bool value);
    /// OWN: `socket`: ownership passes to a connection, or it is deleted when there are too many.
    void accept(java::net::Socket *socket);
    void deleteFinished();
    void waitForConnections(int milliseconds);

public:
    static const int DEFAULT_IDLE_TIMEOUT = 60000;
    static const int DEFAULT_REQUEST_TIMEOUT = 30000;
    static const int DEFAULT_MAXIMUM_BODY_SIZE = 4 * 1024 * 1024;
    static const int DEFAULT_MAXIMUM_CONNECTIONS = 32;

    /**
    @param dispatcher must outlive this server, as its queue
    */
    explicit McpHttpServer(const McpDispatcher &dispatcher);

    /// Stops the server
    ~McpHttpServer() override;

    // The limits are changed before `start`

    /// @param milliseconds how long a client can be connected without requests
    void setIdleTimeout(int milliseconds) { idleTimeout = milliseconds; }

    /// @param milliseconds longest time for a request to arrive
    void setRequestTimeout(int milliseconds) { requestTimeout = milliseconds; }

    void setMaximumBodySize(int bytes) { maximumBodySize = bytes; }
    void setMaximumConnections(int count) { maximumConnections = count; }

    /**
    Starts to listen, in other threads.
    @param port the port, or 0 for a free one chosen by the system
    @return false if the port can not be used, or the server was started
    */
    bool start(int port);

    /// @return the port, or -1 if the server is stopped
    int getPort() const;

    bool isRunning() const { return listener != nullptr; }

    /**
    Ends the connections and waits for their threads. The calls that wait in
    the queue of the dispatcher are answered with an error: the queue is
    closed, and `start` opens it. A tool may call it.
    */
    void stop();

    /// The task of the thread that accepts the clients
    void run() override;
};

#endif
