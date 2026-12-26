/**
Emulation of `java.util.concurrent.atomic.AtomicInteger`, for worker-isolated
state as `AtomicLong`: a function runs to its end, so nothing else changes the
value meanwhile, and the methods with a mode of access (`getAcquire`,
`weakCompareAndSetPlain`...) do the same as the ones without it. The number
wraps as a Java `int`.
*/
export class AtomicInteger {
    private value: number;

    public constructor(initialValue = 0) {
        this.value = initialValue | 0;
    }

    public get(): number {
        return this.value;
    }

    public set(value: number): void {
        this.value = value | 0;
    }

    public lazySet(value: number): void {
        this.set(value);
    }

    public getPlain(): number {
        return this.get();
    }

    public getOpaque(): number {
        return this.get();
    }

    public getAcquire(): number {
        return this.get();
    }

    public setPlain(value: number): void {
        this.set(value);
    }

    public setOpaque(value: number): void {
        this.set(value);
    }

    public setRelease(value: number): void {
        this.set(value);
    }

    public getAndSet(value: number): number {
        const previous = this.value;
        this.set(value);
        return previous;
    }

    /** @return true if the value was the expected one, and then it is the new one */
    public compareAndSet(expected: number, update: number): boolean {
        return this.compareAndExchange(expected, update) === (expected | 0);
    }

    /** @return the value before the call, equal to the expected one if it was changed */
    public compareAndExchange(expected: number, update: number): number {
        const previous = this.value;
        if (previous === (expected | 0)) {
            this.set(update);
        }
        return previous;
    }

    public weakCompareAndSetPlain(expected: number, update: number): boolean {
        return this.compareAndSet(expected, update);
    }

    public weakCompareAndSetVolatile(expected: number, update: number): boolean {
        return this.compareAndSet(expected, update);
    }

    public weakCompareAndSetAcquire(expected: number, update: number): boolean {
        return this.compareAndSet(expected, update);
    }

    public weakCompareAndSetRelease(expected: number, update: number): boolean {
        return this.compareAndSet(expected, update);
    }

    public compareAndExchangeAcquire(expected: number, update: number): number {
        return this.compareAndExchange(expected, update);
    }

    public compareAndExchangeRelease(expected: number, update: number): number {
        return this.compareAndExchange(expected, update);
    }

    public getAndIncrement(): number {
        return this.getAndAdd(1);
    }

    public getAndDecrement(): number {
        return this.getAndAdd(-1);
    }

    public incrementAndGet(): number {
        return this.addAndGet(1);
    }

    public decrementAndGet(): number {
        return this.addAndGet(-1);
    }

    public getAndAdd(delta: number): number {
        const previous = this.value;
        this.set(previous + delta);
        return previous;
    }

    public addAndGet(delta: number): number {
        this.set(this.value + delta);
        return this.value;
    }

    public intValue(): number {
        return this.value;
    }

    public toString(): string {
        return this.value.toString();
    }
}
