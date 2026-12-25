#ifndef __JAVA_ATOMIC_REFERENCE__
#define __JAVA_ATOMIC_REFERENCE__

namespace java {

/**
Emulation of `java.util.concurrent.atomic.AtomicReference<V>`, over the atomic
builtins of the compiler: the methods without a mode in their name are
sequentially consistent, as the volatile variables of Java. The references are
pointers: the object is not owned.
*/
template <class V>
class AtomicReference {
  private:
    /// BORROW: object of the caller, or null; must outlive its place here; never deleted here.
    V *valueRef;

  public:
    AtomicReference() : valueRef(nullptr) {}

    /// BORROW: `initialValueRef`: object of the caller, or null; never deleted here.
    explicit AtomicReference(V *initialValueRef) : valueRef(initialValueRef) {}

    AtomicReference(const AtomicReference &) = delete;
    AtomicReference &operator=(const AtomicReference &) = delete;

    /// BORROW (return): object of the caller, or null; never deleted here.
    V *get() const { return __atomic_load_n(&valueRef, __ATOMIC_SEQ_CST); }

    /// BORROW (return): object of the caller, or null; never deleted here.
    V *getPlain() const { return __atomic_load_n(&valueRef, __ATOMIC_RELAXED); }

    /// BORROW (return): object of the caller, or null; never deleted here.
    V *getOpaque() const { return __atomic_load_n(&valueRef, __ATOMIC_RELAXED); }

    /// BORROW (return): object of the caller, or null; never deleted here.
    V *getAcquire() const { return __atomic_load_n(&valueRef, __ATOMIC_ACQUIRE); }

    /// BORROW: `newValueRef`: object of the caller, or null; never deleted here.
    void set(V *newValueRef) { __atomic_store_n(&valueRef, newValueRef, __ATOMIC_SEQ_CST); }

    /// BORROW: `newValueRef`: object of the caller, or null; never deleted here.
    void setPlain(V *newValueRef) { __atomic_store_n(&valueRef, newValueRef, __ATOMIC_RELAXED); }

    /// BORROW: `newValueRef`: object of the caller, or null; never deleted here.
    void setOpaque(V *newValueRef) { __atomic_store_n(&valueRef, newValueRef, __ATOMIC_RELAXED); }

    /// BORROW: `newValueRef`: object of the caller, or null; never deleted here.
    void setRelease(V *newValueRef) { __atomic_store_n(&valueRef, newValueRef, __ATOMIC_RELEASE); }

    /// BORROW: `newValueRef`: object of the caller, or null; never deleted here.
    void lazySet(V *newValueRef) { __atomic_store_n(&valueRef, newValueRef, __ATOMIC_RELEASE); }

    /// BORROW: `newValueRef`: object of the caller, or null; never deleted here.
    /// BORROW (return): object of the caller, or null; never deleted here.
    V *getAndSet(V *newValueRef) { return __atomic_exchange_n(&valueRef, newValueRef, __ATOMIC_SEQ_CST); }

    /** @return true if the value was the expected one, and then it is the new one */
    /// BORROW: `expectedValueRef`, `newValueRef`: object of the caller, or null; never deleted here.
    bool compareAndSet(V *expectedValueRef, V *newValueRef)
    {
        /// BORROW: parameter `expectedValueRef`, and then the value found; valid in this function.
        V *expectedRef = expectedValueRef;
        return __atomic_compare_exchange_n(&valueRef, &expectedRef, newValueRef, false,
            __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    }

    /// BORROW: `expectedValueRef`, `newValueRef`: object of the caller, or null; never deleted here.
    bool weakCompareAndSetPlain(V *expectedValueRef, V *newValueRef)
    {
        /// BORROW: parameter `expectedValueRef`, and then the value found; valid in this function.
        V *expectedRef = expectedValueRef;
        return __atomic_compare_exchange_n(&valueRef, &expectedRef, newValueRef, true,
            __ATOMIC_RELAXED, __ATOMIC_RELAXED);
    }

    /// BORROW: `expectedValueRef`, `newValueRef`: object of the caller, or null; never deleted here.
    bool weakCompareAndSetVolatile(V *expectedValueRef, V *newValueRef)
    {
        /// BORROW: parameter `expectedValueRef`, and then the value found; valid in this function.
        V *expectedRef = expectedValueRef;
        return __atomic_compare_exchange_n(&valueRef, &expectedRef, newValueRef, true,
            __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    }

    /// BORROW: `expectedValueRef`, `newValueRef`: object of the caller, or null; never deleted here.
    bool weakCompareAndSetAcquire(V *expectedValueRef, V *newValueRef)
    {
        /// BORROW: parameter `expectedValueRef`, and then the value found; valid in this function.
        V *expectedRef = expectedValueRef;
        return __atomic_compare_exchange_n(&valueRef, &expectedRef, newValueRef, true,
            __ATOMIC_ACQUIRE, __ATOMIC_ACQUIRE);
    }

    /// BORROW: `expectedValueRef`, `newValueRef`: object of the caller, or null; never deleted here.
    bool weakCompareAndSetRelease(V *expectedValueRef, V *newValueRef)
    {
        /// BORROW: parameter `expectedValueRef`, and then the value found; valid in this function.
        V *expectedRef = expectedValueRef;
        return __atomic_compare_exchange_n(&valueRef, &expectedRef, newValueRef, true,
            __ATOMIC_RELEASE, __ATOMIC_RELAXED);
    }

    /** @return the value before the call, equal to the expected one if it was changed */
    /// BORROW: `expectedValueRef`, `newValueRef`: object of the caller, or null; never deleted here.
    /// BORROW (return): object of the caller, or null; never deleted here.
    V *compareAndExchange(V *expectedValueRef, V *newValueRef)
    {
        /// BORROW: parameter `expectedValueRef`, and then the value found; valid in this function.
        V *expectedRef = expectedValueRef;
        __atomic_compare_exchange_n(&valueRef, &expectedRef, newValueRef, false,
            __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        return expectedRef;
    }

    /// BORROW: `expectedValueRef`, `newValueRef`: object of the caller, or null; never deleted here.
    /// BORROW (return): object of the caller, or null; never deleted here.
    V *compareAndExchangeAcquire(V *expectedValueRef, V *newValueRef)
    {
        /// BORROW: parameter `expectedValueRef`, and then the value found; valid in this function.
        V *expectedRef = expectedValueRef;
        __atomic_compare_exchange_n(&valueRef, &expectedRef, newValueRef, false,
            __ATOMIC_ACQUIRE, __ATOMIC_ACQUIRE);
        return expectedRef;
    }

    /// BORROW: `expectedValueRef`, `newValueRef`: object of the caller, or null; never deleted here.
    /// BORROW (return): object of the caller, or null; never deleted here.
    V *compareAndExchangeRelease(V *expectedValueRef, V *newValueRef)
    {
        /// BORROW: parameter `expectedValueRef`, and then the value found; valid in this function.
        V *expectedRef = expectedValueRef;
        __atomic_compare_exchange_n(&valueRef, &expectedRef, newValueRef, false,
            __ATOMIC_RELEASE, __ATOMIC_RELAXED);
        return expectedRef;
    }
};

}

#endif
