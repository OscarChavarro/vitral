import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { SharedKindRegistry } from "vsdk/toolkit/common/memoryManagement/SharedKindRegistry.js";

class Patch {}

class Triangle extends Patch {}

describe("SharedKindRegistryTest", () => {
    it("given registered classes when tagging objects then each exact class has its position", () => {
        // 1. Arrange
        const registry: SharedKindRegistry = new SharedKindRegistry([Patch, Triangle]);

        // Action
        const kinds: number[] = [registry.kindOf(new Patch()), registry.kindOf(new Triangle()), registry.kindOf(null)];

        // Assert
        expect(kinds).toEqual([0, 1, SharedKindRegistry.NO_KIND]);

        // Action
        const firstKindClass = registry.classOf(1);
        const secondKindClass = registry.classOf(SharedKindRegistry.NO_KIND);

        // Assert
        expect(firstKindClass).toBe(Triangle);
        expect(secondKindClass).toBeNull();

        // Action / Assert
        expect(() => registry.kindOf(new Vector3Dd(0, 0, 0))).toThrow(IllegalArgumentException);

        expect(() => new SharedKindRegistry([Patch, Patch])).toThrow(IllegalArgumentException);
    });
});
