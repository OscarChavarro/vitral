import { afterEach, describe, expect, it, vi } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { Thread } from "java/lang/Thread.js";

// The cases of cpp's `ThreadTest.cpp` about `sleep`, with the timers of the test
describe("ThreadTest", () => {
    afterEach(() => {
        vi.useRealTimers();
    });

    async function isAwakeAfter(milliseconds: number, sleep: () => Promise<void>): Promise<boolean> {
        vi.useFakeTimers();
        let awake = false;
        void sleep().then(() => {
            awake = true;
        });
        await vi.advanceTimersByTimeAsync(milliseconds);
        return awake;
    }

    it("SleepWaitsTheGivenTime", async () => {
        expect(await isAwakeAfter(4, () => Thread.sleep(5))).toBe(false);
        expect(await isAwakeAfter(5, () => Thread.sleep(5))).toBe(true);
    });

    it("SleepRoundsTheNanosecondsUp", async () => {
        expect(await isAwakeAfter(5, () => Thread.sleep(5, 1))).toBe(false);
        expect(await isAwakeAfter(6, () => Thread.sleep(5, 1))).toBe(true);
    });

    it("SleepWaitsMoreThanATimerTakes", async () => {
        const time = 2147483647 + 10;
        expect(await isAwakeAfter(time - 1, () => Thread.sleep(time))).toBe(false);
        expect(await isAwakeAfter(time, () => Thread.sleep(time))).toBe(true);
    });

    it("SleepRejectsTimesOutOfRange", () => {
        expect(() => Thread.sleep(-1)).toThrow(IllegalArgumentException);
        expect(() => Thread.sleep(0, -1)).toThrow(IllegalArgumentException);
        expect(() => Thread.sleep(0, 1000000)).toThrow(IllegalArgumentException);
    });
});
