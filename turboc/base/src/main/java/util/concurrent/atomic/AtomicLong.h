#ifndef __ATOMIC_LONG__
#define __ATOMIC_LONG__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/concurrent/locks/ReentrantLock.h"


/**
Emulation of `java.util.concurrent.atomic.AtomicLong`. C++98 has no atomic
operations, so the value is protected by a lock. With it, the methods with a
mode of access of Java (`getAcquire`, `setRelease`...) do the same as `get`
and `set`, whose order is stronger than the one that they ask for.
*/
class AtomicLong {
private:
    ReentrantLock lock;
    long long value;

    AtomicLong(const AtomicLong &other);
    AtomicLong &operator=(const AtomicLong &other);

public:
    AtomicLong() : lock(), value(0) {}
    explicit AtomicLong(long long initialValue) : lock(), value(initialValue) {}

    long long get() const
    {
        // Locking changes the lock (no `mutable` in Turbo C++ 3.0)
        ((ReentrantLock *)&lock)->lock();
        long long result = value;
        ((ReentrantLock *)&lock)->unlock();
        return result;
    }

    void set(long long newValue)
    {
        lock.lock();
        value = newValue;
        lock.unlock();
    }

    long long getPlain() const { return get(); }
    long long getOpaque() const { return get(); }
    long long getAcquire() const { return get(); }
    void setPlain(long long newValue) { set(newValue); }
    void setOpaque(long long newValue) { set(newValue); }
    void setRelease(long long newValue) { set(newValue); }

    long long addAndGet(long long delta)
    {
        lock.lock();
        value += delta;
        long long result = value;
        lock.unlock();
        return result;
    }

    long long getAndSet(long long newValue)
    {
        lock.lock();
        long long previous = value;
        value = newValue;
        lock.unlock();
        return previous;
    }

    long long incrementAndGet()
    {
        lock.lock();
        value++;
        long long result = value;
        lock.unlock();
        return result;
    }

    long long decrementAndGet() { return addAndGet(-1); }
    long long getAndIncrement() { return getAndAdd(1); }

    long long getAndAdd(long long delta)
    {
        lock.lock();
        long long previous = value;
        value += delta;
        lock.unlock();
        return previous;
    }

    /**
    @return true if the value was the expected one, and so it changed
    */
    BOOLEAN compareAndSet(long long expectedValue, long long newValue)
    {
        lock.lock();
        BOOLEAN isExpected = value == expectedValue;
        if ( isExpected ) {
            value = newValue;
        }
        lock.unlock();
        return isExpected;
    }
};


#endif
