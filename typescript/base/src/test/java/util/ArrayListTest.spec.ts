import { describe, expect, it } from "vitest";
import { String as JavaString } from "java/lang/String.js";
import { ArrayList } from "java/util/ArrayList.js";
import type { Comparator } from "java/util/Comparator.js";

describe("ArrayListTest", () => {
    it("StringElementsAreComparedWithEquals", () => {
        // 1. Arrange
        const list = new ArrayList<JavaString>();
        list.add(new JavaString("one"));
        list.add(new JavaString("two"));

        // Action
        const index = list.indexOf(new JavaString("two"));
        const isContained = list.contains(new JavaString("one"));
        const isFirstRemoved = list.removeElement(new JavaString("one"));
        const isSecondRemoved = list.removeElement(new JavaString("one"));

        // Assert
        expect(index).toBe(1);
        expect(isContained).toBe(true);
        expect(isFirstRemoved).toBe(true);
        expect(isSecondRemoved).toBe(false);
        expect(list.size()).toBe(1);
    });

    it("SortNullUsesCompareTo", () => {
        // 1. Arrange
        const list = new ArrayList<JavaString>();
        list.add(new JavaString("pear"));
        list.add(new JavaString("apple"));
        list.add(new JavaString("fig"));

        // Action
        list.sort(null);

        // Assert
        expect(list.get(0).toString()).toBe("apple");
        expect(list.get(1).toString()).toBe("fig");
        expect(list.get(2).toString()).toBe("pear");
    });

    it("SortWithComparatorAndLambda", () => {
        // 1. Arrange
        class Descending implements Comparator<number> {
            public compare(a: number, b: number): number {
                return b - a;
            }
        }
        const list = new ArrayList<number>();
        list.add(2);
        list.add(5);
        list.add(1);

        // Action
        list.sort(new Descending());

        // Assert
        expect(list.get(0)).toBe(5);
        expect(list.get(2)).toBe(1);

        // Action
        list.sort({ compare: (a, b) => a - b });

        // Assert
        expect(list.get(0)).toBe(1);
        expect(list.get(2)).toBe(5);
    });

    it("AddAllKeepsTheOrderGrowsAndCopiesItselfRepeatedly", () => {
        // 1. Arrange: the chars of C++ as strings of one character
        const list = new ArrayList<string>();
        list.add("a");
        list.add("b");
        list.add("c");
        const other = new ArrayList<string>();
        for (let i = 0; i < 1000; i++) {
            other.add(String.fromCharCode("0".charCodeAt(0) + (i % 10)));
        }
        const empty = new ArrayList<string>();

        // Action
        const changedByOther = list.addAll(other);
        const changedByEmpty = list.addAll(empty);
        const doubled = new ArrayList<string>();
        doubled.add("x");
        doubled.add("y");
        doubled.add("z");
        for (let i = 0; i < 5; i++) {
            doubled.addAll(doubled);
        }

        // Assert
        expect(changedByOther).toBe(true);
        expect(changedByEmpty).toBe(false);
        expect(list.size()).toBe(1003);
        expect(list.get(2)).toBe("c");
        for (let i = 0; i < 1000; i++) {
            expect(list.get(3 + i)).toBe(String.fromCharCode("0".charCodeAt(0) + (i % 10)));
        }
        expect(doubled.size()).toBe(96);
        for (let i = 0; i < 96; i++) {
            expect(doubled.get(i)).toBe(String.fromCharCode("x".charCodeAt(0) + (i % 3)));
        }
    });

    it("AddAllOfStringsCopiesEachElement", () => {
        // 1. Arrange
        const list = new ArrayList<JavaString>();
        list.add(new JavaString("first"));
        const other = new ArrayList<JavaString>();
        other.add(new JavaString("second"));

        // Action
        list.addAll(other);
        list.addAll(list);
        other.set(0, new JavaString("changed"));

        // Assert
        expect(list.size()).toBe(4);
        expect(list.get(1).equals("second")).toBe(true);
        expect(list.get(2).equals("first")).toBe(true);
        expect(list.get(3).equals("second")).toBe(true);
    });

    it("AddAllAtAnIndexInsertsInOrderAndCopiesItself", () => {
        // 1. Arrange
        const list = new ArrayList<number>([0, 1, 2]);
        const other = new ArrayList<number>([8, 9]);
        const itself = new ArrayList<number>([0, 1, 2]);

        // Action
        const changedInside = list.addAll(1, other);
        const changedAtStart = list.addAll(0, other);
        const changedAtEnd = list.addAll(list.size(), other);
        const changedByEmpty = list.addAll(2, new ArrayList<number>());
        const changedByItself = itself.addAll(1, itself);

        // Assert: the results of JDK 17
        expect([changedInside, changedAtStart, changedAtEnd, changedByEmpty, changedByItself]).toEqual([
            true,
            true,
            true,
            false,
            true,
        ]);
        expect(list.toArray()).toEqual([8, 9, 0, 8, 9, 1, 2, 8, 9]);
        expect(itself.toArray()).toEqual([0, 0, 1, 2, 1, 2]);
    });

    it("AddAllOutOfRangeThrowsAndLeavesTheListUnchanged", () => {
        // 1. Arrange
        const list = new ArrayList<number>([0, 1, 2]);

        // Action and assert
        expect(() => list.addAll(-1, list)).toThrow("Index: -1, Size: 3");
        expect(() => list.addAll(4, new ArrayList<number>())).toThrow("Index: 4, Size: 3");
        expect(list.size()).toBe(3);
    });
});
