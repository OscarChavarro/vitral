import { describe, expect, it } from "vitest";
import { ArrayListOfLongs } from "vsdk/toolkit/common/dataStructures/ArrayListOfLongs.js";

describe("ArrayListOfLongsTest", () => {
    it("sorts exact bigint values", () => {
        // 1. Arrange
        const v = new ArrayListOfLongs(1);

        // Action
        [9007199254740993n, -4n, 2n].forEach((x) => v.add(x));

        // Assert
        v.sort();
        expect([v.get(0), v.get(1), v.get(2)]).toEqual([-4n, 2n, 9007199254740993n]);
    });

    it("sorts lists of less than two elements", () => {
        // 1. Arrange
        const empty = new ArrayListOfLongs(4);
        const single = new ArrayListOfLongs(4);
        single.add(7n);

        // Action
        empty.sort();
        single.sort();

        // Assert
        expect(empty.size()).toBe(0);
        expect(single.size()).toBe(1);
        expect(single.get(0)).toBe(7n);
    });
});
