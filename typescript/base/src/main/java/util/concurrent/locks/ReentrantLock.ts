import { IllegalMonitorStateException } from "../../../lang/IllegalMonitorStateException.js";
import type { Condition } from "./Condition.js";
import { _LockCondition } from "./_LockCondition.js";

/**
Emulation of `java.util.concurrent.locks.ReentrantLock` for one thread.

The threads of JavaScript (workers) do not share objects, so the thread that
runs is the only one that can hold this lock: `lock` never waits, and the
functions that take turns in the event loop are the same thread. It does not
protect a sequence of steps with an `await` between them. `SharedLock` is the
lock that workers share.
*/
export class ReentrantLock {
    private holds = 0;

    /** @param fair only told by `isFair`: nobody waits for this lock */
    public constructor(private readonly fair: boolean = false) {}

    public lock(): void {
        this.holds++;
    }

    /** @return true: the lock is free or held by this thread */
    public tryLock(): boolean {
        this.holds++;
        return true;
    }

    /** @throws IllegalMonitorStateException when the lock is not held */
    public unlock(): void {
        if (this.holds === 0) {
            throw new IllegalMonitorStateException();
        }
        this.holds--;
    }

    /// OWN (return): new object; the caller owns it
    public newCondition(): Condition {
        return new _LockCondition(() => this.isHeldByCurrentThread());
    }

    public getHoldCount(): number {
        return this.holds;
    }

    public isHeldByCurrentThread(): boolean {
        return this.holds > 0;
    }

    public isLocked(): boolean {
        return this.holds > 0;
    }

    public isFair(): boolean {
        return this.fair;
    }
}
