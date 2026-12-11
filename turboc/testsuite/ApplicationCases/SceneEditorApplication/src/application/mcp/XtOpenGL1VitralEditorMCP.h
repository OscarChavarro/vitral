#ifndef __XT_OPNGL1_VTRL_EDTR_MCP__
#define __XT_OPNGL1_VTRL_EDTR_MCP__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"

class XtOpenGL1SceneEditorApplication;

/**
Automation service of the editor (MCP-like JSON-RPC over TCP, see `MCP.md`
of the Java application): listens on a local TCP port and serves each
connection in its own thread with an `XtOpenGL1VitralEditorMCPProtocol`.
*/
class XtOpenGL1VitralEditorMCP : public Runnable {
private:
    XtOpenGL1SceneEditorApplication* parent;
    const int tcpPort;
    Thread networkThread;

public:
    /**
    Starts listening in its own thread, which lives as long as the process.
    @param parent application to serve (referenced)
    @param tcpPort the local TCP port to listen on
    (`--automation-port` of `SceneEditorOptions`)
    */
    XtOpenGL1VitralEditorMCP(XtOpenGL1SceneEditorApplication* parent, int tcpPort);

    virtual void run();
};

#endif
