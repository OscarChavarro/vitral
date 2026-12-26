#ifndef __JAVA_THREAD_LOCAL__
#define __JAVA_THREAD_LOCAL__

#include <pthread.h>

#include "java/util/function/Supplier.h"

namespace java {

/**
Emulation of `java.lang.ThreadLocal`: a variable with a value for each thread.
The first `get` of a thread gives it the initial value.

C++ port note: without an initial value, `get` gives a value made by default (a
null pointer or zero for the primitive types), where Java gives null. The value
of a thread is deleted when the thread ends or in `remove`, and all the others
with this object, which no thread may be using then.
*/
template <class T>
class ThreadLocal {
  private:
    // The value of a thread, in the list of the ones of its variable
    class Holder {
      private:
        /// BORROW: variable of this value; it deletes this object before it ends; never deleted here.
        ThreadLocal *ownerRef;
        T value;
        /// ARENA: neighbors in the list of the variable, or null; owned by the variable.
        Holder *previousRef;
        /// ARENA: as `previousRef`.
        Holder *nextRef;

        Holder(const Holder &other);
        Holder &operator=(const Holder &other);

      public:
        /// BORROW: `ownerRef`: variable that makes this object; never deleted here.
        Holder(ThreadLocal *ownerRef, const T &value) :
            ownerRef(ownerRef), value(value), previousRef(nullptr), nextRef(nullptr) {}

        /// BORROW (return): variable of this value; never deleted by the caller.
        ThreadLocal *getOwner() const { return ownerRef; }
        const T &getValue() const { return value; }
        void setValue(const T &value) { this->value = value; }
        /// ARENA (return): previous value of the list, or null.
        Holder *getPrevious() const { return previousRef; }
        /// ARENA: `valueRef`: value of the same list, or null.
        void setPrevious(Holder *valueRef) { previousRef = valueRef; }
        /// ARENA (return): next value of the list, or null.
        Holder *getNext() const { return nextRef; }
        /// ARENA: `valueRef`: value of the same list, or null.
        void setNext(Holder *valueRef) { nextRef = valueRef; }
    };

    pthread_key_t key;
    pthread_mutex_t mutex;
    /// OWN: first value of the list; all deleted in the destructor, or each one when its thread
    /// ends or in `remove`.
    Holder *first;
    Supplier<T> supplier;

    ThreadLocal(const ThreadLocal &other);
    ThreadLocal &operator=(const ThreadLocal &other);

    void
    initialize()
    {
        pthread_key_create(&key, &ThreadLocal::threadEnded);
        pthread_mutex_init(&mutex, nullptr);
    }

    /// BORROW (return): value of this thread, or null; valid until it is removed.
    Holder *
    current() const
    {
        return static_cast<Holder *>(pthread_getspecific(key));
    }

    /// OWN: `holder`: value of the list; taken out of it and deleted.
    void
    discard(Holder *holder)
    {
        pthread_mutex_lock(&mutex);
        if ( holder->getPrevious() != nullptr ) {
            holder->getPrevious()->setNext(holder->getNext());
        }
        else {
            first = holder->getNext();
        }
        if ( holder->getNext() != nullptr ) {
            holder->getNext()->setPrevious(holder->getPrevious());
        }
        pthread_mutex_unlock(&mutex);
        delete holder;
    }

    /// OWN: `holder`: value of the thread that ends, a `Holder`; deleted.
    static void
    threadEnded(void *holder)
    {
        /// OWN: deleted by its variable in `discard`.
        Holder *ended = static_cast<Holder *>(holder);
        ended->getOwner()->discard(ended);
    }

  public:
    ThreadLocal() : first(nullptr), supplier() { initialize(); }

    /**
    As Java `ThreadLocal.withInitial`.
    @param supplier function that gives the initial value of each thread
    */
    explicit ThreadLocal(const Supplier<T> &supplier) : first(nullptr), supplier(supplier) { initialize(); }

    ~ThreadLocal()
    {
        pthread_key_delete(key);
        while ( first != nullptr ) {
            /// OWN: value taken out of the list; deleted in this turn of the loop.
            Holder *holder = first;
            first = holder->getNext();
            delete holder;
        }
        pthread_mutex_destroy(&mutex);
    }

    T
    get()
    {
        /// BORROW: value of this thread, or null; valid in this function; never deleted here.
        const Holder *holderRef = current();
        if ( holderRef == nullptr ) {
            set(supplier ? supplier.get() : T());
            holderRef = current();
        }
        return holderRef->getValue();
    }

    void
    set(const T &value)
    {
        /// BORROW: value of this thread, or null; valid in this function; never deleted here.
        Holder *holderRef = current();
        if ( holderRef != nullptr ) {
            holderRef->setValue(value);
            return;
        }
        /// OWN: handed to the list of `first`.
        Holder *holder = new Holder(this, value);
        pthread_mutex_lock(&mutex);
        holder->setNext(first);
        if ( first != nullptr ) {
            first->setPrevious(holder);
        }
        first = holder;
        pthread_mutex_unlock(&mutex);
        pthread_setspecific(key, holder);
    }

    /**
    Forgets the value of this thread: its next `get` gives the initial one.
    */
    void
    remove()
    {
        /// OWN: value of this thread, or null; deleted in `discard`.
        Holder *holder = current();
        if ( holder != nullptr ) {
            pthread_setspecific(key, nullptr);
            discard(holder);
        }
    }
};

}

#endif
