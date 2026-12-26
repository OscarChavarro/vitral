import { describe, expect, it } from "vitest";
import { SharedCondition } from "java/concurrent/SharedCondition.js";
import { SharedLock } from "java/concurrent/SharedLock.js";
import { SharedMemorySupport } from "java/concurrent/SharedMemorySupport.js";

describe("SharedLockTest", () => {
    it("given a free lock when locking then it is taken until unlocked", () => {
        // 1. Arrange
        const words: Int32Array = SharedMemorySupport.newWords(2);
        const lock: SharedLock = new SharedLock(words, 0);

        // Action
        lock.lock();
        const isFirstLocked = lock.tryLock();
        lock.unlock();
        const isSecondLocked = lock.tryLock();
        lock.unlock();

        // Assert
        expect(isFirstLocked).toBe(false);
        expect(isSecondLocked).toBe(true);
        expect(words[0]).toBe(0);
    });

    it("given a condition when awaiting without signal then it returns with the lock after the period", () => {
        // 1. Arrange
        const words: Int32Array = SharedMemorySupport.newWords(2);
        const lock: SharedLock = new SharedLock(words, 0, 5);
        const condition: SharedCondition = new SharedCondition(words, 1, lock, 5);

        lock.lock();
        condition.await();

        // Action
        const isLocked = lock.tryLock();
        lock.unlock();
        condition.signal();
        condition.signalAll();

        // Assert
        expect(isLocked).toBe(false);
        expect(words[1]).toBe(2);
    });

    it("given_aConditionWithoutSignal_when_awaitedForATime_then_theTimeEnds", () => {
        // 1. Arrange
        const words: Int32Array = SharedMemorySupport.newWords(2);
        const lock: SharedLock = new SharedLock(words, 0, 5);
        const condition: SharedCondition = new SharedCondition(words, 1, lock, 1000);
        let left = 20_000_000;

        // Action
        lock.lock();
        while (left > 0) {
            left = condition.awaitNanos(left);
        }
        lock.unlock();

        // Assert
        expect(left).toBeLessThanOrEqual(0);
    });
});
