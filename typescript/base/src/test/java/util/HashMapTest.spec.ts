import { describe, expect, it } from "vitest";
import { String as JavaString } from "java/lang/String.js";
import { HashMap } from "java/util/HashMap.js";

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
});
