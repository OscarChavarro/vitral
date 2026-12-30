// Translation of cpp/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Vector2DiTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../GTestAssertions.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";

/**
The C++ `operator==` and `operator!=` of Vector2Di are its `equals`.
*/
describe("Vector2DiTest", () => {
    it("DefaultIsOrigin", () => {
        // Action
        const v = new Vector2Di();

        // Assert
        expectEq(v.x(), 0);
        expectEq(v.y(), 0);
    });

    it("AddSubtractAndScale", () => {
        // Arrange
        const a = new Vector2Di(3, -4);
        const b = new Vector2Di(-1, 6);

        // Action and assert
        expectTrue(a.add(b).equals(new Vector2Di(2, 2)));
        expectTrue(a.subtract(b).equals(new Vector2Di(4, -10)));
        expectTrue(a.multiply(-2).equals(new Vector2Di(-6, 8)));
    });

    it("WithReplacesOneCoordinate", () => {
        // Arrange
        const v = new Vector2Di(7, 9);

        // Action and assert
        expectTrue(v.withX(1).equals(new Vector2Di(1, 9)));
        expectTrue(v.withY(1).equals(new Vector2Di(7, 1)));
        expectTrue(v.equals(new Vector2Di(7, 9)));
    });

    it("EqualsAndHashCode", () => {
        // Arrange
        const a = new Vector2Di(65536, -32768);
        const b = new Vector2Di(65536, -32768);
        const c = new Vector2Di(-32768, 65536);

        // Assert
        expectTrue(a.equals(b));
        expectEq(a.hashCode(), b.hashCode());
        expectFalse(a.equals(c));
        expectTrue(!a.equals(c));
    });

    it("ToString", () => {
        // Action
        const text = new Vector2Di(-3, 12).toString();

        // Assert
        expectEq(text, "<-3, 12>");
    });
});
