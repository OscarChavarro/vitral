import { describe, expect, it } from "vitest";
import { String as JavaString } from "java/lang/String.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Collections } from "java/util/Collections.js";
import type { Comparator } from "java/util/Comparator.js";
import { HashMap } from "java/util/HashMap.js";
import { Objects } from "java/util/Objects.js";

class Point {
    public constructor(public readonly x: number) {}

    public equals(other: Point): boolean {
        return this.x === other.x;
    }
}

describe("JdkObjectsTest", () => {
    it("EqualsUsesEqualsMethodOrIdentity", () => {
        expect(Objects.equals(new JavaString("a"), new JavaString("a"))).toBe(true);
        expect(Objects.equals(new JavaString("a"), new JavaString("b"))).toBe(false);
        expect(Objects.equals(new Point(3), new Point(3))).toBe(true);
        expect(Objects.equals(4, 4)).toBe(true);
        const value = { v: 1 };
        const other = { v: 1 };
        expect(Objects.equals(value, value)).toBe(true);
        expect(Objects.equals(value, other)).toBe(false);
    });
});

describe("JdkArrayListApiTest", () => {
    it("StringElementsAreComparedWithEquals", () => {
        const list = new ArrayList<JavaString>();
        list.add(new JavaString("one"));
        list.add(new JavaString("two"));
        expect(list.indexOf(new JavaString("two"))).toBe(1);
        expect(list.contains(new JavaString("one"))).toBe(true);
        expect(list.removeElement(new JavaString("one"))).toBe(true);
        expect(list.removeElement(new JavaString("one"))).toBe(false);
        expect(list.size()).toBe(1);
    });

    it("SortNullUsesCompareTo", () => {
        const list = new ArrayList<JavaString>();
        list.add(new JavaString("pear"));
        list.add(new JavaString("apple"));
        list.add(new JavaString("fig"));
        list.sort(null);
        expect(list.get(0).toString()).toBe("apple");
        expect(list.get(1).toString()).toBe("fig");
        expect(list.get(2).toString()).toBe("pear");
    });

    it("SortWithComparatorAndLambda", () => {
        class Descending implements Comparator<number> {
            public compare(a: number, b: number): number {
                return b - a;
            }
        }
        const list = new ArrayList<number>();
        list.add(2);
        list.add(5);
        list.add(1);
        list.sort(new Descending());
        expect(list.get(0)).toBe(5);
        expect(list.get(2)).toBe(1);
        list.sort({ compare: (a, b) => a - b });
        expect(list.get(0)).toBe(1);
        expect(list.get(2)).toBe(5);
    });
});

describe("JdkCollectionsApiTest", () => {
    it("SwapExchangesTwoPositions", () => {
        const list = new ArrayList<number>();
        list.add(1);
        list.add(2);
        list.add(3);
        Collections.swap(list, 0, 2);
        expect(list.get(0)).toBe(3);
        expect(list.get(2)).toBe(1);
    });
});

describe("JdkHashMapApiTest", () => {
    it("StringKeysAreComparedWithEquals", () => {
        const map = new HashMap<JavaString, number>();
        const key = new JavaString("key");
        map.put(key, 7);
        expect(map.containsKey(new JavaString("key"))).toBe(true);
        expect(map.get(new JavaString("key"))).toBe(7);
    });
});
