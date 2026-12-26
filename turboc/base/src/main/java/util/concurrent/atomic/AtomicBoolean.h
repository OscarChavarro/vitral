#ifndef __ATOMIC_BOOLEAN__
#define __ATOMIC_BOOLEAN__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/concurrent/locks/ReentrantLock.h"


/**
Emulation of `java.util.concurrent.atomic.AtomicBoolean`, protected by a lock,
with which all the modes of access of Java are the same (see `AtomicInteger`).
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

    BOOLEAN getPlain() const { return get(); }
    BOOLEAN getOpaque() const { return get(); }
    BOOLEAN getAcquire() const { return get(); }
    void setPlain(BOOLEAN newValue) { set(newValue); }
    void setOpaque(BOOLEAN newValue) { set(newValue); }
    void setRelease(BOOLEAN newValue) { set(newValue); }
    void lazySet(BOOLEAN newValue) { set(newValue); }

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

    BOOLEAN weakCompareAndSetPlain(BOOLEAN expectedValue, BOOLEAN newValue)
    {
        return compareAndSet(expectedValue, newValue);
    }

    BOOLEAN weakCompareAndSetVolatile(BOOLEAN expectedValue, BOOLEAN newValue)
    {
        return compareAndSet(expectedValue, newValue);
    }

    BOOLEAN weakCompareAndSetAcquire(BOOLEAN expectedValue, BOOLEAN newValue)
    {
        return compareAndSet(expectedValue, newValue);
    }

    BOOLEAN weakCompareAndSetRelease(BOOLEAN expectedValue, BOOLEAN newValue)
    {
        return compareAndSet(expectedValue, newValue);
    }

    BOOLEAN compareAndExchangeAcquire(BOOLEAN expectedValue, BOOLEAN newValue)
    {
        return compareAndExchange(expectedValue, newValue);
    }

    BOOLEAN compareAndExchangeRelease(BOOLEAN expectedValue, BOOLEAN newValue)
    {
        return compareAndExchange(expectedValue, newValue);
    }
};


#endif
