import { describe, expect, it } from "vitest";
import { ArrayListOfInts } from "vsdk/toolkit/common/dataStructures/ArrayListOfInts.js";

describe("ArrayListOfIntsTest", () => {
    it("keeps integer semantics", () => {
        // 1. Arrange
        const v = new ArrayListOfInts(1);

        // Action
        [4, -3, 2].forEach((x) => v.add(x));
        v.set(0, 2 ** 32 + 1);

        // Assert
        v.sort();
        expect([v.get(0), v.get(1), v.get(2)]).toEqual([-3, 1, 2]);
    });

    it("sorts lists of less than two elements", () => {
        // 1. Arrange
        const empty = new ArrayListOfInts(4);
        const single = new ArrayListOfInts(4);
        single.add(7);

        // Action
        empty.sort();
        single.sort();

        // Assert
        expect(empty.size()).toBe(0);
        expect(single.size()).toBe(1);
        expect(single.get(0)).toBe(7);
    });
});
