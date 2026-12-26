#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/network/mcp/McpRequestQueue.h"

using jackson::databind::JsonNode;

const long McpRequestQueue::DEFAULT_TIMEOUT;
const long McpRequestQueue::DEFAULT_MAXIMUM_WAITING;

namespace {

const long long NANOS_PER_MILLISECOND = 1000000LL;

// A wait is made of short ones, so a change of the clock of the system can
// not make it much longer
const long long LONGEST_WAIT = 1000 * NANOS_PER_MILLISECOND;

const char *const CLOSED_MESSAGE = "The application is closing its server; the tool was not executed";

long long shortest(long long a, long long b)
{
    return a < b ? a : b;
}

}

McpRequestQueue::McpRequestQueue(long timeoutMilliseconds, long maximumWaiting)
    : changed(nullptr), runningRef(nullptr), wakeUpRef(nullptr),
      timeoutMilliseconds(timeoutMilliseconds), maximumWaiting(maximumWaiting), isOpen(true)
{
    changed = lock.newCondition();
}

McpRequestQueue::~McpRequestQueue()
{
    delete changed;
}

void
McpRequestQueue::setWakeUp(java::Runnable *taskRef)
{
    wakeUpRef = taskRef;
}

McpToolResult
McpRequestQueue::call(McpTool *toolRef, const JsonNode &arguments)
{
    /// OWN: deleted by `waitForResult`, or in this function when it is not put.
    McpPendingCall *call = new McpPendingCall(toolRef, arguments);
    lock.lock();
    const bool wasOpen = isOpen;
    const bool isAccepted = wasOpen && waiting.size() < maximumWaiting;
    if ( isAccepted ) {
        waiting.add(call);
        changed->signalAll();
    }
    lock.unlock();
    if ( !isAccepted ) {
        delete call;
        return McpToolResult::error(wasOpen ?
            "Too many calls are waiting; the tool was not executed" : CLOSED_MESSAGE);
    }
    if ( wakeUpRef != nullptr ) {
        wakeUpRef->run();
    }
    return waitForResult(call);
}

McpToolResult
McpRequestQueue::waitForResult(McpPendingCall *call)
{
    const long long deadline = java::System::nanoTime() + timeoutMilliseconds * NANOS_PER_MILLISECOND;
    lock.lock();
    long long left = deadline - java::System::nanoTime();
    while ( isOpen && left > 0 && call->getState() != McpPendingCall::FINISHED ) {
        changed->awaitNanos(shortest(left, LONGEST_WAIT));
        left = deadline - java::System::nanoTime();
    }
    McpToolResult result;
    const McpPendingCall::State state = call->getState();
    if ( state == McpPendingCall::FINISHED ) {
        result = call->getResult();
    }
    else if ( state == McpPendingCall::WAITING ) {
        waiting.remove(waiting.indexOf(call));
        result = McpToolResult::error(isOpen ?
            "The application is busy: the time to wait ended and the tool was not executed" :
            CLOSED_MESSAGE);
    }
    else {
        call->setState(McpPendingCall::ABANDONED);
        result = McpToolResult::error("The tool started but it did not end in time: its result is "
            "not known, check the state of the application");
    }
    lock.unlock();
    if ( state != McpPendingCall::RUNNING ) {
        delete call;
    }
    return result;
}

int
McpRequestQueue::processPending()
{
    lock.lock();
    long left = runningRef == nullptr ? waiting.size() : 0;
    int count = 0;
    while ( left > 0 && !waiting.isEmpty() ) {
        /// BORROW: owned by the thread that waits for it, or by this function when abandoned.
        McpPendingCall *callRef = waiting.remove(0L);
        callRef->setState(McpPendingCall::RUNNING);
        runningRef = callRef;
        lock.unlock();
        callRef->run();
        lock.lock();
        runningRef = nullptr;
        if ( callRef->getState() == McpPendingCall::ABANDONED ) {
            delete callRef;
        }
        else {
            callRef->setState(McpPendingCall::FINISHED);
            changed->signalAll();
        }
        count++;
        left--;
    }
    lock.unlock();
    return count;
}

bool
McpRequestQueue::waitForPending(long milliseconds)
{
    const long long deadline = java::System::nanoTime() + milliseconds * NANOS_PER_MILLISECOND;
    lock.lock();
    long long left = deadline - java::System::nanoTime();
    while ( isOpen && waiting.isEmpty() && left > 0 ) {
        changed->awaitNanos(shortest(left, LONGEST_WAIT));
        left = deadline - java::System::nanoTime();
    }
    const bool isPending = isOpen && !waiting.isEmpty();
    lock.unlock();
    return isPending;
}

void
McpRequestQueue::close()
{
    lock.lock();
    isOpen = false;
    changed->signalAll();
    lock.unlock();
}

void
McpRequestQueue::open()
{
    lock.lock();
    isOpen = true;
    lock.unlock();
}
