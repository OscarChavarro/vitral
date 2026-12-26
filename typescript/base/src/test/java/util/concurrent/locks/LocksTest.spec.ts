import { describe, expect, it } from "vitest";
import { IllegalMonitorStateException } from "java/lang/IllegalMonitorStateException.js";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { UnsupportedOperationException } from "java/lang/UnsupportedOperationException.js";
import { ReentrantLock } from "java/util/concurrent/locks/ReentrantLock.js";
import { ReentrantReadWriteLock } from "java/util/concurrent/locks/ReentrantReadWriteLock.js";

describe("LocksTest", () => {
    it("ReentrantLockCountsItsHolds", () => {
        const lock = new ReentrantLock();
        expect(() => lock.unlock()).toThrow(IllegalMonitorStateException);
        lock.lock();
        expect(lock.tryLock()).toBe(true);
        expect(lock.getHoldCount()).toBe(2);
        lock.unlock();
        expect(lock.isLocked() && lock.isHeldByCurrentThread()).toBe(true);
        lock.unlock();
        expect(lock.isLocked()).toBe(false);
        expect(lock.isFair()).toBe(false);
        expect(new ReentrantLock(true).isFair()).toBe(true);
    });

    it("ConditionNeedsTheLock", () => {
        const lock = new ReentrantLock();
        const condition = lock.newCondition();
        expect(() => condition.await()).toThrow(IllegalMonitorStateException);
        expect(() => condition.awaitNanos(-1)).toThrow(IllegalMonitorStateException);
        expect(() => condition.signal()).toThrow(IllegalMonitorStateException);
        expect(() => condition.signalAll()).toThrow(IllegalMonitorStateException);
    });

    it("ConditionWaitsOnlyForALimitedTime", () => {
        const lock = new ReentrantLock();
        const condition = lock.newCondition();
        lock.lock();
        condition.signal();
        condition.signalAll();
        expect(() => condition.await()).toThrow(IllegalStateException);
        const start = performance.now();
        expect(condition.awaitNanos(20_000_000)).toBeLessThanOrEqual(0);
        expect(performance.now() - start).toBeGreaterThanOrEqual(20);
        expect(condition.awaitNanos(-5)).toBeLessThanOrEqual(0);
        expect(lock.getHoldCount()).toBe(1);
    });

    it("AWriterCanBecomeAReader", () => {
        const lock = new ReentrantReadWriteLock();
        lock.writeLock().lock();
        lock.readLock().lock();
        expect(lock.writeLock().tryLock()).toBe(true);
        expect([lock.getReadLockCount(), lock.getReadHoldCount(), lock.getWriteHoldCount()]).toEqual([1, 1, 2]);
        lock.writeLock().unlock();
        lock.writeLock().unlock();
        expect(lock.isWriteLocked()).toBe(false);
        expect(lock.getReadLockCount()).toBe(1);
    });

    it("AReaderCanNotBecomeAWriter", () => {
        const lock = new ReentrantReadWriteLock();
        expect(lock.readLock().tryLock()).toBe(true);
        expect(lock.writeLock().tryLock()).toBe(false);
        // Java waits forever here
        expect(() => lock.writeLock().lock()).toThrow(IllegalStateException);
        lock.readLock().unlock();
        lock.writeLock().lock();
        expect(lock.isWriteLockedByCurrentThread() && lock.writeLock().isHeldByCurrentThread()).toBe(true);
        expect(lock.writeLock().getHoldCount()).toBe(1);
    });

    it("ReadWriteLockErrors", () => {
        const lock = new ReentrantReadWriteLock();
        expect(() => lock.readLock().unlock()).toThrow(
            new IllegalMonitorStateException("attempt to unlock read lock, not locked by current thread"),
        );
        expect(() => lock.writeLock().unlock()).toThrow(IllegalMonitorStateException);
        expect(() => lock.readLock().newCondition()).toThrow(UnsupportedOperationException);
        expect(() => lock.writeLock().newCondition().signal()).toThrow(IllegalMonitorStateException);
    });
});
