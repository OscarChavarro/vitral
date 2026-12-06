#include <atomic>
#include <functional>
#include <thread>
#include <gtest/gtest.h>
#include <X11/Intrinsic.h>
#include "java/lang/Exception.h"
#include "vsdk/toolkit/gui/XtEventQueue.h"

namespace {
class Task : public java::Runnable {
public:
    std::function<void()> action;
    std::atomic<int>* destroyed;
    Task(std::function<void()> action, std::atomic<int>* destroyed = nullptr)
        : action(action), destroyed(destroyed) {}
    ~Task() override { if (destroyed) ++*destroyed; }
    void run() override { action(); }
};
}

TEST(XtEventQueueTest, DispatchesImmediateDeferredDelayedAndCrossThreadTasks)
{
    EXPECT_FALSE(XtEventQueue::isDispatchThread());
    XtToolkitInitialize();
    XtAppContext context = XtCreateApplicationContext();
    ASSERT_TRUE(XtEventQueue::install(context));
    EXPECT_TRUE(XtEventQueue::isDispatchThread());
    int immediate = 0;
    Task synchronous([&] { ++immediate; });
    XtEventQueue::invokeAndWait(&synchronous);
    EXPECT_EQ(1, immediate);
    Task failing([] { throw java::Exception("expected test exception"); });
    XtEventQueue::invokeAndWait(&failing);

    std::atomic<int> destroyed(0), dispatched(0);
    std::atomic<bool> workerDone(false);
    bool onDispatchThread = true;
    XtEventQueue::invokeLater(new Task([&] {
        onDispatchThread &= XtEventQueue::isDispatchThread();
        ++dispatched;
    }, &destroyed));
    XtEventQueue::invokeLater(new Task([&] { ++dispatched; }, &destroyed), 1);
    std::thread worker([&] {
        Task crossThread([&] {
            onDispatchThread &= XtEventQueue::isDispatchThread();
            ++dispatched;
        });
        XtEventQueue::invokeAndWait(&crossThread);
        workerDone = true;
    });
    bool timedOut = false;
    XtIntervalId deadline = XtAppAddTimeOut(context, 5000,
        [](XtPointer data, XtIntervalId*) { *static_cast<bool*>(data) = true; }, &timedOut);
    while (!timedOut && (dispatched < 3 || !workerDone)) {
        if (XtAppPending(context)) XtAppProcessEvent(context, XtIMAll);
        else std::this_thread::yield();
    }
    // A deadlocked queue must fail the test, not block indefinitely in join.
    if (timedOut) {
        ADD_FAILURE() << "Xt task dispatch timed out";
        std::terminate();
    }
    XtRemoveTimeOut(deadline);
    worker.join();
    EXPECT_EQ(3, dispatched.load());
    EXPECT_EQ(2, destroyed.load()); // invokeAndWait never takes ownership.
    EXPECT_TRUE(onDispatchThread);
    XtDestroyApplicationContext(context);
}
