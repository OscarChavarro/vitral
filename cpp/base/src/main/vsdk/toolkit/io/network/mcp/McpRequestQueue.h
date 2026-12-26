#ifndef __MCP_REQUEST_QUEUE__
#define __MCP_REQUEST_QUEUE__

#include "java/lang/Runnable.h"
#include "java/util/ArrayList.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "jackson/databind/JsonNode.h"
#include "vsdk/toolkit/io/network/mcp/McpPendingCall.h"
#include "vsdk/toolkit/io/network/mcp/McpTool.h"
#include "vsdk/toolkit/io/network/mcp/McpToolResult.h"

/**
The way from the threads of the network to the main thread of the
application: a network thread puts a call and waits, and the main loop runs
it in `processPending`, between the commands of the user. So the tools need
no locks.

A call that waits too long is answered with an error that says if it was
executed or not, and a call that did not start is never executed later.
*/
class McpRequestQueue {
private:
    java::ReentrantLock lock;
    /// OWN: deleted in the destructor.
    java::Condition *changed;
    /// OWN: each call is deleted by the thread that waits for it, in `call`, or by
    /// `processPending` when it is abandoned.
    java::ArrayList<McpPendingCall *> waiting;
    /// BORROW: call that runs, or null; also valid in `processPending`; never deleted through it.
    McpPendingCall *runningRef;
    /// BORROW: task of the application; must outlive this queue; never deleted here.
    java::Runnable *wakeUpRef;
    long timeoutMilliseconds;
    long maximumWaiting;
    bool isOpen;

    McpRequestQueue(const McpRequestQueue &);
    McpRequestQueue &operator=(const McpRequestQueue &);

    /// OWN: `call`: deleted here, or by `processPending` if it is abandoned.
    McpToolResult waitForResult(McpPendingCall *call);

public:
    static const long DEFAULT_TIMEOUT = 60000;
    static const long DEFAULT_MAXIMUM_WAITING = 64;

    /**
    @param timeoutMilliseconds longest time from a call to its result
    @param maximumWaiting calls that can wait; one more is answered with an
    error
    */
    explicit McpRequestQueue(long timeoutMilliseconds = DEFAULT_TIMEOUT,
        long maximumWaiting = DEFAULT_MAXIMUM_WAITING);

    /**
    No other thread may be using the queue: the servers are stopped before.
    */
    ~McpRequestQueue();

    /**
    Sets a task that runs, in a network thread, after each call is put: it
    wakes up a main loop that waits for events (for example, it writes a byte
    in a pipe that the loop watches). It is set before the servers start.
    */
    /// BORROW: `taskRef`: must outlive this queue; null for no task; never deleted here.
    void setWakeUp(java::Runnable *taskRef);

    /**
    Puts a call and waits for its result. For any thread but the main one.
    */
    /// BORROW: `toolRef`: tool of the registry; must outlive this queue; never deleted here.
    McpToolResult call(McpTool *toolRef, const jackson::databind::JsonNode &arguments);

    /**
    Runs, in this thread, the calls that are waiting now. The ones that
    arrive meanwhile are left for the next time. Inside a tool (which may run
    an event loop, for a dialog) it does nothing.
    @return the number of calls that ran
    */
    int processPending();

    /**
    Waits until there is a call to process, for a program without another
    main loop.
    @return false if the time ended, or the queue is closed
    */
    bool waitForPending(long milliseconds);

    /**
    Answers all the calls that wait with an error, and the new ones too.
    */
    void close();

    /**
    Accepts calls again after `close`. A new queue is open.
    */
    void open();
};

#endif
