#include <stddef.h>
#include <time.h>
#ifdef __TURBOC__
#include <dos.h>
#endif

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/OutOfMemoryError.h"
#include "java/lang/Thread.h"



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
static void *
runThreadStartup(void *data)
{
    /// OWN: made in `Thread::start` for this thread; deleted in this function.
    ThreadStartup *startup = (ThreadStartup *)data;
    pthread_mutex_lock(startup->getStarted());
    pthread_mutex_unlock(startup->getStarted());
    /// BORROW: `taskRef`; valid in this function; never deleted here.
    Runnable *taskRef = startup->getTaskRef();
    pthread_mutex_destroy(startup->getStarted());
    delete startup;
    if ( taskRef != NULL ) {
        taskRef->run();
    }
    return NULL;
}


// `thread` is only read once `joinable` is set (gcc 2.7.2 rejects the
// `thread()` initializer of a scalar pthread_t)
Thread::Thread(Runnable *targetRef) :
    targetRef(targetRef), name("Thread"), stackSize(0), joinable(FALSE)
{
}

Thread::Thread(ThreadGroup * /*group*/, Runnable *targetRef, const String &name, long long stackSize) :
    targetRef(targetRef), name(name), stackSize(stackSize), joinable(FALSE)
{
}

Thread::~Thread()
{
    if ( joinable ) {
        pthread_detach(thread);
        joinable = FALSE;
    }
}

void
Thread::setName(const String &name)
{
    this->name = name;
}

const String &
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
    pthread_mutex_init(startup->getStarted(), NULL);
    pthread_mutex_lock(startup->getStarted());
    pthread_attr_t attributes;
    pthread_attr_init(&attributes);
    if ( stackSize > 0 ) {
        // Ignored, as Java allows, when the system does not accept it
        pthread_attr_setstacksize(&attributes, (size_t)stackSize);
    }
    pthread_t newThread;
    const int error = pthread_create(&newThread, &attributes, runThreadStartup, startup);
    pthread_attr_destroy(&attributes);
    if ( error != 0 ) {
        pthread_mutex_unlock(startup->getStarted());
        pthread_mutex_destroy(startup->getStarted());
        delete startup;
#ifndef VITRAL_WITHOUT_PTHREADS
        throw OutOfMemoryError(
            "unable to create native thread: possibly out of memory or process/resource limits reached");
#else
        return;
#endif
    }
    thread = newThread;
    joinable = TRUE;
    pthread_mutex_unlock(startup->getStarted());
}

void
Thread::join()
{
    if ( joinable && !pthread_equal(thread, pthread_self()) ) {
        pthread_join(thread, NULL);
        joinable = FALSE;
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
Thread::sleep(long long millis, long nanos)
{
    if ( millis < 0 ) {
        throw IllegalArgumentException("timeout value is negative");
    }
    if ( nanos < 0 || nanos > 999999L ) {
        throw IllegalArgumentException("nanosecond timeout value out of range");
    }
#ifdef __TURBOC__
    // DOS has no nanosleep: delay waits at most 65535 milliseconds
    if ( nanos > 0 ) {
        millis++;
    }
    while ( millis > 0 ) {
        unsigned step = millis > 60000 ? 60000 : (unsigned)millis;
        delay(step);
        millis -= step;
    }
#else
    struct timespec duration;
    duration.tv_sec = (time_t)(millis / 1000);
    duration.tv_nsec = (long)((millis % 1000) * 1000000 + nanos);
    while ( nanosleep(&duration, &duration) != 0 ) {
    }
#endif
}

