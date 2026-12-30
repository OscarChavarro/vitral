// Translation of cpp/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Bounds2DiTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../GTestAssertions.js";
import { Bounds2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";

/**
The C++ `operator==` of Vector2Di is its `equals`.
*/
describe("Bounds2DiTest", () => {
    it("CornersAndSize", () => {
        // Arrange
        const box = new Bounds2Di(new Vector2Di(-10, 5), new Vector2Di(30, 25));

        // Assert
        expectTrue(box.getMinimum().equals(new Vector2Di(-10, 5)));
        expectTrue(box.getMaximum().equals(new Vector2Di(30, 25)));
        expectEq(box.getWidth(), 40);
        expectEq(box.getHeight(), 20);
    });

    it("ContainsIncludesTheBorder", () => {
        // Arrange
        const box = new Bounds2Di(new Vector2Di(0, 0), new Vector2Di(10, 10));

        // Assert
        expectTrue(box.contains(new Vector2Di(0, 0)));
        expectTrue(box.contains(new Vector2Di(10, 10)));
        expectTrue(box.contains(new Vector2Di(5, 3)));
        expectFalse(box.contains(new Vector2Di(11, 5)));
        expectFalse(box.contains(new Vector2Di(5, -1)));
    });

    it("KeepsInvertedCorners", () => {
        // Arrange: a box written with its corners swapped contains nothing
        const box = new Bounds2Di(new Vector2Di(10, 10), new Vector2Di(0, 0));

        // Assert
        expectTrue(box.getMinimum().equals(new Vector2Di(10, 10)));
        expectFalse(box.contains(new Vector2Di(5, 5)));
    });

    it("EqualsHashCodeAndToString", () => {
        // Arrange
        const a = new Bounds2Di(new Vector2Di(1, 2), new Vector2Di(3, 4));
        const text = a.toString();

        // Assert
        expectTrue(a.equals(new Bounds2Di(new Vector2Di(1, 2), new Vector2Di(3, 4))));
        expectEq(a.hashCode(), new Bounds2Di(new Vector2Di(1, 2), new Vector2Di(3, 4)).hashCode());
        expectFalse(a.equals(new Bounds2Di(new Vector2Di(1, 2), new Vector2Di(3, 5))));
        expectEq(text, "[<1, 2>, <3, 4>]");
    });
});
