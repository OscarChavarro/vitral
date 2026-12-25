#ifndef __FUTURE_TASK__
#define __FUTURE_TASK__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/PosixThreads.h"

#include "java/lang/Runnable.h"
#include "java/lang/Throwable.h"
#include "java/util/concurrent/Callable.h"
#include "java/util/concurrent/ExecutorService.h"
#include "java/util/concurrent/Future.h"
#include "vsdk/toolkit/common/memoryManagement/SharedPointer.h"

/**
The future of a submitted task, built over its state (internal to
`FutureTask`).
*/
template<class T>
class _SubmittedFuture : public Future<T> {
public:
    explicit _SubmittedFuture(const SharedPointer<_FutureState<T> >& state)
        : Future<T>(state) {}
};

/**
Emulation of `java.util.concurrent.FutureTask`: runs a `Callable` and
publishes its result (or its failure) to the `Future` of the task.
*/
template<class T>
class FutureTask : public Runnable {
private:
    /// OWN: deleted at the end of `FutureTask::run`, or in the destructor when the task did not run;
    /// null after it ran.
    Callable<T>* callable_;
    SharedPointer<_FutureState<T> > state_;

    /// BORROW: `valueRef`: valid during the call; never deleted here.
    /// BORROW: `errorMessageRef`: text copied during the call; never deleted here.
    void finish(const T* valueRef, const char* errorMessageRef)
    {
        pthread_mutex_lock(&state_->getMutex());
        if ( valueRef != 0 ) {
            state_->setValue(*valueRef);
        }
        else {
            state_->setFailed(TRUE);
            state_->setErrorMessage(errorMessageRef);
        }
        state_->setDone(TRUE);
        pthread_cond_broadcast(&state_->getCond());
        pthread_mutex_unlock(&state_->getMutex());
    }

public:
    /**
    @param callable work to do, deleted after it runs or with this task
    */
    /// OWN: `callable`: ownership passes to this task; deleted at the end of `FutureTask::run`, or in
    /// the destructor.
    explicit FutureTask(Callable<T>* callable)
        : callable_(callable), state_(new _FutureState<T>()) {}

    /**
    A task that is deleted without running gives a failure to its future, so
    that no thread waits for it without end.
    */
    virtual ~FutureTask()
    {
        pthread_mutex_lock(&state_->getMutex());
        if ( !state_->isDone() ) {
            state_->setFailed(TRUE);
            state_->setErrorMessage("task was cancelled");
            state_->setDone(TRUE);
            pthread_cond_broadcast(&state_->getCond());
        }
        pthread_mutex_unlock(&state_->getMutex());
        delete callable_;
    }

    Future<T> getFuture() const
    {
        return _SubmittedFuture<T>(state_);
    }

    virtual void run()
    {
        try {
            T value = callable_->call();
            finish(&value, 0);
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch (const Throwable& e) {
            finish(0, e.getMessage().c_str());
        }
        catch (...) {
            finish(0, "unknown exception");
        }
#endif
        delete callable_;
        callable_ = 0;
    }

    /**
    Emulation of `java.util.concurrent.ExecutorService.submit(Callable)`.
    @param executorRef executor to run the task
    @param callable work to do, deleted after it runs
    @return the future result of the work
    */
    /// BORROW: `executorRef`: valid during the call; never deleted here.
    /// OWN: `callable`: ownership passes to the task, which deletes it after it runs, or in its
    /// destructor when the executor rejects the task.
    static Future<T> submit(ExecutorService* executorRef, Callable<T>* callable)
    {
        /// OWN: handed to `executorRef`, which deletes it after it runs; deleted here only when it
        /// is rejected.
        FutureTask<T>* task = new FutureTask<T>(callable);
        Future<T> future = task->getFuture();
        if ( !executorRef->execute(task) ) {
            task->finish(0, "executor rejected task");
            delete task;
        }
        return future;
    }

private:
    // Not copyable: declared and not defined
    FutureTask(const FutureTask&);
    FutureTask& operator=(const FutureTask&);
};


#endif
