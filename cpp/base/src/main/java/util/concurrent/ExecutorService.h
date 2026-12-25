#ifndef __EXECUTOR_SERVICE__
#define __EXECUTOR_SERVICE__

#include "java/lang/Throwable.h"
#include "java/util/concurrent/Callable.h"
#include "java/util/concurrent/Future.h"
namespace java {

/**
Emulation of `java.util.concurrent.ExecutorService`: runs the submitted
tasks (the executor deletes each `Callable` after running it).
*/
class ExecutorService {
protected:
    class TaskBase {
    public:
        virtual ~TaskBase() {}
        virtual void run() = 0;
    };

    /// BORROW: `taskRef`: valid during the call; never deleted here.
    virtual bool enqueue(TaskBase* taskRef) = 0;

public:
    virtual ~ExecutorService() {}
    virtual void shutdownNow() = 0;

    /// BORROW: `callableRef`: valid during the call; never deleted here.
    template<typename T>
    Future<T> submit(Callable<T>* callableRef)
    {
        // submit() owns one reference until the future is built; the task
        // owns another, and the callable, until it is deleted.
        /// SHARED: counted by its references: the one of this function is released before it
        /// returns; the last one deletes it.
        _FutureState<T>* stateRef = new _FutureState<T>();

        class TaskImpl : public TaskBase {
        private:
            /// OWN: deleted in `run` after the call, or in the destructor.
            Callable<T>* callable_;
            /// SHARED: counted by its references: the one of this task is released in its
            /// destructor; the last one deletes it.
            _FutureState<T>* stateRef;
        public:
            /// OWN: `callable`: ownership passes to this task; deleted after it runs, or in the
            /// destructor.
            /// SHARED: `stateRef`: state counted by its references; this task takes one of its own
            /// and releases it in the destructor.
            TaskImpl(Callable<T>* callable, _FutureState<T>* stateRef)
                : callable_(callable), stateRef(stateRef) { stateRef->retain(); }

            TaskImpl(const TaskImpl&) = delete;
            TaskImpl& operator=(const TaskImpl&) = delete;
            virtual ~TaskImpl()
            {
                // Deleted without running (`shutdownNow` drops the pending
                // tasks): its future ends as Java's cancelled one does,
                // instead of making `get` wait forever
                pthread_mutex_lock(&stateRef->getMutex());
                if ( !stateRef->isDone() ) {
                    stateRef->setFailed(true);
                    stateRef->setErrorMessage("task was cancelled");
                    stateRef->setDone(true);
                    pthread_cond_broadcast(&stateRef->getCond());
                }
                pthread_mutex_unlock(&stateRef->getMutex());
                delete callable_;
                stateRef->release();
            }

            virtual void run()
            {
                try {
                    T value = callable_->call();
                    pthread_mutex_lock(&stateRef->getMutex());
                    stateRef->setValue(value);
                    stateRef->setDone(true);
                    pthread_cond_broadcast(&stateRef->getCond());
                    pthread_mutex_unlock(&stateRef->getMutex());
                }
                catch (const java::Throwable& e) {
                    pthread_mutex_lock(&stateRef->getMutex());
                    stateRef->setFailed(true);
                    stateRef->setErrorMessage(e.getMessage().c_str());
                    stateRef->setDone(true);
                    pthread_cond_broadcast(&stateRef->getCond());
                    pthread_mutex_unlock(&stateRef->getMutex());
                }
                catch (...) {
                    pthread_mutex_lock(&stateRef->getMutex());
                    stateRef->setFailed(true);
                    stateRef->setErrorMessage("unknown exception");
                    stateRef->setDone(true);
                    pthread_cond_broadcast(&stateRef->getCond());
                    pthread_mutex_unlock(&stateRef->getMutex());
                }
                delete callable_;
                callable_ = nullptr;
            }
        };

        /// OWN: deleted in this function.
        TaskBase* task = new TaskImpl(callableRef, stateRef);
        if ( !enqueue(task) ) {
            pthread_mutex_lock(&stateRef->getMutex());
            stateRef->setFailed(true);
            stateRef->setErrorMessage("executor rejected task");
            stateRef->setDone(true);
            pthread_cond_broadcast(&stateRef->getCond());
            pthread_mutex_unlock(&stateRef->getMutex());
            delete task;
        }

        // The future of the submitted task, built over its state
        class SubmittedFuture : public Future<T> {
        public:
            /// BORROW: `futureStateRef`: valid during the call; never deleted here.
            explicit SubmittedFuture(_FutureState<T>* futureStateRef) : Future<T>(futureStateRef) {}
        };
        Future<T> result = SubmittedFuture(stateRef);
        stateRef->release();
        return result;
    }
};

}

#endif
