/**
Emulation of the `java.util.concurrent.locks.Condition` interface, as given by
`ReentrantLock.newCondition()`. As in Java, the lock must be held when calling
any of its methods.

The threads of JavaScript (workers) do not share these objects, so nobody can
signal a thread that waits. `SharedCondition` is the one that workers share.
*/
export interface Condition {
    /**
    In Java, waits for a signal. Here it would wait forever, so it throws.
    @throws IllegalMonitorStateException when the lock is not held
    @throws IllegalStateException when it is held
    */
    await(): void;

    /**
    Waits for a limited time. As no signal can arrive, it always waits the
    whole time, and blocks the thread meanwhile.
    @param nanosTimeout longest wait, in nanoseconds
    @return an estimate of the time left: a value <= 0
    @throws IllegalMonitorStateException when the lock is not held
    */
    awaitNanos(nanosTimeout: number): number;

    /** @throws IllegalMonitorStateException when the lock is not held */
    signal(): void;

    /** @throws IllegalMonitorStateException when the lock is not held */
    signalAll(): void;
}
