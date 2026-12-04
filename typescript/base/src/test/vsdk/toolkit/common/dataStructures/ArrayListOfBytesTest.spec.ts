import { describe, expect, it } from "vitest";
import { ArrayListOfBytes } from "vsdk/toolkit/common/dataStructures/ArrayListOfBytes.js";

describe("ArrayListOfBytesTest", () => {
    it("preserves signed storage and ordering", () => {
        // Action
        const v = new ArrayListOfBytes(2);
        v.add(255);
        v.add(-2);
        v.add(4);

        // Assert
        expect([...v.getRawArray()]).toEqual([-1, -2, 4, 0]);

        // Action
        v.sort();

        // Assert
        expect([v.get(0), v.get(1), v.get(2)]).toEqual([-2, -1, 4]);

        // Action
        v.clean();

        // Assert
        expect(v.size()).toBe(0);
    });

    it("sorts lists of less than two elements", () => {
        // 1. Arrange
        const empty = new ArrayListOfBytes(4);
        const single = new ArrayListOfBytes(4);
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
