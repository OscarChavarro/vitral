#ifndef __ATOMIC_REFERENCE__
#define __ATOMIC_REFERENCE__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/concurrent/locks/ReentrantLock.h"


/**
Emulation of `java.util.concurrent.atomic.AtomicReference<V>`, protected by a
lock, with which all the modes of access of Java are the same (see
`AtomicInteger`). The references are pointers: the object is not owned.
*/
template <class V>
class AtomicReference {
  private:
    ReentrantLock lock;
    /// BORROW: object of the caller, or null; must outlive its place here; never deleted here.
    V *valueRef;

    AtomicReference(const AtomicReference<V> &other);
    AtomicReference<V> &operator=(const AtomicReference<V> &other);

  public:
    AtomicReference() : lock(), valueRef(NULL) {}
    /// BORROW: `initialValueRef`: object of the caller, or null; never deleted here.
    explicit AtomicReference(V *initialValueRef) : lock(), valueRef(initialValueRef) {}

    /// BORROW (return): object of the caller, or null; never deleted here.
    V *get() const
    {
        // Locking changes the lock (no `mutable` in Turbo C++ 3.0)
        ((ReentrantLock *)&lock)->lock();
        /// BORROW: object of the caller, or null; valid in this function.
        V *resultRef = valueRef;
        ((ReentrantLock *)&lock)->unlock();
        return resultRef;
    }

    /// BORROW: `newValueRef`: object of the caller, or null; never deleted here.
    void set(V *newValueRef) { getAndSet(newValueRef); }

    /// BORROW (return): object of the caller, or null; never deleted here.
    V *getPlain() const { return get(); }

    /// BORROW (return): object of the caller, or null; never deleted here.
    V *getOpaque() const { return get(); }

    /// BORROW (return): object of the caller, or null; never deleted here.
    V *getAcquire() const { return get(); }

    /// BORROW: `newValueRef`: object of the caller, or null; never deleted here.
    void setPlain(V *newValueRef) { set(newValueRef); }

    /// BORROW: `newValueRef`: object of the caller, or null; never deleted here.
    void setOpaque(V *newValueRef) { set(newValueRef); }

    /// BORROW: `newValueRef`: object of the caller, or null; never deleted here.
    void setRelease(V *newValueRef) { set(newValueRef); }

    /// BORROW: `newValueRef`: object of the caller, or null; never deleted here.
    void lazySet(V *newValueRef) { set(newValueRef); }

    /// BORROW: `newValueRef`: object of the caller, or null; never deleted here.
    /// BORROW (return): object of the caller, or null; never deleted here.
    V *getAndSet(V *newValueRef)
    {
        lock.lock();
        /// BORROW: object of the caller, or null; valid in this function.
        V *resultRef = valueRef;
        valueRef = newValueRef;
        lock.unlock();
        return resultRef;
    }

    /**
    @return the value before the call, equal to the expected one if it was
    changed
    */
    /// BORROW: `expectedValueRef`, `newValueRef`: objects of the caller, or null; never deleted here.
    /// BORROW (return): object of the caller, or null; never deleted here.
    V *compareAndExchange(V *expectedValueRef, V *newValueRef)
    {
        lock.lock();
        /// BORROW: object of the caller, or null; valid in this function.
        V *resultRef = valueRef;
        if ( resultRef == expectedValueRef ) {
            valueRef = newValueRef;
        }
        lock.unlock();
        return resultRef;
    }

    /**
    @return true if the value was the expected one, and then it is the new one
    */
    /// BORROW: `expectedValueRef`, `newValueRef`: objects of the caller, or null; never deleted here.
    BOOLEAN compareAndSet(V *expectedValueRef, V *newValueRef)
    {
        return compareAndExchange(expectedValueRef, newValueRef) == expectedValueRef;
    }

    /// BORROW: `expectedValueRef`, `newValueRef`: objects of the caller, or null; never deleted here.
    BOOLEAN weakCompareAndSetPlain(V *expectedValueRef, V *newValueRef)
    {
        return compareAndSet(expectedValueRef, newValueRef);
    }

    /// BORROW: `expectedValueRef`, `newValueRef`: objects of the caller, or null; never deleted here.
    BOOLEAN weakCompareAndSetVolatile(V *expectedValueRef, V *newValueRef)
    {
        return compareAndSet(expectedValueRef, newValueRef);
    }

    /// BORROW: `expectedValueRef`, `newValueRef`: objects of the caller, or null; never deleted here.
    BOOLEAN weakCompareAndSetAcquire(V *expectedValueRef, V *newValueRef)
    {
        return compareAndSet(expectedValueRef, newValueRef);
    }

    /// BORROW: `expectedValueRef`, `newValueRef`: objects of the caller, or null; never deleted here.
    BOOLEAN weakCompareAndSetRelease(V *expectedValueRef, V *newValueRef)
    {
        return compareAndSet(expectedValueRef, newValueRef);
    }

    /// BORROW: `expectedValueRef`, `newValueRef`: objects of the caller, or null; never deleted here.
    /// BORROW (return): object of the caller, or null; never deleted here.
    V *compareAndExchangeAcquire(V *expectedValueRef, V *newValueRef)
    {
        return compareAndExchange(expectedValueRef, newValueRef);
    }

    /// BORROW: `expectedValueRef`, `newValueRef`: objects of the caller, or null; never deleted here.
    /// BORROW (return): object of the caller, or null; never deleted here.
    V *compareAndExchangeRelease(V *expectedValueRef, V *newValueRef)
    {
        return compareAndExchange(expectedValueRef, newValueRef);
    }
};


#endif
