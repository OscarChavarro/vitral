#ifndef __THREAD_LOCAL__
#define __THREAD_LOCAL__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/PosixThreads.h"
#include "java/util/function/Supplier.h"

template <class T>
class ThreadLocal;

/**
The value of a thread, in the list of the ones of its variable (internal to
`ThreadLocal`).
*/
template <class T>
class _ThreadLocalHolder {
  private:
    /// BORROW: variable of this value; it deletes this object before it ends; never deleted here.
    ThreadLocal<T> *ownerRef;
    T value;
    /// ARENA: neighbors in the list of the variable, or null; owned by the variable.
    _ThreadLocalHolder<T> *previousRef;
    /// ARENA: as `previousRef`.
    _ThreadLocalHolder<T> *nextRef;

    _ThreadLocalHolder(const _ThreadLocalHolder<T> &other);
    _ThreadLocalHolder<T> &operator=(const _ThreadLocalHolder<T> &other);

  public:
    /// BORROW: `ownerRef`: variable that makes this object; never deleted here.
    _ThreadLocalHolder(ThreadLocal<T> *ownerRef, const T &value) :
        ownerRef(ownerRef), value(value), previousRef(NULL), nextRef(NULL) {}

    /// BORROW (return): variable of this value; never deleted by the caller.
    ThreadLocal<T> *getOwner() const { return ownerRef; }
    const T &getValue() const { return value; }
    void setValue(const T &value) { this->value = value; }
    /// ARENA (return): previous value of the list, or null.
    _ThreadLocalHolder<T> *getPrevious() const { return previousRef; }
    /// ARENA: `valueRef`: value of the same list, or null.
    void setPrevious(_ThreadLocalHolder<T> *valueRef) { previousRef = valueRef; }
    /// ARENA (return): next value of the list, or null.
    _ThreadLocalHolder<T> *getNext() const { return nextRef; }
    /// ARENA: `valueRef`: value of the same list, or null.
    void setNext(_ThreadLocalHolder<T> *valueRef) { nextRef = valueRef; }
};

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
    pthread_key_t key;
    pthread_mutex_t mutex;
    /// OWN: first value of the list; all deleted in the destructor, or each one when its thread
    /// ends or in `remove`.
    _ThreadLocalHolder<T> *first;
    /// BORROW: function of the caller, or null; must outlive this object; never deleted here.
    Supplier<T> *supplierRef;

    ThreadLocal(const ThreadLocal<T> &other);
    ThreadLocal<T> &operator=(const ThreadLocal<T> &other);

    /// BORROW (return): value of this thread, or null; valid until it is removed.
    _ThreadLocalHolder<T> *
    current() const
    {
        return (_ThreadLocalHolder<T> *)pthread_getspecific(key);
    }

    /// OWN: `holder`: value of the list; taken out of it and deleted.
    void
    discard(_ThreadLocalHolder<T> *holder)
    {
        pthread_mutex_lock(&mutex);
        if ( holder->getPrevious() != NULL ) {
            holder->getPrevious()->setNext(holder->getNext());
        }
        else {
            first = holder->getNext();
        }
        if ( holder->getNext() != NULL ) {
            holder->getNext()->setPrevious(holder->getPrevious());
        }
        pthread_mutex_unlock(&mutex);
        delete holder;
    }

    /// OWN: `holder`: value of the thread that ends, a `_ThreadLocalHolder`; deleted.
    static void
    threadEnded(void *holder)
    {
        /// OWN: deleted by its variable in `discard`.
        _ThreadLocalHolder<T> *ended = (_ThreadLocalHolder<T> *)holder;
        ended->getOwner()->discard(ended);
    }

  public:
    /**
    @param supplierRef function that gives the initial value of each thread
    (Java `ThreadLocal.withInitial`), or null
    */
    /// BORROW: `supplierRef`: function of the caller, or null; must outlive this object; never
    /// deleted here.
    explicit ThreadLocal(Supplier<T> *supplierRef = NULL) : first(NULL), supplierRef(supplierRef)
    {
        pthread_key_create(&key, threadEnded);
        pthread_mutex_init(&mutex, 0);
    }

    ~ThreadLocal()
    {
        pthread_key_delete(key);
        while ( first != NULL ) {
            /// OWN: value taken out of the list; deleted in this turn of the loop.
            _ThreadLocalHolder<T> *holder = first;
            first = holder->getNext();
            delete holder;
        }
        pthread_mutex_destroy(&mutex);
    }

    T
    get()
    {
        /// BORROW: value of this thread, or null; valid in this function; never deleted here.
        const _ThreadLocalHolder<T> *holderRef = current();
        if ( holderRef == NULL ) {
            if ( supplierRef != NULL ) {
                set(supplierRef->get());
            }
            else {
                set(vsdkDefaultValue((T *)NULL));
            }
            holderRef = current();
        }
        return holderRef->getValue();
    }

    void
    set(const T &value)
    {
        /// BORROW: value of this thread, or null; valid in this function; never deleted here.
        _ThreadLocalHolder<T> *holderRef = current();
        if ( holderRef != NULL ) {
            holderRef->setValue(value);
            return;
        }
        /// OWN: handed to the list of `first`.
        _ThreadLocalHolder<T> *holder = new _ThreadLocalHolder<T>(this, value);
        pthread_mutex_lock(&mutex);
        holder->setNext(first);
        if ( first != NULL ) {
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
        _ThreadLocalHolder<T> *holder = current();
        if ( holder != NULL ) {
            pthread_setspecific(key, NULL);
            discard(holder);
        }
    }
};

#endif
