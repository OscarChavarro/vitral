#ifndef __FUTURE__
#define __FUTURE__

#include "java/lang/String.h"
#include "java/util/concurrent/ExecutionException.h"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include <pthread.h>
namespace java {

/**
Emulation of `java.util.concurrent.Future`: copies of a future share one
result state, as Java references to the same future do. The state counts its
references (the futures and the pending task that completes it) and is deleted
by the last one released.
*/
/**
The result state shared by the copies of a `Future` and by the task that
completes it (internal to `Future` and `ExecutorService`). It counts its
references and is deleted by the last one released.
*/
template<typename T>
class _FutureState {
private:
    AtomicLong references;

private:
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    bool done;
    bool failed;
    java::String errorMessage;
    T value;

public:

    /// Starts with one reference, owned by its creator.
    _FutureState() : references(1), done(false), failed(false), errorMessage(), value() {
        pthread_mutex_init(&mutex, 0);
        pthread_cond_init(&cond, 0);
    }

    _FutureState(const _FutureState&) = delete;
    _FutureState& operator=(const _FutureState&) = delete;

    ~_FutureState() {
        pthread_cond_destroy(&cond);
        pthread_mutex_destroy(&mutex);
    }

    void retain() { references.incrementAndGet(); }

    void release()
    {
        if ( references.decrementAndGet() == 0 ) {
            delete this;
        }
    }

    const pthread_mutex_t &getMutex() const { return mutex; }
    pthread_mutex_t &getMutex() { return mutex; }
    const pthread_cond_t &getCond() const { return cond; }
    pthread_cond_t &getCond() { return cond; }
    bool isDone() const { return done; }
    void setDone(bool value) { done = value; }
    bool isFailed() const { return failed; }
    void setFailed(bool value) { failed = value; }
    const java::String &getErrorMessage() const { return errorMessage; }
    void setErrorMessage(const java::String &value) { errorMessage = value; }
    const T &getValue() const { return value; }
    void setValue(const T &value) { this->value = value; }
};

/**
Emulation of `java.util.concurrent.Future`: copies of a future share one
result state, as Java references to the same future do.
*/
template<typename T>
class Future {
private:
    /// SHARED: counted by its references: the one of this future is released in its destructor; the
    /// last one deletes it.
    _FutureState<T>* stateRef;

protected:
    /// Shares the given state; the caller keeps its own reference.
    /// SHARED: `stateRef`: state counted by its references; this future takes one of its own and
    /// releases it in the destructor.
    explicit Future(_FutureState<T>* stateRef) : stateRef(stateRef) { stateRef->retain(); }

public:
    /// A future that is never completed (an element of a new container)
    // Only used by ArrayList
    Future() : stateRef(new _FutureState<T>()) {}

    Future(const Future<T>& other) : stateRef(other.stateRef) { stateRef->retain(); }

    Future<T>& operator=(const Future<T>& other)
    {
        if ( stateRef != other.stateRef ) {
            other.stateRef->retain();
            stateRef->release();
            stateRef = other.stateRef;
        }
        return *this;
    }

    ~Future() { stateRef->release(); }

    /**
    @return true when the task ended (with a result or an exception)
    */
    bool isDone() const
    {
        pthread_mutex_lock(&stateRef->getMutex());
        bool done = stateRef->isDone();
        pthread_mutex_unlock(&stateRef->getMutex());
        return done;
    }

    /**
    Waits for the task and gives its result.
    @throws ExecutionException when the task threw an exception
    */
    T get()
    {
        pthread_mutex_lock(&stateRef->getMutex());
        while ( !stateRef->isDone() ) {
            pthread_cond_wait(&stateRef->getCond(), &stateRef->getMutex());
        }
        bool failed = stateRef->isFailed();
        java::String message = stateRef->getErrorMessage();
        T value = stateRef->getValue();
        pthread_mutex_unlock(&stateRef->getMutex());

        if ( failed ) {
            throw ExecutionException(message.isEmpty() ? java::String("Task execution failed") : message);
        }
        return value;
    }
};

}

#endif
