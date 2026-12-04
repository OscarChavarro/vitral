import { describe, expect, it } from "vitest";
import { String as JavaString } from "java/lang/String.js";
import { ArrayList } from "java/util/ArrayList.js";
import { TreeMap } from "java/util/TreeMap.js";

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
});
