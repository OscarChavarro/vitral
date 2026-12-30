#ifndef __MCP_STDIO_SERVER__
#define __MCP_STDIO_SERVER__

#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/lang/Runnable.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/network/mcp/McpDispatcher.h"

/**
Server of the Model Context Protocol with its stdio transport: a message in
each line of a stream, for one client, usually over `java::System::in` and
`java::System::out`. The program must not write anything else in that output.

`run` serves until the input ends. A program without another main loop calls
it, with a dispatcher without queue: the tools run there. With a queue, it is
the task of a thread, and the main thread runs the tools.
*/
class McpStdioServer : public java::Runnable {
private:
    /// BORROW: dispatcher of the caller; must outlive this object; never deleted here.
    const McpDispatcher &dispatcher;
    /// BORROW: stream of the caller; must outlive this server; never deleted here.
    java::InputStream *inputRef;
    /// BORROW: stream of the caller; must outlive this server; never deleted here.
    java::OutputStream *outputRef;
    int maximumMessageSize;

    McpStdioServer(const McpStdioServer &);
    McpStdioServer &operator=(const McpStdioServer &);

    bool readLine(java::String &line, bool &isWrong);

public:
    static const int DEFAULT_MAXIMUM_MESSAGE_SIZE = 4 * 1024 * 1024;

    /**
    @param dispatcher must outlive this server
    */
    /// BORROW: `inputRef`, `outputRef`: must outlive this server; never deleted here.
    McpStdioServer(const McpDispatcher &dispatcher, java::InputStream *inputRef,
        java::OutputStream *outputRef);

    void setMaximumMessageSize(int bytes) { maximumMessageSize = bytes; }

    void run() override;
};

#endif
