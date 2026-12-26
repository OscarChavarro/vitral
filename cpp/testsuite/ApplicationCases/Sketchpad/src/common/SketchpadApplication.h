#ifndef __SKETCHPAD_APPLICATION__
#define __SKETCHPAD_APPLICATION__

#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadWorkspace.h"
#include "vsdk/toolkit/environment/sketchpad/shell/SketchpadShell.h"
#include "vsdk/toolkit/io/network/mcp/McpDispatcher.h"
#include "vsdk/toolkit/io/network/mcp/McpHttpServer.h"
#include "vsdk/toolkit/io/network/mcp/McpRequestQueue.h"
#include "vsdk/toolkit/io/network/mcp/McpToolRegistry.h"

class SketchpadApplicationOptions;

/**
What the variants of the application share: the workspace, the keys and the
panel, and the server for the agents. Each variant has its main loop and calls
`update` in it.
*/
class SketchpadApplication {
  private:
    SketchpadWorkspace workspace;
    SketchpadShell shell;
    // In this order: each one uses the previous ones
    McpToolRegistry registry;
    McpRequestQueue queue;
    McpDispatcher dispatcher;
    McpHttpServer server;
    double startTime;

    SketchpadApplication(const SketchpadApplication &);
    SketchpadApplication &operator=(const SketchpadApplication &);

  public:
    /**
    @param asynchronous true for a device that draws all the time: the hidden
    lines are made in other threads, and it does not wait for them
    */
    explicit SketchpadApplication(const SketchpadApplicationOptions &options, bool asynchronous = false);

    SketchpadWorkspace &getWorkspace() { return workspace; }
    SketchpadShell &getShell() { return shell; }
    McpRequestQueue &getQueue() { return queue; }
    const McpDispatcher &getDispatcher() const { return dispatcher; }

    /**
    Does what the options ask for: scene, demo and server.
    @return false, with the problem in standard error
    */
    bool start(const SketchpadApplicationOptions &options);
    /** Runs the calls of the agents and what depends on the time */
    void update();
    /** Milliseconds from the start */
    double getTime() const;
};

#endif
