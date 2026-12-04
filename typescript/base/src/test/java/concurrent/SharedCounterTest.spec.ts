import { describe, expect, it } from "vitest";
import { SharedCounter } from "java/concurrent/SharedCounter.js";
import { SharedMemorySupport } from "java/concurrent/SharedMemorySupport.js";

describe("SharedCounterTest", () => {
    it("given a counter when operated then it behaves as an atomic integer", () => {
        // 1. Arrange
        const counter: SharedCounter = new SharedCounter(SharedMemorySupport.newWords(1), 0);

        // Action
        const previousValue = counter.getAndAdd(4);
        const incremented = counter.incrementAndGet();
        const decremented = counter.decrementAndGet();
        const isFirstSet = counter.compareAndSet(3, 9);
        const isSecondSet = counter.compareAndSet(4, 9);

        // Assert
        expect(previousValue).toBe(0);
        expect(incremented).toBe(5);
        expect(decremented).toBe(4);
        expect(isFirstSet).toBe(false);
        expect(isSecondSet).toBe(true);
        expect(counter.get()).toBe(9);

        // Action
        counter.set(-1);

        // Assert
        expect(counter.get()).toBe(-1);
    });
});
