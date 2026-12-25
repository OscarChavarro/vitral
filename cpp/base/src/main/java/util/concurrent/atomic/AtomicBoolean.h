#ifndef __JAVA_ATOMIC_BOOLEAN__
#define __JAVA_ATOMIC_BOOLEAN__

namespace java {

/**
Emulation of `java.util.concurrent.atomic.AtomicBoolean`, over the atomic
builtins of the compiler: the methods without a mode in their name are
sequentially consistent, as the volatile variables of Java.
*/
class AtomicBoolean {
  private:
    bool value;

  public:
    AtomicBoolean() : value(false) {}

    explicit AtomicBoolean(bool initialValue) : value(initialValue) {}

    AtomicBoolean(const AtomicBoolean &) = delete;
    AtomicBoolean &operator=(const AtomicBoolean &) = delete;

    bool get() const { return __atomic_load_n(&value, __ATOMIC_SEQ_CST); }

    bool getPlain() const { return __atomic_load_n(&value, __ATOMIC_RELAXED); }

    bool getOpaque() const { return __atomic_load_n(&value, __ATOMIC_RELAXED); }

    bool getAcquire() const { return __atomic_load_n(&value, __ATOMIC_ACQUIRE); }

    void set(bool newValue) { __atomic_store_n(&value, newValue, __ATOMIC_SEQ_CST); }

    void setPlain(bool newValue) { __atomic_store_n(&value, newValue, __ATOMIC_RELAXED); }

    void setOpaque(bool newValue) { __atomic_store_n(&value, newValue, __ATOMIC_RELAXED); }

    void setRelease(bool newValue) { __atomic_store_n(&value, newValue, __ATOMIC_RELEASE); }

    void lazySet(bool newValue) { __atomic_store_n(&value, newValue, __ATOMIC_RELEASE); }

    bool getAndSet(bool newValue) { return __atomic_exchange_n(&value, newValue, __ATOMIC_SEQ_CST); }

    /** @return true if the value was the expected one, and then it is the new one */
    bool compareAndSet(bool expectedValue, bool newValue)
    {
        bool expected = expectedValue;
        return __atomic_compare_exchange_n(&value, &expected, newValue, false,
            __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    }

    bool weakCompareAndSetPlain(bool expectedValue, bool newValue)
    {
        bool expected = expectedValue;
        return __atomic_compare_exchange_n(&value, &expected, newValue, true,
            __ATOMIC_RELAXED, __ATOMIC_RELAXED);
    }

    bool weakCompareAndSetVolatile(bool expectedValue, bool newValue)
    {
        bool expected = expectedValue;
        return __atomic_compare_exchange_n(&value, &expected, newValue, true,
            __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    }

    bool weakCompareAndSetAcquire(bool expectedValue, bool newValue)
    {
        bool expected = expectedValue;
        return __atomic_compare_exchange_n(&value, &expected, newValue, true,
            __ATOMIC_ACQUIRE, __ATOMIC_ACQUIRE);
    }

    bool weakCompareAndSetRelease(bool expectedValue, bool newValue)
    {
        bool expected = expectedValue;
        return __atomic_compare_exchange_n(&value, &expected, newValue, true,
            __ATOMIC_RELEASE, __ATOMIC_RELAXED);
    }

    /** @return the value before the call, equal to the expected one if it was changed */
    bool compareAndExchange(bool expectedValue, bool newValue)
    {
        bool expected = expectedValue;
        __atomic_compare_exchange_n(&value, &expected, newValue, false,
            __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        return expected;
    }

    bool compareAndExchangeAcquire(bool expectedValue, bool newValue)
    {
        bool expected = expectedValue;
        __atomic_compare_exchange_n(&value, &expected, newValue, false,
            __ATOMIC_ACQUIRE, __ATOMIC_ACQUIRE);
        return expected;
    }

    bool compareAndExchangeRelease(bool expectedValue, bool newValue)
    {
        bool expected = expectedValue;
        __atomic_compare_exchange_n(&value, &expected, newValue, false,
            __ATOMIC_RELEASE, __ATOMIC_RELAXED);
        return expected;
    }
};

}

#endif
