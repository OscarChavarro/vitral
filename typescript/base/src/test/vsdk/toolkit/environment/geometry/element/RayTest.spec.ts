// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/element/RayTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectTrue } from "../../../GTestAssertions.js";
import { Double } from "java/lang/Double.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("RayTest", () => {
    it("CopiesPreserveUnchangedComponents", () => {
        // 1. Arrange
        const original = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(2, 0, 0), 1);
        const copied = Ray.copyOf(original);

        // Action
        const atExit = original.withT(2);
        const shifted = original.withOrigin(new Vector3Dd(-5, 0, 0));
        const redirected = original.withDirection(new Vector3Dd(4, 1, 0));
        const comparison = Double.compare(original.withT(-0.0).getT(), -0.0);

        // Assert
        expectDoubleEq(2, atExit.getDirection().x());
        expectDoubleEq(1, atExit.getOrigin().add(atExit.getDirection().multiply(atExit.getT())).x());
        expectDoubleEq(1, original.getT());
        expectDoubleEq(2, shifted.getDirection().x());
        expectDoubleEq(1, shifted.getT());
        expectDoubleEq(4, redirected.getDirection().x());
        expectDoubleEq(1, redirected.getDirection().y());
        expectDoubleEq(-3, redirected.getOrigin().x());
        expectDoubleEq(1, redirected.getT());
        expectTrue(copied.equals(original));
        expectEq(0, comparison);
    });

    it("ExplicitAffineConstructionPreservesLegacyConstructor", () => {
        // 1. Arrange
        const affine = Ray.fromAffine(new Vector3Dd(), new Vector3Dd(2, 0, 0));

        // Action
        const legacy = new Ray(new Vector3Dd(), new Vector3Dd(2, 0, 0));

        // Assert
        expectDoubleEq(1, legacy.getDirection().x());
        expectDoubleEq(2, affine.getDirection().x());
        expectDoubleEq(0, affine.getT());
    });
});
