#ifndef __ATOMIC_BOOLEAN__
#define __ATOMIC_BOOLEAN__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/concurrent/locks/ReentrantLock.h"


/**
Emulation of `java.util.concurrent.atomic.AtomicBoolean`, protected by a lock
and without the modes of access of Java (see `AtomicInteger`).
*/
class AtomicBoolean {
  private:
    ReentrantLock lock;
    BOOLEAN value;

    AtomicBoolean(const AtomicBoolean &other);
    AtomicBoolean &operator=(const AtomicBoolean &other);

  public:
    AtomicBoolean() : lock(), value(FALSE) {}
    explicit AtomicBoolean(BOOLEAN initialValue) : lock(), value(initialValue) {}

    BOOLEAN get() const
    {
        // Locking changes the lock (no `mutable` in Turbo C++ 3.0)
        ((ReentrantLock *)&lock)->lock();
        BOOLEAN result = value;
        ((ReentrantLock *)&lock)->unlock();
        return result;
    }

    void set(BOOLEAN newValue) { getAndSet(newValue); }

    BOOLEAN getAndSet(BOOLEAN newValue)
    {
        lock.lock();
        BOOLEAN result = value;
        value = newValue;
        lock.unlock();
        return result;
    }

    /**
    @return the value before the call, equal to the expected one if it was
    changed
    */
    BOOLEAN compareAndExchange(BOOLEAN expectedValue, BOOLEAN newValue)
    {
        lock.lock();
        BOOLEAN result = value;
        if ( !result == !expectedValue ) {
            value = newValue;
        }
        lock.unlock();
        return result;
    }

    /**
    @return true if the value was the expected one, and then it is the new one
    */
    BOOLEAN compareAndSet(BOOLEAN expectedValue, BOOLEAN newValue)
    {
        return !compareAndExchange(expectedValue, newValue) == !expectedValue;
    }
};


#endif
