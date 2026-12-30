import { describe, expect, it } from "vitest";
import { String as JavaString } from "java/lang/String.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Random } from "java/util/Random.js";
import { TreeMap } from "java/util/TreeMap.js";
import type { _TreeMapNode } from "java/util/_TreeMapNode.js";

/**
@return the black entries of the ways from `nodeRef` down, or -1 when the part of the tree below it breaks a rule of the
red-black trees
*/
function blackHeight(nodeRef: _TreeMapNode | null, parentRef: _TreeMapNode | null): number {
    if (nodeRef === null) {
        return 0;
    }
    const left = blackHeight(nodeRef.getChild(true), nodeRef);
    const right = blackHeight(nodeRef.getChild(false), nodeRef);
    const isWrongRed = nodeRef.isRed() && (parentRef === null || parentRef.isRed());
    if (left < 0 || left !== right || nodeRef.getParent() !== parentRef || isWrongRed) {
        return -1;
    }
    return nodeRef.isRed() ? left : left + 1;
}

describe("TreeMapTest", () => {
    it("KeySetAndValuesFollowKeyOrder", () => {
        // Action
        const map = new TreeMap<JavaString, number>();
        map.put(new JavaString("b"), 2);
        map.put(new JavaString("c"), 3);
        map.put(new JavaString("a"), 1);

        // Assert
        const keys = new ArrayList<JavaString>(map.keySet());
        const values: number[] = map.values();
        expect(keys.size()).toBe(3);
        expect(keys.get(0).toString()).toBe("a");
        expect(keys.get(2).toString()).toBe("c");
        expect(values[0]).toBe(1);
        expect(values[2]).toBe(3);
        expect(map.get(new JavaString("b"))).toBe(2);
    });

    it("given_randomOperations_when_applied_then_theTreeIsBalancedAndHasTheSameKeys", () => {
        // Arrange
        const expected = new Map<number, number>();
        const random = new Random(42);
        const map = new TreeMap<number, number>();

        for (let i = 1; i <= 6000; i++) {
            // The map grows, and then goes empty
            const key = random.nextInt(150);
            const isPut = random.nextInt(10) < (i <= 3000 ? 7 : 2);

            // Act
            const previous = isPut ? map.put(key, i) : map.remove(key);

            // Assert
            expect(previous).toBe(expected.get(key));
            if (isPut) {
                expected.set(key, i);
            } else {
                expected.delete(key);
            }
            expect(map.size()).toBe(expected.size);
            expect(blackHeight(map._getTree().getRoot(), null)).toBeGreaterThanOrEqual(0);
            if (i % 100 === 0) {
                const keys = [...expected.keys()].sort((a, b) => a - b);
                expect([...map.keySet()]).toEqual(keys);
                expect(map.values()).toEqual(keys.map((k) => expected.get(k)));
            }
        }
    });

    it("given_aCopy_when_theMapChanges_then_theCopyDoesNot", () => {
        // Arrange
        const map = new TreeMap<number, number>();
        for (let key = 0; key < 100; key++) {
            map.put(key, 10 * key);
        }

        // Act
        const copy = new TreeMap<number, number>(map);
        for (let key = 0; key < 99; key++) {
            map.remove(key);
        }

        // Assert
        expect(map.values()).toEqual([990]);
        expect(copy.size()).toBe(100);
        expect(copy.get(37)).toBe(370);
        expect(blackHeight(copy._getTree().getRoot(), null)).toBeGreaterThanOrEqual(0);
        map.clear();
        expect(map.isEmpty()).toBe(true);
        expect(map.containsKey(99)).toBe(false);
    });

    it("given_decimalKeys_when_putting_then_theyHaveTheOrderOfDoubleCompareTo", () => {
        const map = new TreeMap<number, number>();

        map.put(0.0, 1);
        map.put(-0.0, 2);
        map.put(NaN, 3);
        map.put(1.0, 4);
        map.put(NaN, 5);

        expect(map.values()).toEqual([2, 1, 4, 5]);
    });
});
