import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { ConcurrentModificationException } from "java/util/ConcurrentModificationException.js";
import { HashMap } from "java/util/HashMap.js";
import { LinkedHashMap } from "java/util/LinkedHashMap.js";

// The expected results of this file were obtained from a JVM (JDK 17)
describe("LinkedHashMapTest", () => {
    it("IteratesInTheOrderOfInsertion", () => {
        const map = new LinkedHashMap<number, number>();
        for (let i = 0; i < 1000; i++) {
            map.put((i * 7919) % 100003, i);
        }
        expect(map.put(0, 5)).toBe(0);
        expect(map.keySet().slice(0, 3)).toEqual([0, 7919, 15838]);
        expect(map.values().slice(0, 3)).toEqual([5, 1, 2]);
        expect(map.size()).toBe(1000);
    });

    it("PutIfAbsentGivesThePreviousValueOrNull", () => {
        const map = new LinkedHashMap<string, number | null>();
        expect(map.putIfAbsent("b", 2)).toBe(undefined);
        expect(map.putIfAbsent("b", 9)).toBe(2);
        expect(map.get("b")).toBe(2);
        map.put("c", null);
        expect(map.putIfAbsent("c", 3)).toBe(undefined);
        expect(map.get("c")).toBe(3);
        expect(map.keySet()).toEqual(["b", "c"]);
    });

    it("ComputeIfAbsentGivesTheValueOfTheKey", () => {
        const map = new LinkedHashMap<number, number>();
        expect(map.computeIfAbsent(3, (key) => key * 10)).toBe(30);
        expect(map.computeIfAbsent(3, () => 7)).toBe(30);
        expect(map.computeIfAbsent(4, () => null)).toBe(undefined);
        expect(map.containsKey(4)).toBe(false);
        expect(() =>
            map.computeIfAbsent(5, (key) => {
                map.put(key + 1, 0);
                return key;
            }),
        ).toThrow(ConcurrentModificationException);
    });

    it("NegativeCapacityThrows", () => {
        expect(() => new LinkedHashMap<number, number>(-1)).toThrow(IllegalArgumentException);
    });

    it("EqualsAndHashCodeDoNotDependOnTheOrder", () => {
        const a = new LinkedHashMap<string, number>();
        const b = new HashMap<string, number>();
        expect(a.equals(b)).toBe(true);
        expect(a.hashCode()).toBe(0);
        a.put("a", 1);
        a.put("b", 2);
        b.put("b", 2);
        expect(a.equals(b)).toBe(false);
        b.put("a", 1);
        expect(a.equals(b)).toBe(true);
        expect(b.equals(a)).toBe(true);
        expect(a.hashCode()).toBe((97 ^ 1) + (98 ^ 2));
        expect(b.hashCode()).toBe(a.hashCode());
        b.put("a", 3);
        expect(a.equals(b)).toBe(false);
        expect(a.equals("a")).toBe(false);
    });

    it("RemovedKeyGoesToTheEndWhenItIsPutAgain", () => {
        const map = new LinkedHashMap<number, number>();
        map.put(1, 1);
        map.put(2, 2);
        map.put(3, 3);
        expect(map.remove(1)).toBe(1);
        expect(map.remove(1)).toBe(undefined);
        map.put(1, 4);
        expect(map.keySet()).toEqual([2, 3, 1]);
    });

    it("IteratorFailsWhenTheMapChanges", () => {
        const map = new LinkedHashMap<number, number>();
        map.put(1, 1);
        map.put(2, 2);
        const iterator = map[Symbol.iterator]();
        iterator.next();
        map.put(1, 5);
        map.put(3, 3);
        expect(() => iterator.next()).toThrow(ConcurrentModificationException);
    });
});
