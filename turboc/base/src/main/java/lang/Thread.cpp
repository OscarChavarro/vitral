#include <stddef.h>
#include <time.h>
#ifdef __TURBOC__
#include <dos.h>
#endif

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Thread.h"



/**
Startup data of a new thread: the thread waits until `started` is unlocked,
i.e. until `Thread::start` knows it, as its task may destroy the `Thread`.
*/
struct ThreadStartup {
    Runnable *task;
    pthread_mutex_t started;
};

static void *
runThreadStartup(void *data)
{
    ThreadStartup *startup = (ThreadStartup *)data;
    pthread_mutex_lock(&startup->started);
    pthread_mutex_unlock(&startup->started);
    Runnable *task = startup->task;
    pthread_mutex_destroy(&startup->started);
    delete startup;
    if ( task != NULL ) {
        task->run();
    }
    return NULL;
}


// `thread` is only read once `joinable` is set (gcc 2.7.2 rejects the
// `thread()` initializer of a scalar pthread_t)
Thread::Thread(Runnable *target) :
    target(target), name("Thread"), stackSize(0), joinable(FALSE)
{
}

Thread::Thread(ThreadGroup * /*group*/, Runnable *target, const String &name, long long stackSize) :
    target(target), name(name), stackSize(stackSize), joinable(FALSE)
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
    ThreadStartup *startup = new ThreadStartup();
    startup->task = target;
    pthread_mutex_init(&startup->started, NULL);
    pthread_mutex_lock(&startup->started);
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
        pthread_mutex_unlock(&startup->started);
        pthread_mutex_destroy(&startup->started);
        delete startup;
        return;
    }
    thread = newThread;
    joinable = TRUE;
    pthread_mutex_unlock(&startup->started);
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
#ifdef __TURBOC__
    // DOS has no nanosleep: delay waits at most 65535 milliseconds
    while ( millis > 0 ) {
        unsigned step = millis > 60000 ? 60000 : (unsigned)millis;
        delay(step);
        millis -= step;
    }
#else
    struct timespec duration;
    duration.tv_sec = (time_t)(millis / 1000);
    duration.tv_nsec = (long)((millis % 1000) * 1000000);
    while ( nanosleep(&duration, &duration) != 0 ) {
    }
#endif
}

