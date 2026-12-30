import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { ConcurrentModificationException } from "java/util/ConcurrentModificationException.js";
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

    it("given_aSet_when_elementsAreRemoved_then_theOtherOnesKeepTheirOrder", () => {
        // Arrange
        const set = new TreeSet<number>();
        for (let i = 0; i < 100; i++) {
            expect(set.add((i * 37) % 100)).toBe(true);
        }
        const copy = new TreeSet<number>(set);

        // Act
        for (let i = 0; i < 100; i += 2) {
            expect(set.remove(i)).toBe(true);
            expect(set.remove(i)).toBe(false);
        }

        // Assert
        expect([...set]).toEqual(Array.from({ length: 50 }, (_, i) => 2 * i + 1));
        expect(set.last()).toBe(99);
        expect(copy.size()).toBe(100);
        expect(set.equals(copy)).toBe(false);
        for (let i = 0; i < 100; i += 2) {
            set.add(i);
        }
        expect(set.equals(copy)).toBe(true);
    });

    it("given_anIterator_when_theSetChanges_then_nextThrows", () => {
        const set = new TreeSet<number>([1, 2]);
        const iterator = set.iterator();

        set.add(3);

        expect(() => iterator.next()).toThrow(ConcurrentModificationException);
    });
});
