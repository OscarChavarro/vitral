import { describe, expect, it } from "vitest";
import { String as JavaString } from "java/lang/String.js";
import { Objects } from "java/util/Objects.js";

class Point {
    public constructor(public readonly x: number) {}

    public equals(other: Point): boolean {
        return this.x === other.x;
    }
}

describe("ObjectsTest", () => {
    it("EqualsUsesEqualsMethodOrIdentity", () => {
        // 1. Arrange
        const value = { v: 1 };
        const other = { v: 1 };

        // Action
        const isFirstEqual = Objects.equals(new JavaString("a"), new JavaString("a"));
        const isSecondEqual = Objects.equals(new JavaString("a"), new JavaString("b"));
        const isThirdEqual = Objects.equals(new Point(3), new Point(3));
        const isFourthEqual = Objects.equals(4, 4);
        const isFifthEqual = Objects.equals(value, value);
        const isOtherEqual = Objects.equals(value, other);

        // Assert
        expect(isFirstEqual).toBe(true);
        expect(isSecondEqual).toBe(false);
        expect(isThirdEqual).toBe(true);
        expect(isFourthEqual).toBe(true);
        expect(isFifthEqual).toBe(true);
        expect(isOtherEqual).toBe(false);
    });
});
