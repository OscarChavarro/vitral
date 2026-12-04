import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import type { Iterator } from "java/util/Iterator.js";
import { NoSuchElementException } from "java/util/NoSuchElementException.js";
import { TreeSet } from "java/util/TreeSet.js";

describe("TreeSetTest", () => {
    it("IteratorFirstLastAndCopyToList", () => {
        // 1. Arrange
        const values = new TreeSet<number>();

        // Action
        const set = new TreeSet<number>();
        set.add(30);
        set.add(10);
        set.add(20);

        // Assert
        expect(set.first()).toBe(10);
        expect(set.last()).toBe(30);

        // 1. Arrange
        const iterator: Iterator<number> = set.iterator();
        let expected = 10;

        // Action / Assert
        while (iterator.hasNext()) {
            expect(iterator.next()).toBe(expected);
            expected += 10;
        }

        expect(() => iterator.next()).toThrow(NoSuchElementException);

        // Action
        values.add(2.5);
        values.add(-1.0);
        const list = new ArrayList<number>(values);

        const empty = new TreeSet<number>();

        // Assert
        expect(list.size()).toBe(2);
        expect(list.get(0)).toBe(-1.0);
        expect(list.get(1)).toBe(2.5);

        // Action / Assert
        expect(() => empty.first()).toThrow(NoSuchElementException);
    });
});
