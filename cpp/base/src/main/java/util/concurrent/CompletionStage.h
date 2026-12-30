#ifndef __JAVA_COMPLETION_STAGE__
#define __JAVA_COMPLETION_STAGE__

#include "java/lang/Exception.h"
#include "java/lang/String.h"
#include "java/lang/Throwable.h"
#include "java/lang/Void.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/Future.h"
#include "java/util/function/Consumer.h"
#include "java/util/function/Function.h"

namespace java {

/**
What a `CompletionStage` does when the one before it ends (internal to it).
*/
template <class T>
class _CompletionAction {
  public:
    virtual ~_CompletionAction() {}
    virtual void completed(const T &value) = 0;
    virtual void failed(const String &message) = 0;
};

/**
The result state shared by the copies of a `CompletionStage` and by the task
that completes it (internal to both). It counts its references and is deleted by
the last one released.
*/
template <class T>
class _CompletionState {
  private:
    AtomicLong references;
    /// SHARED: counted by its references: the one of this object is released in its destructor.
    _FutureState<T> *futureRef;
    /// OWN: elements deleted after they run in `finish`, or in the destructor.
    ArrayList<_CompletionAction<T> *> actions;

    _CompletionState(const _CompletionState &other);
    _CompletionState &operator=(const _CompletionState &other);

    ~_CompletionState()
    {
        for ( long i = 0; i < actions.size(); i++ ) {
            delete actions.get(i);
        }
        futureRef->release();
    }

    /// OWN: `action`: deleted here.
    void
    runAndDelete(_CompletionAction<T> *action)
    {
        if ( futureRef->isFailed() ) {
            action->failed(futureRef->getErrorMessage());
        }
        else {
            action->completed(futureRef->getValue());
        }
        delete action;
    }

    /// BORROW: `valueRef`: result, or null when it failed; valid during the call; never deleted here.
    void
    finish(const T *valueRef, const String &message)
    {
        pthread_mutex_lock(&futureRef->getMutex());
        if ( futureRef->isDone() ) {
            pthread_mutex_unlock(&futureRef->getMutex());
            return;
        }
        if ( valueRef != nullptr ) {
            futureRef->setValue(*valueRef);
        }
        else {
            futureRef->setFailed(true);
            futureRef->setErrorMessage(message);
        }
        futureRef->setDone(true);
        ArrayList<_CompletionAction<T> *> pending(actions);
        actions.clear();
        pthread_cond_broadcast(&futureRef->getCond());
        pthread_mutex_unlock(&futureRef->getMutex());
        // Out of the lock, as they can use this stage
        for ( long i = 0; i < pending.size(); i++ ) {
            runAndDelete(pending.get(i));
        }
    }

  public:
    /// Starts with one reference, owned by its creator.
    _CompletionState() : references(1), futureRef(new _FutureState<T>()), actions() {}

    void retain() { references.incrementAndGet(); }

    void
    release()
    {
        if ( references.decrementAndGet() == 0 ) {
            delete this;
        }
    }

    /// SHARED (return): state counted by its references; the caller takes its own one.
    _FutureState<T> *getFuture() const { return futureRef; }

    /**
    Gives the result; only the first one counts, as in Java.
    */
    void complete(const T &value) { finish(&value, String()); }
    void completeExceptionally(const String &message) { finish(nullptr, message); }

