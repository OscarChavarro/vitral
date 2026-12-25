import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { HashSet } from "java/util/HashSet.js";
import { LinkedHashSet } from "java/util/LinkedHashSet.js";

describe("LinkedHashSetTest", () => {
    it("AddAllSaysWhetherTheSetChanged", () => {
        const set = new LinkedHashSet<number>([1]);
        expect(set.addAll([2, 1])).toBe(true);
        expect(set.addAll([2, 1])).toBe(false);
        expect([...set]).toEqual([1, 2]);
    });

    it("ContainsAllLooksForEveryElement", () => {
        const set = new LinkedHashSet<number>([1, 2]);
        expect(set.containsAll([])).toBe(true);
        expect(set.containsAll(new HashSet<number>([2]))).toBe(true);
        expect(set.containsAll([2, 3])).toBe(false);
    });

    it("EqualsAndHashCodeDoNotDependOnTheOrder", () => {
        const a = new LinkedHashSet<number>([1, 2]);
        const b = new HashSet<number>([2]);
        expect(a.equals(b)).toBe(false);
        b.add(1);
        expect(a.equals(b)).toBe(true);
        expect(a.hashCode()).toBe(3);
        expect(b.hashCode()).toBe(3);
        expect(a.equals([1, 2])).toBe(false);
    });

    it("NegativeCapacityThrows", () => {
        expect(() => new LinkedHashSet<number>(-1)).toThrow(IllegalArgumentException);
    });
});
