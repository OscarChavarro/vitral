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
public:
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    BOOLEAN done;
    BOOLEAN failed;
    String errorMessage;
    T value;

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
        pthread_mutex_lock(&state_->mutex);
        BOOLEAN done = state_->done;
        pthread_mutex_unlock(&state_->mutex);
        return done;
    }

    /**
    Waits for the task and gives its result.
    @throws ExecutionException when the task threw an exception
    */
    T get()
    {
        pthread_mutex_lock(&state_->mutex);
        while ( !state_->done ) {
            pthread_cond_wait(&state_->cond, &state_->mutex);
        }
        BOOLEAN failed = state_->failed;
        String message = state_->errorMessage;
        T value = state_->value;
        pthread_mutex_unlock(&state_->mutex);

        if ( failed ) {
            if ( message.isEmpty() ) message = String("Task execution failed");
            throw ExecutionException(message);
        }
        return value;
    }
};


#endif
