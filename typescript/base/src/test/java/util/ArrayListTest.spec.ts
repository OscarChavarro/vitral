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
});
