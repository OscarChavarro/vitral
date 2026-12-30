#ifndef __MCP_HTTP_CONNECTION__
#define __MCP_HTTP_CONNECTION__

#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/net/Socket.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/io/network/mcp/McpHttpEndpoint.h"
#include "vsdk/toolkit/io/network/mcp/McpHttpRequestReader.h"
#include "vsdk/toolkit/io/network/mcp/McpHttpResponse.h"

/**
A client connected to a `McpHttpServer`, with the thread that answers its
requests, one after the other.
*/
class McpHttpConnection : public java::Runnable {
private:
    /// BORROW: endpoint of the server; must outlive this connection; never deleted here.
    McpHttpEndpoint &endpoint;
    /// OWN: deleted in the destructor.
    java::net::Socket *socket;
    McpHttpRequestReader reader;
    java::Thread thread;
    // Protects `finished`, and the socket from an interruption while it closes
    java::ReentrantLock lock;
    bool finished;

    McpHttpConnection(const McpHttpConnection &);
    McpHttpConnection &operator=(const McpHttpConnection &);

    void serve();
    bool serveRequest();
    void write(const McpHttpResponse &response, bool isLast, bool withBody);

public:
    /**
    @param endpoint must outlive this connection
    @param idleTimeout, requestTimeout, maximumBodySize as in
    `McpHttpRequestReader`
    */
    /// OWN: `socket`: ownership passes to this connection; deleted in the destructor.
    McpHttpConnection(McpHttpEndpoint &endpoint, java::net::Socket *socket, int idleTimeout,
        int requestTimeout, int maximumBodySize);

    /// Waits for the end of the thread
    ~McpHttpConnection() override;

    void start();
    void run() override;

    /// @return true when the thread does not use the socket any more
    bool isFinished();

    /**
    The requests that did not come are not waited for; the answer to the
    current one can still be written.
    */
    void interruptInput();

    /**
    The answer that is being written is not waited for.
    */
    void interruptOutput();
};

#endif
