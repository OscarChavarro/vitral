#include "java/lang/System.h"

#include "headless/StdioServerTask.h"

StdioServerTask::StdioServerTask(const McpDispatcher &dispatcher)
    : server(dispatcher, &java::System::in, &java::System::out), finished(false)
{
}

void
StdioServerTask::run()
{
    server.run();
    finished.set(true);
}
