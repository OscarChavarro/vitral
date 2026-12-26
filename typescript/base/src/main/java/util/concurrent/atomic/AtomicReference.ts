/**
Emulation of `java.util.concurrent.atomic.AtomicReference<V>`, for
worker-isolated state (see `AtomicInteger`). As in Java, the references are
compared by identity.
*/
export class AtomicReference<V> {
    /// BORROW: value of the caller, or null
    private valueRef: V | null;

    /// BORROW: `initialValueRef`: kept in attribute `valueRef`
    public constructor(initialValueRef: V | null = null) {
        this.valueRef = initialValueRef;
    }

    /// BORROW (return): value of the caller, or null
    public get(): V | null {
        return this.valueRef;
    }

    /// BORROW: `valueRef`: kept in attribute `valueRef`
    public set(valueRef: V | null): void {
        this.valueRef = valueRef;
    }

    /// BORROW: `valueRef`: kept in attribute `valueRef`
    public lazySet(valueRef: V | null): void {
        this.set(valueRef);
    }

    /// BORROW (return): value of the caller, or null
    public getPlain(): V | null {
        return this.get();
    }

    /// BORROW (return): value of the caller, or null
    public getOpaque(): V | null {
        return this.get();
    }

    /// BORROW (return): value of the caller, or null
    public getAcquire(): V | null {
        return this.get();
    }

    /// BORROW: `valueRef`: kept in attribute `valueRef`
    public setPlain(valueRef: V | null): void {
        this.set(valueRef);
    }

    /// BORROW: `valueRef`: kept in attribute `valueRef`
    public setOpaque(valueRef: V | null): void {
        this.set(valueRef);
    }

    /// BORROW: `valueRef`: kept in attribute `valueRef`
    public setRelease(valueRef: V | null): void {
        this.set(valueRef);
    }

    /// BORROW: `valueRef`: kept in attribute `valueRef`
    /// BORROW (return): value of the caller, or null
    public getAndSet(valueRef: V | null): V | null {
        /// BORROW: old value of attribute `valueRef`; valid in this function
        const previousRef = this.valueRef;
        this.valueRef = valueRef;
        return previousRef;
    }

    /** @return true if the value was the expected one, and then it is the new one */
    /// BORROW: `expectedRef`: only compared
    /// BORROW: `updateRef`: kept in attribute `valueRef`
    public compareAndSet(expectedRef: V | null, updateRef: V | null): boolean {
        return this.compareAndExchange(expectedRef, updateRef) === expectedRef;
    }

    /** @return the value before the call, equal to the expected one if it was changed */
    /// BORROW: `expectedRef`: only compared
    /// BORROW: `updateRef`: kept in attribute `valueRef`
    /// BORROW (return): value of the caller, or null
    public compareAndExchange(expectedRef: V | null, updateRef: V | null): V | null {
        /// BORROW: old value of attribute `valueRef`; valid in this function
        const previousRef = this.valueRef;
        if (previousRef === expectedRef) {
            this.valueRef = updateRef;
        }
        return previousRef;
    }

    /// BORROW: `expectedRef`: only compared
    /// BORROW: `updateRef`: kept in attribute `valueRef`
    public weakCompareAndSetPlain(expectedRef: V | null, updateRef: V | null): boolean {
        return this.compareAndSet(expectedRef, updateRef);
    }

    /// BORROW: `expectedRef`: only compared
    /// BORROW: `updateRef`: kept in attribute `valueRef`
    public weakCompareAndSetVolatile(expectedRef: V | null, updateRef: V | null): boolean {
        return this.compareAndSet(expectedRef, updateRef);
    }

    /// BORROW: `expectedRef`: only compared
    /// BORROW: `updateRef`: kept in attribute `valueRef`
    public weakCompareAndSetAcquire(expectedRef: V | null, updateRef: V | null): boolean {
        return this.compareAndSet(expectedRef, updateRef);
    }

    /// BORROW: `expectedRef`: only compared
    /// BORROW: `updateRef`: kept in attribute `valueRef`
    public weakCompareAndSetRelease(expectedRef: V | null, updateRef: V | null): boolean {
        return this.compareAndSet(expectedRef, updateRef);
    }

    /// BORROW: `expectedRef`: only compared
    /// BORROW: `updateRef`: kept in attribute `valueRef`
    /// BORROW (return): value of the caller, or null
    public compareAndExchangeAcquire(expectedRef: V | null, updateRef: V | null): V | null {
        return this.compareAndExchange(expectedRef, updateRef);
    }

    /// BORROW: `expectedRef`: only compared
    /// BORROW: `updateRef`: kept in attribute `valueRef`
    /// BORROW (return): value of the caller, or null
    public compareAndExchangeRelease(expectedRef: V | null, updateRef: V | null): V | null {
        return this.compareAndExchange(expectedRef, updateRef);
    }
}
