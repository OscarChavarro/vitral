import type { SharedLock } from "./SharedLock.js";

/**
A condition variable over one word of shared memory, tied to a `SharedLock`:
the counterpart, between JavaScript workers, of Java's `Condition`.

The word is a sequence number that every signal increments; a thread that
waits sleeps until the sequence changes (or the wait period ends), so a
signal given between its unlock and its sleep is not lost. As in Java,
`await` may return without a signal, and callers test their predicate in a
loop.
*/
export class SharedCondition {
    /**
    @param words shared words; the same memory in every worker
    @param index position of the sequence word
    @param lockRef the lock that protects the predicate of the condition
    @param waitMilliseconds longest period of one wait
    */
    /// BORROW: `lockRef`: lock of the caller; must outlive this condition
    public constructor(
        private readonly words: Int32Array,
        private readonly index: number,
        private readonly lockRef: SharedLock,
        private readonly waitMilliseconds: number,
    ) {}

    /** Called with the lock taken: releases it while waiting, and takes it again */
    public await(): void {
        const sequence: number = Atomics.load(this.words, this.index);
        this.lockRef.unlock();
        Atomics.wait(this.words, this.index, sequence, this.waitMilliseconds);
        this.lockRef.lock();
    }

    /**
    As `await`, for a limited time (Java's `Condition.awaitNanos`)
    @param nanosTimeout longest wait, in nanoseconds
    @return an estimate of the time left, or a value <= 0 if it ended
    */
    public awaitNanos(nanosTimeout: number): number {
        if (nanosTimeout <= 0) {
            return 0;
        }
        const start: number = performance.now();
        const sequence: number = Atomics.load(this.words, this.index);
        this.lockRef.unlock();
        Atomics.wait(this.words, this.index, sequence, Math.min(nanosTimeout / 1_000_000, this.waitMilliseconds));
        this.lockRef.lock();
        return nanosTimeout - (performance.now() - start) * 1_000_000;
    }

    /** Wakes one waiting thread */
    public signal(): void {
        Atomics.add(this.words, this.index, 1);
        Atomics.notify(this.words, this.index, 1);
    }

    /** Wakes every waiting thread */
    public signalAll(): void {
        Atomics.add(this.words, this.index, 1);
        Atomics.notify(this.words, this.index);
    }

    /** Wakes every waiting thread without signaling (i.e. to make them see a failure) */
    public wakeAll(): void {
        Atomics.notify(this.words, this.index);
    }
}
