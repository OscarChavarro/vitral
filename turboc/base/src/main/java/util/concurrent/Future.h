#ifndef __FUTURE__
#define __FUTURE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/concurrent/ExecutionException.h"
#include "java/lang/PosixThreads.h"
#include "vsdk/toolkit/common/memoryManagement/SharedPointer.h"

/**
The result state shared by the copies of a `Future` and by the `FutureTask`
that completes it (internal to both).

C++ port note: it is not nested in `Future`, so other templates can name it
without `typename` (unknown to legacy compilers).
*/
template<class T>
class _FutureState {
private:
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    BOOLEAN done;
    BOOLEAN failed;
    String errorMessage;
    T value;

public:
    // `value` is only read once `done` is set (gcc 2.7.2 rejects a `value()`
    // initializer when T is a pointer or a class without constructors)
    _FutureState() : done(FALSE), failed(FALSE), errorMessage() {
        pthread_mutex_init(&mutex, 0);
        pthread_cond_init(&cond, 0);
    }

    ~_FutureState() {
        pthread_cond_destroy(&cond);
        pthread_mutex_destroy(&mutex);
    }

    const pthread_mutex_t &getMutex() const { return mutex; }
    pthread_mutex_t &getMutex() { return mutex; }
    const pthread_cond_t &getCond() const { return cond; }
    pthread_cond_t &getCond() { return cond; }
    BOOLEAN isDone() const { return done; }
    void setDone(BOOLEAN value) { done = value; }
    BOOLEAN isFailed() const { return failed; }
    void setFailed(BOOLEAN value) { failed = value; }
    const String &getErrorMessage() const { return errorMessage; }
    void setErrorMessage(const String &value) { errorMessage = value; }
    const T &getValue() const { return value; }
    void setValue(const T &value) { this->value = value; }
};

/**
Emulation of `java.util.concurrent.Future`: copies of a future share one
result state, as Java references to the same future do.
*/
template<class T>
class Future {
private:
    SharedPointer<_FutureState<T> > state_;

protected:
    /// Shares the given state
    explicit Future(const SharedPointer<_FutureState<T> >& state) : state_(state) {}

public:
    /// A future that is never completed (an element of a new container)
    // Only used by ArrayList
    Future() : state_(new _FutureState<T>()) {}

    /**
    @return true when the task ended (with a result or an exception)
    */
    BOOLEAN isDone() const
    {
        pthread_mutex_lock(&state_->getMutex());
        BOOLEAN done = state_->isDone();
        pthread_mutex_unlock(&state_->getMutex());
        return done;
    }

    /**
    Waits for the task and gives its result.
    @throws ExecutionException when the task threw an exception
    */
    T get()
    {
        pthread_mutex_lock(&state_->getMutex());
        while ( !state_->isDone() ) {
            pthread_cond_wait(&state_->getCond(), &state_->getMutex());
        }
        BOOLEAN failed = state_->isFailed();
        String message = state_->getErrorMessage();
        T value = state_->getValue();
        pthread_mutex_unlock(&state_->getMutex());

        if ( failed ) {
            if ( message.isEmpty() ) message = String("Task execution failed");
            throw ExecutionException(message);
        }
        return value;
    }
};


#endif
