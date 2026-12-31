import { describe, expect, it } from "vitest";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { NullPointerException } from "java/lang/NullPointerException.js";
import { IntConsumer } from "java/util/function/IntConsumer.js";
import { IntStream } from "java/util/stream/IntStream.js";

// The expected values are those of the JDK 17
describe("IntStreamTest", () => {
    it("ALoopSeesEachNumberOnce", () => {
        const numbers: number[] = [];
        IntStream.range(-2, 3).forEach((i) => void numbers.push(i));
        expect(numbers).toEqual([-2, -1, 0, 1, 2]);
        const parallelNumbers: number[] = [];
        IntStream.range(0, 100)
            .parallel()
            .forEach({ accept: (i) => void parallelNumbers.push(i) });
        expect(parallelNumbers.sort((a, b) => a - b)).toEqual(Array.from({ length: 100 }, (_, i) => i));
    });

    it("AnEmptyOrInvertedRangeCallsNothing", () => {
        let calls = 0;
        IntStream.range(4, 4)
            .parallel()
            .forEach(() => void calls++);
        IntStream.range(4, -4).forEach(() => void calls++);
        expect(calls).toBe(0);
    });

    it("TheLoopsCanBeNested", () => {
        let calls = 0;
        IntStream.range(0, 10)
            .parallel()
            .forEach(() =>
                IntStream.range(0, 20)
                    .parallel()
                    .forEach(() => void calls++),
            );
        expect(calls).toBe(200);
    });

    it("TheExceptionOfTheActionReachesTheCaller", () => {
        const problem = new IllegalStateException("m");
        expect(() =>
            IntStream.range(0, 10)
                .parallel()
                .forEach((i) => {
                    if (i === 3) throw problem;
                }),
        ).toThrow(problem);
    });

    it("AStreamKeepsItsLastModeAndIsUsedOnce", () => {
        const stream = IntStream.range(0, 3);
        expect(stream.isParallel()).toBe(false);
        expect(stream.parallel().isParallel()).toBe(true);
        expect(stream.parallel().sequential().isParallel()).toBe(false);
        expect(() => stream.forEach(null as never)).toThrow(NullPointerException);
        const consumer = IntConsumer.of(() => {});
        stream.forEach(consumer);
        expect(() => stream.forEach(consumer)).toThrow(IllegalStateException);
    });
});
