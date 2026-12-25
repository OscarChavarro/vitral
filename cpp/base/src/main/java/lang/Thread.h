#ifndef __THREAD__
#define __THREAD__

#include <pthread.h>

#include "java/lang/Runnable.h"
#include "java/lang/String.h"

namespace java {

class ThreadGroup;

/**
Emulation of `java.lang.Thread` over POSIX threads: runs the `run` method of
its target in a new thread of execution, once `start` is called.

As in Java, a started thread keeps running when the object is destroyed
(it is detached), so a thread may even destroy its own `Thread` object.
The target is not owned.
*/
class Thread {
  private:
    /// BORROW: task of the caller; must live until its `run` ends; never deleted here.
    Runnable *targetRef;
    java::String name;
    long long stackSize;
    pthread_t thread;
    bool joinable;

    Thread(const Thread &other);
    Thread &operator=(const Thread &other);

  public:
    /// BORROW: `targetRef`: task of the caller; must live until its `run` ends; never deleted here.
    explicit Thread(Runnable *targetRef);

    /**
    @param groupRef nullptr: there are no groups of threads in the port
    @param stackSize room in bytes for the stack of the thread, or 0 for the
    one that the system gives
    */
    /// BORROW: `groupRef`: valid during the call; never deleted here.
    /// BORROW: `targetRef`: task of the caller; must live until its `run` ends; never deleted here.
    Thread(ThreadGroup *groupRef, Runnable *targetRef, const java::String &name, long long stackSize);
    ~Thread();

    void
    setName(const java::String &name);

    const java::String &
    getName() const;

    /**
    Starts the execution of `target->run()` in a new thread.
    @throws OutOfMemoryError if the system can not make another thread
    */
    void
    start();

    /**
    Waits for the end of the thread, if it was started and not joined.
    */
    void
    join();

    /**
    @param millis time to wait, in milliseconds
    */
    static void
    sleep(long long millis);

    /**
    @param millis time to wait, in milliseconds
    @param nanos nanoseconds to add, from 0 to 999999
    @throws IllegalArgumentException if any of them is out of its range
    */
    static void
    sleep(long long millis, int nanos);
};

}

#endif
