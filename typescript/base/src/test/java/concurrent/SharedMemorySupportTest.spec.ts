import { describe, expect, it } from "vitest";
import { SharedMemorySupport } from "java/concurrent/SharedMemorySupport.js";

// One thread only; the cross-thread behaviour is tested in
// fs/src/test/java/concurrent/SharedSynchronizationWorkersTest.spec.ts
describe("SharedMemorySupportTest", () => {
    it("given Node when asked then shared memory is available", () => {
        // Action
        const firstWords = SharedMemorySupport.newWords(4);
        const secondWords = SharedMemorySupport.newWords(4);

        // Assert
        expect(SharedMemorySupport.isAvailable()).toBe(true);
        expect(firstWords).toHaveLength(4);
        expect(secondWords.buffer).toBeInstanceOf(SharedArrayBuffer);
    });

    it("given a growable buffer when ensuring a length then it grows up to its maximum", () => {
        // Action
        const view: Float64Array = new Float64Array(SharedMemorySupport.newBuffer(8 * 4, 8 * 100));
        const isFirstLongEnough = SharedMemorySupport.ensureLength(view, 3);

        // Assert
        expect(isFirstLongEnough).toBe(true);
        expect(view).toHaveLength(4);

        // Action
        const isSecondLongEnough = SharedMemorySupport.ensureLength(view, 5);

        // Assert
        expect(isSecondLongEnough).toBe(true);
        expect(view.length).toBeGreaterThanOrEqual(5);

        // Action
        const isThirdLongEnough = SharedMemorySupport.ensureLength(view, 101);
        const isFourthLongEnough = SharedMemorySupport.ensureLength(view, 100);

        // Assert
        expect(isThirdLongEnough).toBe(false);
        expect(isFourthLongEnough).toBe(true);
        expect(view).toHaveLength(100);
    });

    it("given a fixed buffer when ensuring a larger length then it reports it can not", () => {
        // 1. Arrange
        const view: Int32Array = new Int32Array(new SharedArrayBuffer(16));

        // Action
        const isFirstLongEnough = SharedMemorySupport.ensureLength(view, 4);
        const isSecondLongEnough = SharedMemorySupport.ensureLength(view, 5);

        // Assert
        expect(isFirstLongEnough).toBe(true);
        expect(isSecondLongEnough).toBe(false);
    });
});
