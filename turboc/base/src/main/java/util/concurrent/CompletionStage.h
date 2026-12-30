#ifndef __COMPLETION_STAGE__
#define __COMPLETION_STAGE__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Exception.h"
#include "java/lang/PosixThreads.h"
#include "java/lang/String.h"
#include "java/lang/Throwable.h"
#include "java/util/concurrent/Future.h"
#include "java/util/function/Consumer.h"
#include "java/util/function/Function.h"
#include "vsdk/toolkit/common/memoryManagement/SharedPointer.h"

/**
What a `CompletionStage` does when the one before it ends (internal to it). The
actions of a stage make a list, in the order in which they were added.
*/
template <class T>
class _CompletionAction {
  private:
    /// OWN: next action of the list, or null; taken out by its state, which deletes it.
    _CompletionAction<T> *next;

  public:
    _CompletionAction() : next(NULL) {}
    virtual ~_CompletionAction() {}
    /// BORROW (return): next action of the list, or null; owned by the state.
    _CompletionAction<T> *getNext() const { return next; }
    /// OWN: `value`: next action of the list, or null; deleted by the state.
    void setNext(_CompletionAction<T> *value) { next = value; }
    virtual void completed(const T &value) = 0;
    virtual void failed(const String &message) = 0;
};

/**
A future made from its state (internal to `CompletionStage`).
*/
template <class T>
class _StageFuture : public Future<T> {
  public:
    explicit _StageFuture(const SharedPointer<_FutureState<T> > &state) : Future<T>(state) {}
};

/**
The result state shared by the copies of a `CompletionStage` and by the task
that completes it (internal to both).
*/
template <class T>
class _CompletionState {
  private:
    SharedPointer<_FutureState<T> > future;
    /// OWN: first and last of the list of actions, or null; each one deleted after it runs, or in
    /// the destructor.
    _CompletionAction<T> *first;
    /// BORROW: last action of the list of `first`, or null; never deleted through this pointer.
    _CompletionAction<T> *lastRef;

    _CompletionState(const _CompletionState<T> &other);
    _CompletionState<T> &operator=(const _CompletionState<T> &other);

    /// OWN: `action`: deleted here.
    void
    runAndDelete(_CompletionAction<T> *action)
    {
        if ( future->isFailed() ) {
            action->failed(future->getErrorMessage());
        }
        else {
            action->completed(future->getValue());
        }
        delete action;
    }

    /// BORROW: `valueRef`: result, or null when it failed; valid during the call; never deleted here.
    void
    finish(const T *valueRef, const String &message)
    {
        pthread_mutex_lock(&future->getMutex());
        if ( future->isDone() ) {
            pthread_mutex_unlock(&future->getMutex());
            return;
        }
        if ( valueRef != NULL ) {
            future->setValue(*valueRef);
        }
        else {
            future->setFailed(TRUE);
            future->setErrorMessage(message);
        }
        future->setDone(TRUE);
        /// OWN: list of actions taken from this object; each one deleted in the loop.
        _CompletionAction<T> *pending = first;
        first = NULL;
        lastRef = NULL;
        pthread_cond_broadcast(&future->getCond());
        pthread_mutex_unlock(&future->getMutex());
        // Out of the lock, as they can use this stage
        while ( pending != NULL ) {
            /// OWN: deleted in `runAndDelete`.
            _CompletionAction<T> *action = pending;
            pending = action->getNext();
            runAndDelete(action);
        }
    }

  public:
    _CompletionState() : future(new _FutureState<T>()), first(NULL), lastRef(NULL) {}

    ~_CompletionState()
    {
        while ( first != NULL ) {
            /// OWN: action taken out of the list; deleted in this turn of the loop.
            _CompletionAction<T> *action = first;
            first = action->getNext();
            delete action;
        }
    }

    const SharedPointer<_FutureState<T> > &getFuture() const { return future; }

    /**
    Gives the result; only the first one counts, as in Java.
    */
    void complete(const T &value) { finish(&value, String()); }
    void completeExceptionally(const String &message) { finish(NULL, message); }

    /**
    Runs the action when there is a result: now if there is one already.
    */
    /// OWN: `action`: deleted after it runs, or with this object.
    void
    whenDone(_CompletionAction<T> *action)
    {
        pthread_mutex_lock(&future->getMutex());
        const BOOLEAN isDone = future->isDone();
        if ( !isDone && lastRef == NULL ) {
            first = action;
            lastRef = action;
        }
        else if ( !isDone ) {
            lastRef->setNext(action);
            lastRef = action;
        }
        pthread_mutex_unlock(&future->getMutex());
        if ( isDone ) {
            runAndDelete(action);
        }
    }
};

/**
The action of `thenApply` (internal to it).
*/
template <class T, class R>
class _ApplyAction : public _CompletionAction<T> {
  private:
    SharedPointer<_CompletionState<R> > next;
    /// BORROW: function of the caller; must outlive this object; never deleted here.
    Function<T, R> *mapperRef;

  public:
    /// BORROW: `mapperRef`: function of the caller; must outlive this object; never deleted here.
    _ApplyAction(const SharedPointer<_CompletionState<R> > &next, Function<T, R> *mapperRef) :
        next(next), mapperRef(mapperRef) {}

    virtual void
    completed(const T &value)
    {
        try {
            const R result = mapperRef->apply(value);
            next->complete(result);
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const Throwable &problem ) {
            next->completeExceptionally(problem.getMessage());
        }
        catch ( ... ) {
            next->completeExceptionally("unknown exception");
        }
#endif
    }

