import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { String as JavaString } from "java/lang/String.js";
import { ConcurrentModificationException } from "java/util/ConcurrentModificationException.js";
import { HashMap } from "java/util/HashMap.js";
import { HashSet } from "java/util/HashSet.js";
import { LinkedHashMap } from "java/util/LinkedHashMap.js";
import { LinkedHashSet } from "java/util/LinkedHashSet.js";

/** One of 64 strings that have the same hash code: "Aa" and "BB" are equal in it. */
function collidingKey(index: number): string {
    let key = "";
    for (let bit = 0; bit < 6; bit++) {
        key += ((index >> bit) & 1) === 0 ? "Aa" : "BB";
    }
    return key;
}

/** Key without a natural order. */
class Point {
    private readonly x: number;
    private readonly y: number;

    public constructor(x: number, y: number) {
        this.x = x;
        this.y = y;
    }

    public hashCode(): number {
        return this.x;
    }

    /// BORROW: `other`: valid during the call
    public equals(other: unknown): boolean {
        return other instanceof Point && this.x === other.x && this.y === other.y;
    }
}

// The expected orders of this file were obtained from a JVM (JDK 17)
describe("HashMapTest", () => {
    it("StringKeysAreComparedWithEquals", () => {
        // 1. Arrange
        const map = new HashMap<JavaString, number>();
        const key = new JavaString("key");
        map.put(key, 7);

        // Action
        const containsKey = map.containsKey(new JavaString("key"));

        // Assert
        expect(containsKey).toBe(true);
        expect(map.get(new JavaString("key"))).toBe(7);
    });

    it("StringKeysAreIteratedInTheOrderOfTheJdk", () => {
        // 1. Arrange
        const map = new HashMap<string | null, number>();

        // Action
        for (let i = 0; i < 20; i++) {
            map.put("k" + i, i);
        }
        map.put("\u00e9", 1);
        map.put("\ud83d\ude00", 1);
        map.put(null, 1);

        // Assert
        expect(map.keySet().join(" ")).toBe(
            " k0 k1 k2 k3 k4 \u00e9 k5 k11 k6 k10 k7 k13 k8 k12 k9 k15 k14 k17 k16 k19 k18 \ud83d\ude00",
        );
        expect(map.get(null)).toBe(1);
    });

    it("TreeBinsAreIteratedInTheOrderOfTheJdk", () => {
        // 1. Arrange
        const map = new HashMap<string, number>();
        const indexes = (): number[] =>
            map.keySet().map((key) => {
                let index = 0;
                for (let bit = 0; bit < 6; bit++) {
                    index |= key.charAt(2 * bit) === "B" ? 1 << bit : 0;
                }
                return index;
            });

        // Action
        for (let i = 0; i < 24; i++) {
            map.put(collidingKey((i * 29) % 64), i);
        }
        const full = indexes();
        for (let i = 0; i < 24; i += 3) {
            map.remove(collidingKey((i * 29) % 64));
        }
        const reduced = indexes();
        for (let i = 1; i < 24; i += 3) {
            map.remove(collidingKey((i * 29) % 64));
        }
        for (let i = 2; i < 12; i += 3) {
            map.remove(collidingKey((i * 29) % 64));
        }
        const small = indexes();

        // Assert
        expect(full).toEqual([
            58, 0, 16, 29, 23, 63, 52, 4, 17, 46, 33, 62, 22, 11, 39, 27, 51, 40, 5, 45, 57, 34, 10, 28,
        ]);
        expect(reduced).toEqual([58, 16, 29, 63, 52, 4, 17, 62, 22, 11, 39, 27, 40, 45, 57, 34]);
        expect(small).toEqual([45, 4, 22, 27]);
        expect(map.size()).toBe(4);
        expect(map.get(collidingKey(45))).toBe(17);
        expect(map.get(collidingKey(0))).toBeUndefined();
    });

    it("IntegerKeysAreIteratedInTheOrderOfTheJdk", () => {
        // 1. Arrange
        const map = new HashMap<number, number>();
        const key = (i: number): number => (i < 14 ? (i - 4) * 4096 + i : i << 16);

        // Action
        for (let i = 0; i < 14; i++) {
            map.put(key(i), i);
        }
        const added = map.keySet();
        for (let i = 14; i < 60; i++) {
            map.put(key(i), i);
        }
        for (let i = 0; i < 60; i++) {
            if (i % 4 !== 1) {
                map.remove(key(i));
            }
        }

        // Assert
        expect(added).toEqual([
            4, 4101, 8198, 12295, 16392, 20489, 24586, 28683, 32780, 36877, -4093, -8190, -12287, -16384,
        ]);
        expect(map.keySet()).toEqual([
            4101, 20489, 36877, 1114112, 1376256, 1638400, 1900544, 2162688, 2424832, 2686976, 2949120, 3211264,
            3473408, 3735552, -12287,
        ]);
    });

    it("DoubleAndLongKeysAreIteratedInTheOrderOfTheJdk", () => {
        // 1. Arrange
        const doubles = new HashMap<number, number>();
        const longs = new HashMap<number, number>();
        const bigLongs = new HashMap<bigint, number>();

        // Action
        for (let i = 1; i < 14; i++) {
            if (i !== 7) {
                doubles.put(i / 7, i);
            }
        }
        doubles.put(NaN, 0);
        for (let i = 0; i < 12; i++) {
            const key = (i - 6) * 2 ** 32 * 3 + i * i;
            longs.put(key, i);
            bigLongs.put(BigInt(key), i);
        }

        // Assert
        expect(doubles.values()).toEqual([11, 5, 9, 6, 2, 8, 10, 0, 3, 12, 1, 4, 13]);
        expect(doubles.get(NaN)).toBe(0);
        expect(longs.values()).toEqual([0, 3, 7, 6, 4, 8, 11, 9, 10, 5, 1, 2]);
        expect(bigLongs.values()).toEqual(longs.values());
    });

    it("TheCapacityDecidesTheOrderAsInTheJdk", () => {
        // 1. Arrange
        const orderWithCapacity = (capacity: number): number[] => {
            const map = new HashMap<number, number>(capacity);
            map.put(8, 0);
            map.put(16, 0);
            map.put(1, 0);
            return map.keySet();
        };
        const twelve = new HashMap<number, number>();
        twelve.put(16, 0);
        for (let i = 0; i < 11; i++) {
            twelve.put(i, 0);
        }
        const cleared = new HashMap<number, number>();
        for (let i = 0; i < 30; i++) {
            cleared.put(i, i);
        }

        // Action
        const copy = new HashMap<number, number>(twelve);
        cleared.clear();
        cleared.put(16, 0);
        cleared.put(1, 0);

        // Assert
        expect(orderWithCapacity(0)).toEqual([8, 16, 1]);
        expect(orderWithCapacity(5)).toEqual([8, 16, 1]);
        expect(orderWithCapacity(16)).toEqual([16, 1, 8]);
        expect(orderWithCapacity(17)).toEqual([1, 8, 16]);
        expect(twelve.keySet()).toEqual([16, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10]);
        expect(copy.keySet()).toEqual([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 16]);
        expect(cleared.keySet()).toEqual([1, 16]);
        expect(() => new HashMap<number, number>(-1)).toThrow(IllegalArgumentException);
        expect(() => new HashMap<number, number>(-1)).toThrow("Illegal initial capacity: -1");
    });

    it("CollidingKeysWithoutNaturalOrderAreFound", () => {
        // 1. Arrange
        const map = new HashMap<Point, number>();

        // Action
        for (let i = 0; i < 200; i++) {
            map.put(new Point(i % 3, i), i);
        }
        for (let i = 0; i < 200; i += 2) {
            map.remove(new Point(i % 3, i));
        }

        // Assert
        expect(map.size()).toBe(100);
        for (let i = 0; i < 200; i++) {
            expect(map.get(new Point(i % 3, i))).toBe(i % 2 === 0 ? undefined : i);
        }
        expect(map.put(new Point(1, 1), -1)).toBe(1);
        expect(map.size()).toBe(100);
    });

    it("AnIterationThatFindsTheMapModifiedThrows", () => {
        // 1. Arrange
        const map = new HashMap<number, number>();
        map.put(1, 1);
        map.put(2, 2);

        // Action
        for (const entry of map) {
            map.put(entry.key, 10 * entry.value);
        }
        const removeWhileIterating = (): void => {
            for (const entry of map) {
                map.remove(entry.key);
            }
        };

        // Assert
        expect(map.values()).toEqual([10, 20]);
        expect(removeWhileIterating).toThrow(ConcurrentModificationException);
        // As in Java, the last element does not find the modification
        expect(removeWhileIterating).not.toThrow();
        expect(map.isEmpty()).toBe(true);
    });

    it("LinkedHashMapIteratesInInsertionOrder", () => {
        // 1. Arrange
        const map = new LinkedHashMap<string, number>();
        for (let i = 23; i >= 0; i--) {
            map.put(collidingKey(i), i);
        }

        // Action
        for (let i = 0; i < 24; i++) {
            if (i % 5 !== 0) {
                map.remove(collidingKey(i));
            }
        }
        map.put(collidingKey(20), 200);
        map.put("last", 1);
        const copy = new LinkedHashMap<string, number>(map);
        map.clear();
        map.put("b", 1);
        map.put("a", 2);

        // Assert
        expect(copy.values()).toEqual([200, 15, 10, 5, 0, 1]);
        expect(copy.get(collidingKey(10))).toBe(10);
        expect(map.keySet()).toEqual(["b", "a"]);
    });

    it("SetsIterateInTheOrderOfTheirMaps", () => {
        // 1. Arrange
        const values = [16, 33, 2, 16, 1];

        // Action
        const set = new HashSet<number>(values);
        const linkedSet = new LinkedHashSet<number>(values);
        const added = set.add(2);
        const removed = set.remove(16);

        // Assert
        expect(added).toBe(false);
        expect(removed).toBe(true);
        expect(set.remove(16)).toBe(false);
        expect(Array.from(set)).toEqual([33, 1, 2]);
        expect(set.contains(33)).toBe(true);
        expect(set.size()).toBe(3);
        expect(Array.from(linkedSet)).toEqual([16, 33, 2, 1]);
    });
});
