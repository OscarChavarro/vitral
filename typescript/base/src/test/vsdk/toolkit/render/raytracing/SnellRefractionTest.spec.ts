// Port of cpp/base/src/test/vsdk/toolkit/render/raytracing/SnellRefractionTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectFalse, expectLt, expectNear, expectTrue } from "../../GTestAssertions.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { SnellRefraction } from "vsdk/toolkit/render/raytracing/SnellRefraction.js";

describe("SnellRefractionTest", () => {
    it("given_normalIncidence_when_refracting_then_directionIsUnchanged", () => {
        // 1. Arrange
        const out = [new Vector3Dd()];

        // Action
        const isRefracted = SnellRefraction.refract(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, 1), 1.0 / 1.5, out);

        // Assert
        expectTrue(isRefracted);
        expectNear(0.0, out[0]!.x(), 1e-12);
        expectNear(0.0, out[0]!.y(), 1e-12);
        expectNear(-1.0, out[0]!.z(), 1e-12);
    });

    it("given_obliqueRayIntoGlass_when_refracting_then_snellLawHolds", () => {
        // 1. Arrange
        const s = Math.sqrt(0.5);
        const out = [new Vector3Dd()];

        // Action
        const isRefracted = SnellRefraction.refract(new Vector3Dd(-s, 0, s), new Vector3Dd(0, 0, 1), 1.0 / 1.5, out);

        // Assert
        // Incoming ray travels along (1, 0, -1); it comes from air into glass.
        expectTrue(isRefracted);
        expectNear(1.0, out[0]!.length(), 1e-12);
        // n1 sin(theta1) == n2 sin(theta2)
        expectNear(1.0 * s, 1.5 * out[0]!.x(), 1e-12);
        expectLt(out[0]!.z(), 0.0);
    });

    it("given_rayBeyondCriticalAngle_when_refracting_then_totalInternalReflection", () => {
        // 1. Arrange
        // Glass to air (eta 1.5): the critical angle is about 41.8 degrees.
        const angle = (60.0 * Math.PI) / 180.0;
        const towardViewer = new Vector3Dd(-Math.sin(angle), 0, Math.cos(angle));
        const out = [new Vector3Dd(7, 7, 7)];

        // Action
        const isRefracted = SnellRefraction.refract(towardViewer, new Vector3Dd(0, 0, 1), 1.5, out);
        const mirror = SnellRefraction.reflect(towardViewer, new Vector3Dd(0, 0, 1));

        // Assert
        expectFalse(isRefracted);
        expectDoubleEq(7.0, out[0]!.x());
        expectNear(Math.sin(angle), mirror.x(), 1e-12);
        expectNear(Math.cos(angle), mirror.z(), 1e-12);
    });
});
