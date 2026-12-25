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

    virtual bool enqueue(TaskBase* task) = 0;

public:
    virtual ~ExecutorService() {}
    virtual void shutdownNow() = 0;

    template<typename T>
    Future<T> submit(Callable<T>* callable)
    {
        // submit() owns one reference until the future is built; the task
        // owns another, and the callable, until it is deleted.
        _FutureState<T>* state = new _FutureState<T>();

        class TaskImpl : public TaskBase {
        private:
            Callable<T>* callable_;
            _FutureState<T>* state_;
        public:
            TaskImpl(Callable<T>* callable, _FutureState<T>* state)
                : callable_(callable), state_(state) { state_->retain(); }

            virtual ~TaskImpl()
            {
                // Deleted without running (`shutdownNow` drops the pending
                // tasks): its future ends as Java's cancelled one does,
                // instead of making `get` wait forever
                pthread_mutex_lock(&state_->getMutex());
                if ( !state_->isDone() ) {
                    state_->setFailed(true);
                    state_->setErrorMessage("task was cancelled");
                    state_->setDone(true);
                    pthread_cond_broadcast(&state_->getCond());
                }
                pthread_mutex_unlock(&state_->getMutex());
                delete callable_;
                state_->release();
            }

            virtual void run()
            {
                try {
                    T value = callable_->call();
                    pthread_mutex_lock(&state_->getMutex());
                    state_->setValue(value);
                    state_->setDone(true);
                    pthread_cond_broadcast(&state_->getCond());
                    pthread_mutex_unlock(&state_->getMutex());
                }
                catch (const java::Throwable& e) {
                    pthread_mutex_lock(&state_->getMutex());
                    state_->setFailed(true);
                    state_->setErrorMessage(e.getMessage().c_str());
                    state_->setDone(true);
                    pthread_cond_broadcast(&state_->getCond());
                    pthread_mutex_unlock(&state_->getMutex());
                }
                catch (...) {
                    pthread_mutex_lock(&state_->getMutex());
                    state_->setFailed(true);
                    state_->setErrorMessage("unknown exception");
                    state_->setDone(true);
                    pthread_cond_broadcast(&state_->getCond());
                    pthread_mutex_unlock(&state_->getMutex());
                }
                delete callable_;
                callable_ = nullptr;
            }
        };

        TaskBase* task = new TaskImpl(callable, state);
        if ( !enqueue(task) ) {
            pthread_mutex_lock(&state->getMutex());
            state->setFailed(true);
            state->setErrorMessage("executor rejected task");
            state->setDone(true);
            pthread_cond_broadcast(&state->getCond());
            pthread_mutex_unlock(&state->getMutex());
            delete task;
        }

        // The future of the submitted task, built over its state
        class SubmittedFuture : public Future<T> {
        public:
            explicit SubmittedFuture(_FutureState<T>* futureState) : Future<T>(futureState) {}
        };
        Future<T> result = SubmittedFuture(state);
        state->release();
        return result;
    }
};

}

#endif
