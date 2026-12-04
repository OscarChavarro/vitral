import { describe, expect, it } from "vitest";
import { Entity } from "vsdk/toolkit/common/Entity.js";
import { CLONEABLE } from "java/lang/Cloneable.js";
import { CloneNotSupportedException } from "java/lang/CloneNotSupportedException.js";

class CloneableEntity extends Entity {
    public static readonly [CLONEABLE] = true;
    public readonly values = [1, 2, 3];
}

describe("EntityTest", () => {
    it("makes a shallow copy of a cloneable entity", () => {
        // 1. Arrange
        const entity = new CloneableEntity();

        // Action
        const copy = entity.clone() as CloneableEntity;

        // Assert
        expect(copy).toBeInstanceOf(CloneableEntity);
        expect(copy).not.toBe(entity);
        expect(copy.values).toBe(entity.values);
    });

    it("does not clone an entity that is not cloneable", () => {
        // Action / Assert
        expect(() => new Entity().clone()).toThrow(CloneNotSupportedException);
    });
});
