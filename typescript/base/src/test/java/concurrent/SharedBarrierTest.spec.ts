import { describe, expect, it } from "vitest";
import { SharedBarrier } from "java/concurrent/SharedBarrier.js";
import { SharedMemorySupport } from "java/concurrent/SharedMemorySupport.js";

describe("SharedBarrierTest", () => {
    it("given one party when arriving then the barrier action runs and the generation advances", () => {
        // 1. Arrange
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
        // 1. Arrange
        const words: Int32Array = SharedMemorySupport.newWords(3);
        const barrier: SharedBarrier = new SharedBarrier(words, 0, 1, 2, 5, 2);

        // Action
        Atomics.store(words, 2, 1);

        // Assert
        expect(barrier.hasFailed()).toBe(true);

        // Action
        const isArrived = barrier.arrive(null);

        // Assert
        expect(isArrived).toBe(false);
    });
});
