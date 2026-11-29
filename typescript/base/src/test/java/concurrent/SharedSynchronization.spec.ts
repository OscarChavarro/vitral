import { describe, expect, it } from "vitest";
import { SharedBarrier } from "java/concurrent/SharedBarrier.js";
import { SharedCondition } from "java/concurrent/SharedCondition.js";
import { SharedCounter } from "java/concurrent/SharedCounter.js";
import { SharedLock } from "java/concurrent/SharedLock.js";
import { SharedMemorySupport } from "java/concurrent/SharedMemorySupport.js";

// One thread only; the cross-thread behaviour is tested in
// fs/src/test/java/concurrent/SharedSynchronizationWorkers.spec.ts

describe("SharedMemorySupport", () => {
    it("given Node when asked then shared memory is available", () => {
        expect(SharedMemorySupport.isAvailable()).toBe(true);
        expect(SharedMemorySupport.newWords(4)).toHaveLength(4);
        expect(SharedMemorySupport.newWords(4).buffer).toBeInstanceOf(SharedArrayBuffer);
    });

    it("given a growable buffer when ensuring a length then it grows up to its maximum", () => {
        // Arrange
        const view: Float64Array = new Float64Array(SharedMemorySupport.newBuffer(8 * 4, 8 * 100));

        // Action / Assert
        expect(SharedMemorySupport.ensureLength(view, 3)).toBe(true);
        expect(view).toHaveLength(4);
        expect(SharedMemorySupport.ensureLength(view, 5)).toBe(true);
        expect(view.length).toBeGreaterThanOrEqual(5);
        expect(SharedMemorySupport.ensureLength(view, 101)).toBe(false);
        expect(SharedMemorySupport.ensureLength(view, 100)).toBe(true);
        expect(view).toHaveLength(100);
    });

    it("given a fixed buffer when ensuring a larger length then it reports it can not", () => {
        const view: Int32Array = new Int32Array(new SharedArrayBuffer(16));
        expect(SharedMemorySupport.ensureLength(view, 4)).toBe(true);
        expect(SharedMemorySupport.ensureLength(view, 5)).toBe(false);
    });
});

describe("SharedLock and SharedCondition", () => {
    it("given a free lock when locking then it is taken until unlocked", () => {
        // Arrange
        const words: Int32Array = SharedMemorySupport.newWords(2);
        const lock: SharedLock = new SharedLock(words, 0);

        // Action / Assert
        lock.lock();
        expect(lock.tryLock()).toBe(false);
        lock.unlock();
        expect(lock.tryLock()).toBe(true);
        lock.unlock();
        expect(words[0]).toBe(0);
    });

    it("given a condition when awaiting without signal then it returns with the lock after the period", () => {
        // Arrange
        const words: Int32Array = SharedMemorySupport.newWords(2);
        const lock: SharedLock = new SharedLock(words, 0, 5);
        const condition: SharedCondition = new SharedCondition(words, 1, lock, 5);

        // Action
        lock.lock();
        condition.await();

        // Assert
        expect(lock.tryLock()).toBe(false);
        lock.unlock();
        condition.signal();
        condition.signalAll();
        expect(words[1]).toBe(2);
    });
});

describe("SharedCounter", () => {
    it("given a counter when operated then it behaves as an atomic integer", () => {
        const counter: SharedCounter = new SharedCounter(SharedMemorySupport.newWords(1), 0);
        expect(counter.getAndAdd(4)).toBe(0);
        expect(counter.incrementAndGet()).toBe(5);
        expect(counter.decrementAndGet()).toBe(4);
        expect(counter.compareAndSet(3, 9)).toBe(false);
        expect(counter.compareAndSet(4, 9)).toBe(true);
        expect(counter.get()).toBe(9);
        counter.set(-1);
        expect(counter.get()).toBe(-1);
    });
});

describe("SharedBarrier", () => {
    it("given one party when arriving then the barrier action runs and the generation advances", () => {
        // Arrange
        const words: Int32Array = SharedMemorySupport.newWords(3);
        const barrier: SharedBarrier = new SharedBarrier(words, 0, 1, 1, 5, 2);
        let actions = 0;

        // Action
        const first: boolean = barrier.arrive(() => actions++);
        const second: boolean = barrier.arrive(null);

        // Assert
        expect(first && second).toBe(true);
        expect(actions).toBe(1);
        expect(words[0]).toBe(0);
        expect(words[1]).toBe(2);
    });

    it("given a failed party when waiting then arrive answers false", () => {
        // Arrange
        const words: Int32Array = SharedMemorySupport.newWords(3);
        const barrier: SharedBarrier = new SharedBarrier(words, 0, 1, 2, 5, 2);
        Atomics.store(words, 2, 1);

        // Action / Assert
        expect(barrier.hasFailed()).toBe(true);
        expect(barrier.arrive(null)).toBe(false);
    });
});
