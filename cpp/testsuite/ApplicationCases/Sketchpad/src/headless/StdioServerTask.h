#ifndef __STDIO_SERVER_TASK__
#define __STDIO_SERVER_TASK__

#include "java/lang/Runnable.h"
#include "java/util/concurrent/atomic/AtomicBoolean.h"
#include "vsdk/toolkit/io/network/mcp/McpStdioServer.h"

/**
The thread that reads the messages of the agent: tells when the input ends.
*/
class StdioServerTask : public java::Runnable {
  private:
    McpStdioServer server;
    java::AtomicBoolean finished;

  public:
    explicit StdioServerTask(const McpDispatcher &dispatcher);
    void run() override;
    bool isFinished() const { return finished.get(); }
};

#endif
