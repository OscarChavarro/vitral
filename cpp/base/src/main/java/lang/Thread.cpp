#include <ctime>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/OutOfMemoryError.h"
#include "java/lang/Thread.h"

namespace java {

namespace {

/**
Startup data of a new thread: the thread waits until `started` is unlocked,
i.e. until `Thread::start` knows it, as its task may destroy the `Thread`.
*/
class ThreadStartup {
private:
    /// BORROW: target of the `Thread`, of its creator; must live until its `run` ends; never
    /// deleted here.
    Runnable *taskRef;
    pthread_mutex_t started;

public:
    /// BORROW (return): the attribute `taskRef`; never deleted by the caller.
    Runnable *getTaskRef() const { return taskRef; }
    /// BORROW: `value`: kept in attribute `taskRef`; never deleted here.
    void setTaskRef(Runnable *value) { taskRef = value; }
    /// BORROW (return): the attribute `started`; never deleted by the caller.
    pthread_mutex_t *getStarted() { return &started; }
};

/// OWN: `data`: the `ThreadStartup` made in `Thread::start`; deleted by the callee.
/// BORROW (return): always null.
void *
runThreadStartup(void *data)
{
    /// OWN: made in `Thread::start` for this thread; deleted in this function.
    ThreadStartup *startup = static_cast<ThreadStartup *>(data);
    pthread_mutex_lock(startup->getStarted());
    pthread_mutex_unlock(startup->getStarted());
    /// BORROW: `taskRef`; valid in this function; never deleted here.
    Runnable *taskRef = startup->getTaskRef();
    pthread_mutex_destroy(startup->getStarted());
    delete startup;
    if ( taskRef != nullptr ) {
        taskRef->run();
    }
    return nullptr;
}

}

Thread::Thread(Runnable *targetRef) : Thread(nullptr, targetRef, "Thread", 0)
{
}

Thread::Thread(ThreadGroup * /*group*/, Runnable *targetRef, const java::String &name, long long stackSize)
    : targetRef(targetRef), name(name), stackSize(stackSize), thread(), joinable(false)
{
}

Thread::~Thread()
{
    if ( joinable ) {
        pthread_detach(thread);
        joinable = false;
    }
}

void
Thread::setName(const java::String &name)
{
    this->name = name;
}

const java::String &
Thread::getName() const
{
    return name;
}

void
Thread::start()
{
    // The new thread waits until this object knows it: then its task may
    // destroy this object
    /// OWN: deleted in this function.
    ThreadStartup *startup = new ThreadStartup();
    startup->setTaskRef(targetRef);
    pthread_mutex_init(startup->getStarted(), nullptr);
    pthread_mutex_lock(startup->getStarted());
    pthread_attr_t attributes;
    pthread_attr_init(&attributes);
    if ( stackSize > 0 ) {
        // Ignored, as Java allows, when the system does not accept it
        pthread_attr_setstacksize(&attributes, static_cast<size_t>(stackSize));
    }
    pthread_t newThread;
    const int error = pthread_create(&newThread, &attributes, runThreadStartup, startup);
    pthread_attr_destroy(&attributes);
    if ( error != 0 ) {
        pthread_mutex_unlock(startup->getStarted());
        pthread_mutex_destroy(startup->getStarted());
        delete startup;
        throw OutOfMemoryError(
            "unable to create native thread: possibly out of memory or process/resource limits reached");
    }
    thread = newThread;
    joinable = true;
    pthread_mutex_unlock(startup->getStarted());
}

void
Thread::join()
{
    if ( joinable && !pthread_equal(thread, pthread_self()) ) {
        pthread_join(thread, nullptr);
        joinable = false;
    }
}

void
Thread::sleep(long long millis)
{
    if ( millis <= 0 ) {
        return;
    }
    sleep(millis, 0);
}

void
Thread::sleep(long long millis, int nanos)
{
    if ( millis < 0 ) {
        throw IllegalArgumentException("timeout value is negative");
    }
    if ( nanos < 0 || nanos > 999999 ) {
        throw IllegalArgumentException("nanosecond timeout value out of range");
    }
    struct timespec duration;
    duration.tv_sec = static_cast<time_t>(millis / 1000);
    duration.tv_nsec = static_cast<long>((millis % 1000) * 1000000 + nanos);
    while ( nanosleep(&duration, &duration) != 0 ) {
    }
}

}
