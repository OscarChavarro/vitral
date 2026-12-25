#ifndef __JAVA_ATOMIC_INTEGER__
#define __JAVA_ATOMIC_INTEGER__

namespace java {

/**
Emulation of `java.util.concurrent.atomic.AtomicInteger`, over the atomic
builtins of the compiler: the methods without a mode in their name are
sequentially consistent, as the volatile variables of Java.
*/
class AtomicInteger {
  private:
    int value;

  public:
    AtomicInteger() : value(0) {}

    explicit AtomicInteger(int initialValue) : value(initialValue) {}

    AtomicInteger(const AtomicInteger &) = delete;
    AtomicInteger &operator=(const AtomicInteger &) = delete;

    int get() const { return __atomic_load_n(&value, __ATOMIC_SEQ_CST); }

    int getPlain() const { return __atomic_load_n(&value, __ATOMIC_RELAXED); }

    int getOpaque() const { return __atomic_load_n(&value, __ATOMIC_RELAXED); }

    int getAcquire() const { return __atomic_load_n(&value, __ATOMIC_ACQUIRE); }

    void set(int newValue) { __atomic_store_n(&value, newValue, __ATOMIC_SEQ_CST); }

    void setPlain(int newValue) { __atomic_store_n(&value, newValue, __ATOMIC_RELAXED); }

    void setOpaque(int newValue) { __atomic_store_n(&value, newValue, __ATOMIC_RELAXED); }

    void setRelease(int newValue) { __atomic_store_n(&value, newValue, __ATOMIC_RELEASE); }

    void lazySet(int newValue) { __atomic_store_n(&value, newValue, __ATOMIC_RELEASE); }

    int getAndSet(int newValue) { return __atomic_exchange_n(&value, newValue, __ATOMIC_SEQ_CST); }

    /** @return true if the value was the expected one, and then it is the new one */
    bool compareAndSet(int expectedValue, int newValue)
    {
        int expected = expectedValue;
        return __atomic_compare_exchange_n(&value, &expected, newValue, false,
            __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    }

    bool weakCompareAndSetPlain(int expectedValue, int newValue)
    {
        int expected = expectedValue;
        return __atomic_compare_exchange_n(&value, &expected, newValue, true,
            __ATOMIC_RELAXED, __ATOMIC_RELAXED);
    }

    bool weakCompareAndSetVolatile(int expectedValue, int newValue)
    {
        int expected = expectedValue;
        return __atomic_compare_exchange_n(&value, &expected, newValue, true,
            __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    }

    bool weakCompareAndSetAcquire(int expectedValue, int newValue)
    {
        int expected = expectedValue;
        return __atomic_compare_exchange_n(&value, &expected, newValue, true,
            __ATOMIC_ACQUIRE, __ATOMIC_ACQUIRE);
    }

    bool weakCompareAndSetRelease(int expectedValue, int newValue)
    {
        int expected = expectedValue;
        return __atomic_compare_exchange_n(&value, &expected, newValue, true,
            __ATOMIC_RELEASE, __ATOMIC_RELAXED);
    }

    /** @return the value before the call, equal to the expected one if it was changed */
    int compareAndExchange(int expectedValue, int newValue)
    {
        int expected = expectedValue;
        __atomic_compare_exchange_n(&value, &expected, newValue, false,
            __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        return expected;
    }

    int compareAndExchangeAcquire(int expectedValue, int newValue)
    {
        int expected = expectedValue;
        __atomic_compare_exchange_n(&value, &expected, newValue, false,
            __ATOMIC_ACQUIRE, __ATOMIC_ACQUIRE);
        return expected;
    }

    int compareAndExchangeRelease(int expectedValue, int newValue)
    {
        int expected = expectedValue;
        __atomic_compare_exchange_n(&value, &expected, newValue, false,
            __ATOMIC_RELEASE, __ATOMIC_RELAXED);
        return expected;
    }

    int incrementAndGet() { return __atomic_add_fetch(&value, 1, __ATOMIC_SEQ_CST); }

    int decrementAndGet() { return __atomic_sub_fetch(&value, 1, __ATOMIC_SEQ_CST); }

    int addAndGet(int delta) { return __atomic_add_fetch(&value, delta, __ATOMIC_SEQ_CST); }

    int getAndIncrement() { return __atomic_fetch_add(&value, 1, __ATOMIC_SEQ_CST); }

    int getAndDecrement() { return __atomic_fetch_sub(&value, 1, __ATOMIC_SEQ_CST); }

    int getAndAdd(int delta) { return __atomic_fetch_add(&value, delta, __ATOMIC_SEQ_CST); }

    int intValue() const { return get(); }
};

}

#endif
