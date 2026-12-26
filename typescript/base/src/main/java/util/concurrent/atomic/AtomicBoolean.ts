/** Emulation of `java.util.concurrent.atomic.AtomicBoolean`, for worker-isolated state (see `AtomicInteger`). */
export class AtomicBoolean {
    private value: boolean;

    public constructor(initialValue = false) {
        this.value = initialValue;
    }

    public get(): boolean {
        return this.value;
    }

    public set(value: boolean): void {
        this.value = value;
    }

    public lazySet(value: boolean): void {
        this.set(value);
    }

    public getPlain(): boolean {
        return this.get();
    }

    public getOpaque(): boolean {
        return this.get();
    }

    public getAcquire(): boolean {
        return this.get();
    }

    public setPlain(value: boolean): void {
        this.set(value);
    }

    public setOpaque(value: boolean): void {
        this.set(value);
    }

    public setRelease(value: boolean): void {
        this.set(value);
    }

    public getAndSet(value: boolean): boolean {
        const previous = this.value;
        this.value = value;
        return previous;
    }

    /** @return true if the value was the expected one, and then it is the new one */
    public compareAndSet(expected: boolean, update: boolean): boolean {
        return this.compareAndExchange(expected, update) === expected;
    }

    /** @return the value before the call, equal to the expected one if it was changed */
    public compareAndExchange(expected: boolean, update: boolean): boolean {
        const previous = this.value;
        if (previous === expected) {
            this.value = update;
        }
        return previous;
    }

    public weakCompareAndSetPlain(expected: boolean, update: boolean): boolean {
        return this.compareAndSet(expected, update);
    }

    public weakCompareAndSetVolatile(expected: boolean, update: boolean): boolean {
        return this.compareAndSet(expected, update);
    }

    public weakCompareAndSetAcquire(expected: boolean, update: boolean): boolean {
        return this.compareAndSet(expected, update);
    }

    public weakCompareAndSetRelease(expected: boolean, update: boolean): boolean {
        return this.compareAndSet(expected, update);
    }

    public compareAndExchangeAcquire(expected: boolean, update: boolean): boolean {
        return this.compareAndExchange(expected, update);
    }

    public compareAndExchangeRelease(expected: boolean, update: boolean): boolean {
        return this.compareAndExchange(expected, update);
    }

    public toString(): string {
        return this.value.toString();
    }
}