    /**
    Runs the action when there is a result: now if there is one already.
    */
    /// OWN: `action`: deleted after it runs, or with this object.
    void
    whenDone(_CompletionAction<T> *action)
    {
        pthread_mutex_lock(&futureRef->getMutex());
        const bool isDone = futureRef->isDone();
        if ( !isDone ) {
            actions.add(action);
        }
        pthread_mutex_unlock(&futureRef->getMutex());
        if ( isDone ) {
            runAndDelete(action);
        }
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
a value has a null `Void *`.
*/
template <class T>
class CompletionStage {
  private:
    /// SHARED: counted by its references: the one of this stage is released in its destructor.
    _CompletionState<T> *stateRef;

    class SharedFuture : public Future<T> {
      public:
        /// SHARED: `stateRef`: state counted by its references; the future takes its own one.
        explicit SharedFuture(_FutureState<T> *stateRef) : Future<T>(stateRef) {}
    };

    // An action that gives the result of the next stage
    template <class R>
    class Dependent : public _CompletionAction<T> {
      protected:
        /// SHARED: counted by its references: the one of this action is released in its destructor.
        _CompletionState<R> *nextRef;

      public:
        /// SHARED: `nextRef`: state counted by its references; this action takes its own one.
        explicit Dependent(_CompletionState<R> *nextRef) : nextRef(nextRef) { nextRef->retain(); }
        ~Dependent() override { nextRef->release(); }
        void failed(const String &message) override { nextRef->completeExceptionally(message); }
    };

    template <class R>
    class ApplyAction : public Dependent<R> {
      private:
        Function<T, R> mapper;

      public:
        /// SHARED: `nextRef`: as in `Dependent`.
        ApplyAction(_CompletionState<R> *nextRef, const Function<T, R> &mapper) :
            Dependent<R>(nextRef), mapper(mapper) {}

        void
        completed(const T &value) override
        {
            try {
                const R result = mapper.apply(value);
                this->nextRef->complete(result);
            }
            catch ( const Throwable &problem ) {
                this->nextRef->completeExceptionally(problem.getMessage());
            }
            catch ( ... ) {
                this->nextRef->completeExceptionally("unknown exception");
            }
        }
    };

    class AcceptAction : public Dependent<Void *> {
      private:
        Consumer<T> consumer;

      public:
        /// SHARED: `nextRef`: as in `Dependent`.
        AcceptAction(_CompletionState<Void *> *nextRef, const Consumer<T> &consumer) :
            Dependent<Void *>(nextRef), consumer(consumer) {}

        void
        completed(const T &value) override
        {
            try {
                consumer.accept(value);
                this->nextRef->complete(nullptr);
            }
            catch ( const Throwable &problem ) {
                this->nextRef->completeExceptionally(problem.getMessage());
            }
            catch ( ... ) {
                this->nextRef->completeExceptionally("unknown exception");
            }
        }
    };

    class RecoverAction : public Dependent<T> {
      private:
        Function<const Throwable &, T> recover;

      public:
        /// SHARED: `nextRef`: as in `Dependent`.
        RecoverAction(_CompletionState<T> *nextRef, const Function<const Throwable &, T> &recover) :
            Dependent<T>(nextRef), recover(recover) {}

        void completed(const T &value) override { this->nextRef->complete(value); }

        void
        failed(const String &message) override
        {
            try {
                const T value = recover.apply(Exception(message));
                this->nextRef->complete(value);
            }
            catch ( const Throwable &problem ) {
                this->nextRef->completeExceptionally(problem.getMessage());
            }
            catch ( ... ) {
                this->nextRef->completeExceptionally("unknown exception");
            }
        }
    };

  public:
    /**
    A stage that ends when its state is completed.
    */
    /// SHARED: `stateRef`: state counted by its references; this stage takes its own one.
    explicit CompletionStage(_CompletionState<T> *stateRef) : stateRef(stateRef) { stateRef->retain(); }

    CompletionStage(const CompletionStage &other) : stateRef(other.stateRef) { stateRef->retain(); }

    CompletionStage &
    operator=(const CompletionStage &other)
    {
        other.stateRef->retain();
        stateRef->release();
        stateRef = other.stateRef;
        return *this;
    }

    ~CompletionStage() { stateRef->release(); }

    /**
    @return a stage with the result of the function for the value of this one
    */
    template <class R>
    CompletionStage<R>
    thenApply(const Function<T, R> &mapper) const
    {
        /// SHARED: its creation reference is released in this function.
        _CompletionState<R> *nextRef = new _CompletionState<R>();
        const CompletionStage<R> next(nextRef);
        stateRef->whenDone(new ApplyAction<R>(nextRef, mapper));
        nextRef->release();
        return next;
    }

    /**
    @return a stage that ends after the function took the value of this one
    */
    CompletionStage<Void *>
    thenAccept(const Consumer<T> &consumer) const
    {
        /// SHARED: its creation reference is released in this function.
        _CompletionState<Void *> *nextRef = new _CompletionState<Void *>();
        const CompletionStage<Void *> next(nextRef);
        stateRef->whenDone(new AcceptAction(nextRef, consumer));
        nextRef->release();
        return next;
    }

    /**
    @return a stage with the value of this one or, if it failed, the one that
    the function gives for the exception
    */
    CompletionStage<T>
    exceptionally(const Function<const Throwable &, T> &recover) const
    {
        /// SHARED: its creation reference is released in this function.
        _CompletionState<T> *nextRef = new _CompletionState<T>();
        const CompletionStage<T> next(nextRef);
        stateRef->whenDone(new RecoverAction(nextRef, recover));
        nextRef->release();
        return next;
    }

    /**
    @return the result as a future, to wait for it
    */
    Future<T> toCompletableFuture() const { return SharedFuture(stateRef->getFuture()); }

    /**
    As Java `CompletableFuture.completedFuture`.
    */
    static CompletionStage
    completedFuture(const T &value)
    {
        /// SHARED: its creation reference is released in this function.
        _CompletionState<T> *stateRef = new _CompletionState<T>();
        stateRef->complete(value);
        const CompletionStage stage(stateRef);
        stateRef->release();
        return stage;
    }

    /**
    As Java `CompletableFuture.failedFuture`.
    */
    static CompletionStage
    failedFuture(const Throwable &problem)
    {
        /// SHARED: its creation reference is released in this function.
        _CompletionState<T> *stateRef = new _CompletionState<T>();
        stateRef->completeExceptionally(problem.getMessage());
        const CompletionStage stage(stateRef);
        stateRef->release();
        return stage;
    }
};

}

#endif
