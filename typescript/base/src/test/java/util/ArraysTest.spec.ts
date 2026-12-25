import { describe, expect, it } from "vitest";
import { ArrayIndexOutOfBoundsException } from "java/lang/ArrayIndexOutOfBoundsException.js";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { Arrays } from "java/util/Arrays.js";

describe("ArraysTest", () => {
    it("SortChangesOnlyTheRange", () => {
        const values = [5, 4, 3, 2, 1];
        Arrays.sort(values, 1, 4);
        expect(values).toEqual([5, 2, 3, 4, 1]);
        Arrays.sort(values);
        expect(values).toEqual([1, 2, 3, 4, 5]);
    });

    it("SortOfNumbersIsTheOneOfDoubleCompareTo", () => {
        const values = [NaN, 0, 2, -0, -1];
        Arrays.sort(values);
        expect(values).toEqual([-1, -0, 0, 2, NaN]);
    });

    it("SortWithAComparatorIsStable", () => {
        const values = Array.from({ length: 1000 }, (_, i) => ({ key: (i * 7919) % 100, place: i }));
        Arrays.sort(values, 0, values.length, { compare: (a, b) => a.key - b.key });
        for (let i = 1; i < values.length; i++) {
            const previous = values[i - 1]!;
            const current = values[i]!;
            expect(previous.key < current.key || (previous.key === current.key && previous.place < current.place)).toBe(
                true,
            );
        }
    });

    it("FillChangesOnlyTheRange", () => {
        const values = [1, 1, 1, 1];
        Arrays.fill(values, 1, 3, 7);
        expect(values).toEqual([1, 7, 7, 1]);
    });

    it("WrongRanges", () => {
        const values = [1, 2];
        expect(() => Arrays.sort(values, 2, 1)).toThrow(IllegalArgumentException);
        expect(() => Arrays.sort(values, 2, 1)).toThrow("fromIndex(2) > toIndex(1)");
        expect(() => Arrays.fill(values, -1, 1, 0)).toThrow(ArrayIndexOutOfBoundsException);
        expect(() => Arrays.fill(values, 0, 3, 0)).toThrow("Array index out of range: 3");
    });
});
