// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/AffineToleranceMapTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectGt, expectLe } from "../../GTestAssertions.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { AffineToleranceMap } from "vsdk/toolkit/environment/scene/AffineToleranceMap.js";
import { Math as JavaMath } from "java/lang/Math.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("AffineToleranceMapTest", () => {
    it("EnclosesInverseImagesAndDoesNotMutateOnFailure", () => {
        // 1. Arrange
        const forward = new Matrix4x4d()
            .translation(4, -1, 2)
            .multiply(Matrix4x4d.identityMatrix().withVal(0, 1, 0.5))
            .multiply(new Matrix4x4d().scale(-2, 1, 0.5));
        const inverse = new Matrix4x4d()
            .scale(-0.5, 1, 2)
            .multiply(Matrix4x4d.identityMatrix().withVal(0, 1, -0.5))
            .multiply(new Matrix4x4d().translation(-4, 1, -2));
        const point = new Vector3Dd(4.3, -0.7, 2.1);
        const center: Vector3Dd[] = [new Vector3Dd()];
        const bound: number[] = [0];
        const inner: number[] = [-1];

        // Action
        const innerPlacementStatus = AffineToleranceMap.map(forward, point, 0.4, center, bound, inner);

        // Assert
        expectEq(AffinePlacementStatus.Valid, innerPlacementStatus);
        expectGt(inner[0]!, 0);
        for (let x = -1; x <= 1; ++x)
            for (let y = -1; y <= 1; ++y)
                for (let z = -1; z <= 1; ++z) {
                    const length = Math.sqrt(x * x + y * y + z * z);
                    if (length === 0) continue;
                    const sample = point.add(new Vector3Dd(x, y, z).multiply(0.4 / length));
                    expectLe(inverse.multiply(sample).subtract(center[0]!).length(), bound[0]!);
                    const childSample = center[0]!.add(new Vector3Dd(x, y, z).multiply(inner[0]! / length));
                    expectLe(forward.multiply(childSample).subtract(point).length(), 0.4);
                }

        // Action
        center[0] = new Vector3Dd(7, 8, 9);
        bound[0] = 42;
        const secondPlacementStatus = AffineToleranceMap.map(
            new Matrix4x4d().scale(0, 1, 1),
            point,
            0.4,
            center,
            bound,
        );

        // Assert
        expectEq(AffinePlacementStatus.Indeterminate, secondPlacementStatus);
        expectDoubleEq(7, center[0]!.x());
        expectDoubleEq(42, bound[0]!);

        // Action
        const thirdPlacementStatus = AffineToleranceMap.map(forward, point, -1, center, bound);

        // Assert
        expectEq(AffinePlacementStatus.Invalid, thirdPlacementStatus);
        expectDoubleEq(7, center[0]!.x());
        expectDoubleEq(42, bound[0]!);
    });

    it("NearSingularMappingPreservesFailureOutputs", () => {
        // 1. Arrange
        // The exact determinant of these binary64 entries is zero, but the rounded
        // products cannot decide its sign.
        const nearlySingular = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0.1)
            .withVal(0, 1, 0.3)
            .withVal(1, 0, 0.2)
            .withVal(1, 1, 0.6);
        const point: Vector3Dd[] = [new Vector3Dd(7, 8, 9)];
        const tolerance: number[] = [42];
        // An exactly representable determinant 2^-52 is decided, however small.
        const tiny = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 1)
            .withVal(0, 1, 1)
            .withVal(1, 0, 1)
            .withVal(1, 1, JavaMath.nextAfter(1, 2));

        // Action
        const nearlySingularPlacementStatus = AffineToleranceMap.map(
            nearlySingular,
            new Vector3Dd(),
            0.1,
            point,
            tolerance,
        );

        // Assert
        expectEq(AffinePlacementStatus.Indeterminate, nearlySingularPlacementStatus);
        expectDoubleEq(7, point[0]!.x());
        expectDoubleEq(42, tolerance[0]!);

        // Action
        const tinyPlacementStatus = AffineToleranceMap.map(tiny, new Vector3Dd(), 0.1, point, tolerance);

        // Assert
        expectEq(AffinePlacementStatus.Valid, tinyPlacementStatus);
    });

    it("EnclosesSamplesAcrossScalesAndShears", () => {
        // 1. Arrange
        const scales = [0.01, 0.5, 2, 100];

        // Action / Assert
        for (let i = 0; i < 4; ++i)
            for (let j = 0; j < 4; ++j) {
                const sx = scales[i];
                const sy = scales[j];
                const sz = i % 2 ? -1.5 : 1.5;
                const forward = new Matrix4x4d()
                    .translation(5, -3, 2)
                    .multiply(Matrix4x4d.identityMatrix().withVal(0, 1, 0.75).withVal(1, 2, -0.25))
                    .multiply(new Matrix4x4d().scale(sx, sy, sz));
                const inverse = new Matrix4x4d()
                    .scale(1 / sx, 1 / sy, 1 / sz)
                    .multiply(
                        Matrix4x4d.identityMatrix().withVal(0, 1, -0.75).withVal(1, 2, 0.25).withVal(0, 2, -0.1875),
                    )
                    .multiply(new Matrix4x4d().translation(-5, 3, -2));
                const point = new Vector3Dd(5.25, -3.5, 2.125);
                const center: Vector3Dd[] = [new Vector3Dd()];
                const outer: number[] = [0];
                const inner: number[] = [-1];
                expectEq(
                    AffinePlacementStatus.Valid,
                    AffineToleranceMap.map(forward, point, 0.25, center, outer, inner),
                );
                expectGt(inner[0]!, 0);
                for (let x = -1; x <= 1; ++x)
                    for (let y = -1; y <= 1; ++y)
                        for (let z = -1; z <= 1; ++z) {
                            const length = Math.sqrt(x * x + y * y + z * z);
                            if (length === 0) continue;
                            const direction = new Vector3Dd(x, y, z).multiply(1 / length);
                            const parentSample = point.add(direction.multiply(0.25));
                            expectLe(inverse.multiply(parentSample).subtract(center[0]!).length(), outer[0]!);
                            const childSample = center[0]!.add(direction.multiply(inner[0]!));
                            expectLe(forward.multiply(childSample).subtract(point).length(), 0.25);
                        }
            }
    });
});