    virtual void failed(const String &message) { next->completeExceptionally(message); }
};

/**
The action of `CompletionStage.thenAccept` (internal to it).
*/
template <class T>
class _AcceptAction : public _CompletionAction<T> {
  private:
    /// SHARED: state of the stage that `thenAccept` gives; deleted with its last
    /// `SharedPointer`.
    SharedPointer<_CompletionState<void *> > next;
    /// BORROW: function of the caller; must outlive this object; never deleted here.
    Consumer<T> *consumerRef;

  public:
    /// BORROW: `consumerRef`: function of the caller; must outlive this object; never deleted here.
    _AcceptAction(const SharedPointer<_CompletionState<void *> > &next, Consumer<T> *consumerRef) :
        next(next), consumerRef(consumerRef) {}

    virtual void
    completed(const T &value)
    {
        try {
            consumerRef->accept(value);
            void *const nothing = NULL;
            next->complete(nothing);
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const Throwable &problem ) {
            next->completeExceptionally(problem.getMessage());
        }
        catch ( ... ) {
            next->completeExceptionally("unknown exception");
        }
#endif
    }

    virtual void failed(const String &message) { next->completeExceptionally(message); }
};

/**
The action of `CompletionStage.exceptionally` (internal to it).
*/
template <class T>
class _RecoverAction : public _CompletionAction<T> {
  private:
    SharedPointer<_CompletionState<T> > next;
    /// BORROW: function of the caller; must outlive this object; never deleted here.
    Function<const Throwable &, T> *recoverRef;

  public:
    /// BORROW: `recoverRef`: function of the caller; must outlive this object; never deleted here.
    _RecoverAction(const SharedPointer<_CompletionState<T> > &next,
                   Function<const Throwable &, T> *recoverRef) :
        next(next), recoverRef(recoverRef) {}

    virtual void completed(const T &value) { next->complete(value); }

    virtual void
    failed(const String &message)
    {
        try {
            const Exception problem(message);
            const T value = recoverRef->apply(problem);
            next->complete(value);
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const Throwable &problem ) {
            next->completeExceptionally(problem.getMessage());
        }
        catch ( ... ) {
            next->completeExceptionally("unknown exception");
        }
#endif
    }
};

/**
Emulation of `java.util.concurrent.CompletionStage`, with what the port uses of
its implementation, `CompletableFuture`: a result that will be ready later, and
what to do then. The copies of a stage share its result.

The functions run in the thread that completes the stage, or at once when it is
already complete. A stage whose function throws an exception, or that comes
after one that failed, fails too.

Deviations from Java: of an exception only its message is kept; a stage without
a value has a null `void *`; `thenApply` is a function out of the class, as
legacy compilers have no member templates.
*/
template <class T>
class CompletionStage {
  private:
    SharedPointer<_CompletionState<T> > state;

  public:
    /**
    A stage that ends when its state is completed.
    */
    explicit CompletionStage(const SharedPointer<_CompletionState<T> > &state) : state(state) {}

    /**
    @return the state of this stage (internal to `thenApply`)
    */
    const SharedPointer<_CompletionState<T> > &_getState() const { return state; }

    /**
    @return a stage that ends after the function took the value of this one
    */
    /// BORROW: `consumerRef`: function of the caller; must outlive this stage; never deleted here.
    CompletionStage<void *>
    thenAccept(Consumer<T> *consumerRef) const
    {
        SharedPointer<_CompletionState<void *> > next(new _CompletionState<void *>());
        state->whenDone(new _AcceptAction<T>(next, consumerRef));
        return CompletionStage<void *>(next);
    }

    /**
    @return a stage with the value of this one or, if it failed, the one that
    the function gives for the exception
    */
    /// BORROW: `recoverRef`: function of the caller; must outlive this stage; never deleted here.
    CompletionStage<T>
    exceptionally(Function<const Throwable &, T> *recoverRef) const
    {
        SharedPointer<_CompletionState<T> > next(new _CompletionState<T>());
        state->whenDone(new _RecoverAction<T>(next, recoverRef));
        return CompletionStage<T>(next);
    }

    /**
    @return the result as a future, to wait for it
    */
    Future<T> toCompletableFuture() const { return _StageFuture<T>(state->getFuture()); }

    /**
    As Java `CompletableFuture.completedFuture`.
    */
    static CompletionStage<T>
    completedFuture(const T &value)
    {
        SharedPointer<_CompletionState<T> > made(new _CompletionState<T>());
        made->complete(value);
        return CompletionStage<T>(made);
    }

    /**
    As Java `CompletableFuture.failedFuture`.
    */
    static CompletionStage<T>
    failedFuture(const Throwable &problem)
    {
        SharedPointer<_CompletionState<T> > made(new _CompletionState<T>());
        made->completeExceptionally(problem.getMessage());
        return CompletionStage<T>(made);
    }
};

/**
As Java `stage.thenApply(mapper)`.
@return a stage with the result of the function for the value of the other one
*/
/// BORROW: `mapperRef`: function of the caller; must outlive the stage; never deleted here.
template <class T, class R>
CompletionStage<R>
thenApply(const CompletionStage<T> &stage, Function<T, R> *mapperRef)
{
    SharedPointer<_CompletionState<R> > next(new _CompletionState<R>());
    stage._getState()->whenDone(new _ApplyAction<T, R>(next, mapperRef));
    return CompletionStage<R>(next);
}

#endif
