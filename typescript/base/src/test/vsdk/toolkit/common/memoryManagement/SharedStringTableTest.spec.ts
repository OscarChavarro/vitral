import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { SharedArrayAllocator } from "vsdk/toolkit/common/memoryManagement/SharedArrayAllocator.js";
import { SharedRegion } from "vsdk/toolkit/common/memoryManagement/SharedRegion.js";
import { SharedStringTable } from "vsdk/toolkit/common/memoryManagement/SharedStringTable.js";

function newSharedAllocator(): SharedArrayAllocator {
    return new SharedArrayAllocator(new SharedRegion(1 << 16));
}

describe("SharedStringTableTest", () => {
    it("given strings when they are added then an attached table reads them, interned ones once", () => {
        // 1. Arrange
        const strings: SharedStringTable = new SharedStringTable(newSharedAllocator(), 1, 4);

        const ids: number[] = ["cube", "pared norte", "λ-patch ✓", ""].map((s) => strings.add(s));

        // Action
        const interned: number[] = [strings.intern("x"), strings.intern("x")];
        const attached: SharedStringTable = SharedStringTable.attach(structuredClone(strings.describe()));

        // Assert
        expect(ids).toEqual([0, 1, 2, 3]);
        expect(interned).toEqual([4, 4]);
        expect(attached.size()).toBe(5);
        expect(attached.get(2)).toBe("λ-patch ✓");
        expect(attached.get(3)).toBe("");
        expect(strings.describe().bytes.buffer).toBeInstanceOf(SharedArrayBuffer);

        // Action / Assert
        expect(() => attached.add("y")).toThrow(IllegalStateException);

        expect(() => attached.get(5)).toThrow(IllegalArgumentException);
    });

    it("given an attached table when the owner grows its arrays then it is no longer current", () => {
        // 1. Arrange
        const strings: SharedStringTable = new SharedStringTable(newSharedAllocator(), 1, 4);
        strings.add("ab");
        const attached: SharedStringTable = SharedStringTable.attach(strings.describe());

        strings.add("a longer name");

        // Action
        const isCurrent = attached.isCurrent();
        const actualAttached = SharedStringTable.attach(strings.describe());

        // Assert
        expect(isCurrent).toBe(false);
        expect(actualAttached.get(1)).toBe("a longer name");
    });
});
