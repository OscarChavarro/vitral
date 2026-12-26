import { IllegalMonitorStateException } from "../../../lang/IllegalMonitorStateException.js";
import { IllegalStateException } from "../../../lang/IllegalStateException.js";
import type { Condition } from "./Condition.js";

/** The condition of a lock that only one thread can see (internal to the locks of this package). */
export class _LockCondition implements Condition {
    private static readonly NANOS_PER_MILLISECOND = 1_000_000;

    /** @param isHeld tells whether the lock of this condition is held */
    public constructor(private readonly isHeld: () => boolean) {}

    private requireHeld(): void {
        if (!this.isHeld()) {
            throw new IllegalMonitorStateException();
        }
    }

    public await(): void {
        this.requireHeld();
        throw new IllegalStateException("No other thread can signal this condition: it would wait forever");
    }

    public awaitNanos(nanosTimeout: number): number {
        this.requireHeld();
        if (nanosTimeout <= 0) {
            return nanosTimeout;
        }
        const start = performance.now();
        const milliseconds = nanosTimeout / _LockCondition.NANOS_PER_MILLISECOND;
        _LockCondition.sleep(milliseconds);
        let elapsed = performance.now() - start;
        while (elapsed < milliseconds) {
            elapsed = performance.now() - start;
        }
        return Math.min(0, nanosTimeout - elapsed * _LockCondition.NANOS_PER_MILLISECOND);
    }

    /** Sleeps where the platform lets a thread block; elsewhere it returns at once, and the caller loops. */
    private static sleep(milliseconds: number): void {
        try {
            Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, milliseconds);
        } catch {
            // The main thread of a browser, or a page without shared memory
        }
    }

    public signal(): void {
        this.requireHeld();
    }

    public signalAll(): void {
        this.requireHeld();
    }
}
