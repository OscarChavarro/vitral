#ifndef __EXECUTOR_SERVICE__
#define __EXECUTOR_SERVICE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Runnable.h"

/**
Emulation of `java.util.concurrent.ExecutorService`. Tasks returning a
value are submitted with `FutureTask<T>::submit(executor, callable)`.

C++ port note: legacy compilers (gcc 2.7, Turbo C++ 3.0) have no member
templates, so the generic `submit` of Java is a static method of the
`FutureTask` class template.
*/
class ExecutorService {
public:
    virtual ~ExecutorService() {}
    virtual void shutdownNow() = 0;

    /**
    Emulation of `java.util.concurrent.Executor.execute`: runs the task in
    a thread of the pool (or right away, without POSIX threads), and
    deletes it after it runs.
    @return false if the executor rejected the task (then it is not
    deleted)
    */
    /// OWN: `task`: deleted by the callee after it runs, only when the result is true.
    virtual BOOLEAN execute(Runnable* task) = 0;
};


#endif
