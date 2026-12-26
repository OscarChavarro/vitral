#ifndef __ATOMIC_INTEGER__
#define __ATOMIC_INTEGER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/Objects.h"
#include "java/util/concurrent/locks/ReentrantLock.h"


/**
Emulation of `java.util.concurrent.atomic.AtomicInteger`. C++98 has no atomic
operations, so the value is protected by a lock, as in `AtomicLong`.

C++ port notes: the value is a `long`, as `int` has 16 bits in Turbo C++ 3.0,
and wraps as the 32 bits of Java. With the lock, the methods with a mode of
access of Java (`getAcquire`, `weakCompareAndSetPlain`...) do the same as the
ones without it, whose order is stronger than the one that they ask for, and
the weak ones never fail without a reason.
*/
class AtomicInteger {
  private:
    ReentrantLock lock;
    long value;

    AtomicInteger(const AtomicInteger &other);
    AtomicInteger &operator=(const AtomicInteger &other);

  public:
    AtomicInteger() : lock(), value(0) {}
    explicit AtomicInteger(long initialValue) : lock(), value(initialValue) {}

    long get() const
    {
        // Locking changes the lock (no `mutable` in Turbo C++ 3.0)
        ((ReentrantLock *)&lock)->lock();
        long result = value;
        ((ReentrantLock *)&lock)->unlock();
        return result;
    }

    void set(long newValue) { getAndSet(newValue); }

    long getPlain() const { return get(); }
    long getOpaque() const { return get(); }
    long getAcquire() const { return get(); }
    void setPlain(long newValue) { set(newValue); }
    void setOpaque(long newValue) { set(newValue); }
    void setRelease(long newValue) { set(newValue); }
    void lazySet(long newValue) { set(newValue); }

    long getAndSet(long newValue)
    {
        lock.lock();
        long result = value;
        value = newValue;
        lock.unlock();
        return result;
    }

    /**
    @return the value before the call, equal to the expected one if it was
    changed
    */
    long compareAndExchange(long expectedValue, long newValue)
    {
        lock.lock();
        long result = value;
        if ( result == expectedValue ) {
            value = newValue;
        }
        lock.unlock();
        return result;
    }

    /**
    @return true if the value was the expected one, and then it is the new one
    */
    BOOLEAN compareAndSet(long expectedValue, long newValue)
    {
        return compareAndExchange(expectedValue, newValue) == expectedValue;
    }

    BOOLEAN weakCompareAndSetPlain(long expectedValue, long newValue)
    {
        return compareAndSet(expectedValue, newValue);
    }

    BOOLEAN weakCompareAndSetVolatile(long expectedValue, long newValue)
    {
        return compareAndSet(expectedValue, newValue);
    }

    BOOLEAN weakCompareAndSetAcquire(long expectedValue, long newValue)
    {
        return compareAndSet(expectedValue, newValue);
    }

    BOOLEAN weakCompareAndSetRelease(long expectedValue, long newValue)
    {
        return compareAndSet(expectedValue, newValue);
    }

    long compareAndExchangeAcquire(long expectedValue, long newValue)
    {
        return compareAndExchange(expectedValue, newValue);
    }

    long compareAndExchangeRelease(long expectedValue, long newValue)
    {
        return compareAndExchange(expectedValue, newValue);
    }

    long getAndAdd(long delta)
    {
        lock.lock();
        long result = value;
        value = vsdkJavaInt((unsigned long)result + (unsigned long)delta);
        lock.unlock();
        return result;
    }

    long addAndGet(long delta)
    {
        return vsdkJavaInt((unsigned long)getAndAdd(delta) + (unsigned long)delta);
    }

    long getAndIncrement() { return getAndAdd(1); }
    long getAndDecrement() { return getAndAdd(-1); }
    long incrementAndGet() { return addAndGet(1); }
    long decrementAndGet() { return addAndGet(-1); }
    long intValue() const { return get(); }
};


#endif
