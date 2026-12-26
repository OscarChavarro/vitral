import { IllegalMonitorStateException } from "../../../lang/IllegalMonitorStateException.js";
import { IllegalStateException } from "../../../lang/IllegalStateException.js";
import { UnsupportedOperationException } from "../../../lang/UnsupportedOperationException.js";
import type { Condition } from "./Condition.js";
import { _LockCondition } from "./_LockCondition.js";

/** The holds of a `ReentrantReadWriteLock`, which its two locks share. */
class LockHolds {
    private readers = 0;
    private writers = 0;

    public getReaders(): number {
        return this.readers;
    }

    public setReaders(readers: number): void {
        this.readers = readers;
    }

    public getWriters(): number {
        return this.writers;
    }

    public setWriters(writers: number): void {
        this.writers = writers;
    }
}

/** Lock returned by `readLock()`. */
export class ReadLock {
    /** Protected in Java: only the lock makes it. */
    /// BORROW: `holdsRef`: part of the lock, which has this object too
    public constructor(private readonly holdsRef: LockHolds) {}

    public lock(): void {
        this.holdsRef.setReaders(this.holdsRef.getReaders() + 1);
    }

    /** @return true: only this thread can have the write lock */
    public tryLock(): boolean {
        this.lock();
        return true;
    }

    /** @throws IllegalMonitorStateException when the read lock is not held */
    public unlock(): void {
        if (this.holdsRef.getReaders() === 0) {
            throw new IllegalMonitorStateException("attempt to unlock read lock, not locked by current thread");
        }
        this.holdsRef.setReaders(this.holdsRef.getReaders() - 1);
    }

    /** @throws UnsupportedOperationException always, as in Java */
    public newCondition(): Condition {
        throw new UnsupportedOperationException();
    }
}

/** Lock returned by `writeLock()`. */
export class WriteLock {
    /** Protected in Java: only the lock makes it. */
    /// BORROW: `holdsRef`: part of the lock, which has this object too
    public constructor(private readonly holdsRef: LockHolds) {}

    /** @throws IllegalStateException when this thread only has the read lock: in Java it would wait for itself forever */
    public lock(): void {
        if (!this.tryLock()) {
            throw new IllegalStateException("The read lock is held by this thread: it would wait forever");
        }
    }

    /** @return false when this thread has the read lock and not the write one */
    public tryLock(): boolean {
        if (this.holdsRef.getReaders() > 0 && this.holdsRef.getWriters() === 0) {
            return false;
        }
        this.holdsRef.setWriters(this.holdsRef.getWriters() + 1);
        return true;
    }

    /** @throws IllegalMonitorStateException when the write lock is not held */
    public unlock(): void {
        if (this.holdsRef.getWriters() === 0) {
            throw new IllegalMonitorStateException();
        }
        this.holdsRef.setWriters(this.holdsRef.getWriters() - 1);
    }

    /// OWN (return): new object; the caller owns it
    public newCondition(): Condition {
        return new _LockCondition(() => this.isHeldByCurrentThread());
    }

    public isHeldByCurrentThread(): boolean {
        return this.holdsRef.getWriters() > 0;
    }

    public getHoldCount(): number {
        return this.holdsRef.getWriters();
    }
}

/**
Emulation of `java.util.concurrent.locks.ReentrantReadWriteLock` for one thread,
with the limits of `ReentrantLock`. As in Java, a thread that has the write lock
can take the read one, and then release the first; the contrary is not possible.
*/
export class ReentrantReadWriteLock {
    /// OWN: part of this object; released with it
    private readonly holds = new LockHolds();
    /// OWN: part of this object; released with it
    private readonly readerLock = new ReadLock(this.holds);
    /// OWN: part of this object; released with it
    private readonly writerLock = new WriteLock(this.holds);

    /** @param fair only told by `isFair`: nobody waits for this lock */
    public constructor(private readonly fair: boolean = false) {}

    /// BORROW (return): part of this object
    public readLock(): ReadLock {
        return this.readerLock;
    }

    /// BORROW (return): part of this object
    public writeLock(): WriteLock {
        return this.writerLock;
    }

    public getReadLockCount(): number {
        return this.holds.getReaders();
    }

    public getReadHoldCount(): number {
        return this.holds.getReaders();
    }

    public isWriteLocked(): boolean {
        return this.holds.getWriters() > 0;
    }

    public isWriteLockedByCurrentThread(): boolean {
        return this.holds.getWriters() > 0;
    }

    public getWriteHoldCount(): number {
        return this.holds.getWriters();
    }

    public isFair(): boolean {
        return this.fair;
    }
}
