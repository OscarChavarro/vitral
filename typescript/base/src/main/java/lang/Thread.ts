import { IllegalArgumentException } from "./IllegalArgumentException.js";
import { type WorkerExecutor, type WorkerTransferValue } from "../concurrent/WorkerProtocol.js";
/** Worker-backed thread handle. Computation is supplied by a Web Worker executor, never a Node-only thread. */
export class Thread<TInput extends WorkerTransferValue, TResult extends WorkerTransferValue> {
    private result: Promise<TResult> | undefined;
    /// BORROW: `executorRef`: executor of the caller; must outlive this thread
    public constructor(
        private readonly executorRef: WorkerExecutor<TInput, TResult>,
        private readonly input: TInput,
    ) {}
    public start(): void {
        if (this.result !== undefined) throw new Error("Thread already started");
        this.result = this.executorRef.execute(this.input);
    }
    public join(): Promise<TResult> {
        if (this.result === undefined) throw new Error("Thread has not been started");
        return this.result;
    }
    /**
    `Thread.sleep(long)` and `Thread.sleep(long, int)`. JavaScript has no
    blocking sleep: the caller must `await` the promise. The timers take whole
    milliseconds, so, as in JDK 17, the nanoseconds are rounded up to one.
    @param millis time to wait, in milliseconds
    @param nanos nanoseconds to add, from 0 to 999999
    @throws IllegalArgumentException if any of them is out of its range
    */
    public static sleep(millis: number, nanos: number = 0): Promise<void> {
        if (millis < 0) throw new IllegalArgumentException("timeout value is negative");
        if (nanos < 0 || nanos > 999999) {
            throw new IllegalArgumentException("nanosecond timeout value out of range");
        }
        return Thread.delay(nanos > 0 ? millis + 1 : millis);
    }

    private static async delay(millis: number): Promise<void> {
        // A timer takes at most the largest int, and ends at once with more
        const longest = 2147483647;
        let left = millis;
        while (left > longest) {
            await new Promise<void>((resolve) => globalThis.setTimeout(resolve, longest));
            left -= longest;
        }
        await new Promise<void>((resolve) => globalThis.setTimeout(resolve, left));
    }

    public interrupt(): void {
        this.executorRef.terminate();
    }
}
