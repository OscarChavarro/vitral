#ifndef __MCP_HTTP_REQUEST_READER__
#define __MCP_HTTP_REQUEST_READER__

#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "java/net/Socket.h"
#include "vsdk/toolkit/io/network/mcp/McpHttpRequest.h"

/**
Reads the requests of HTTP/1.1 of a connection, one after the other, with
limits of size and time. It reads the head and the body in two steps, so that
a request can be refused before its body comes.
*/
class McpHttpRequestReader {
public:
    /// The request (or its part) was read
    static const int READ = 200;
    /// The client closed the connection, or said nothing in the idle time
    static const int END = 0;

private:
    static const int BUFFER_SIZE = 4096;
    static const int MAXIMUM_HEAD_SIZE = 16384;
    static const int MAXIMUM_HEADERS = 100;

    /// BORROW: socket of the connection that has this reader as a member; must outlive it; never
    /// deleted here.
    java::net::Socket &socket;
    int idleTimeout;
    int requestTimeout;
    int maximumBodySize;
    unsigned char buffer[BUFFER_SIZE];
    int position;
    int limit;
    // Time when the wait for the current request ends
    long long deadline;
    int headSize;

    McpHttpRequestReader(const McpHttpRequestReader &);
    McpHttpRequestReader &operator=(const McpHttpRequestReader &);

    int nextByte();
    int readLine(java::String &line);
    int readHeader(const java::String &line, McpHttpRequest &request);
    int readRequestLine(const java::String &line, McpHttpRequest &request);
    int readBytes(java::StringBuilder &out, int count);
    int readChunks(java::StringBuilder &out);

    static bool isToken(const java::String &text);
    static int parseLength(const java::String &text, int base);

public:
    /**
    @param socket the connection; must outlive this reader
    @param idleTimeout milliseconds to wait for the start of a request
    @param requestTimeout milliseconds from its start to its end
    @param maximumBodySize in bytes
    */
    McpHttpRequestReader(java::net::Socket &socket, int idleTimeout, int requestTimeout,
        int maximumBodySize);

    /**
    Reads the request line and the headers.
    @return READ, END, or the status of HTTP for a wrong request: after it
    the connection can not be used for more requests
    */
    int readHead(McpHttpRequest &request);

    /**
    Reads the body of the request of the last `readHead`.
    */
    int readBody(McpHttpRequest &request);

    /**
    Discards what the client is still sending, for a limited time, so that it
    can read the answer to a refused request before the connection ends.
    */
    void drain();
};

#endif
