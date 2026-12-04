import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Collections } from "java/util/Collections.js";

describe("JdkCollectionsApiTest", () => {
    it("SwapExchangesTwoPositions", () => {
        // 1. Arrange
        const list = new ArrayList<number>();
        list.add(1);
        list.add(2);
        list.add(3);

        // Action
        Collections.swap(list, 0, 2);

        // Assert
        expect(list.get(0)).toBe(3);
        expect(list.get(2)).toBe(1);
    });
});
