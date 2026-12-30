// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/element/TriangleTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectFalse, expectNe, expectTrue } from "../../../GTestAssertions.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { Triangle } from "vsdk/toolkit/environment/geometry/element/Triangle.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("TriangleTest", () => {
    it("SharedKernelPreservesAffineRayAndBarycentrics", () => {
        // 1. Arrange
        const a = new Vector3Dd(0, 0, 0);
        const b = new Vector3Dd(2, 0, 0);
        const c = new Vector3Dd(0, 2, 0);
        const ray = Ray.fromAffine(new Vector3Dd(0.5, 0.5, 4), new Vector3Dd(0, 0, -2));
        const t = [0];
        const u = [0];
        const v = [0];

        // Action
        const isFirstHit = Triangle.intersectRay(ray, a, b, c, t, u, v);
        const hit = Triangle.doIntersectionWithTriangle(ray, a, b, c);

        // Assert
        expectTrue(isFirstHit);
        expectDoubleEq(2, t[0]!);
        expectDoubleEq(0.25, u[0]!);
        expectDoubleEq(0.25, v[0]!);
        expectNe(null, hit);
        expectDoubleEq(t[0]!, hit!.getT());

        // Action
        const isSecondHit = Triangle.intersectRay(ray, a, c, b, t, u, v);
        const isThirdHit = Triangle.intersectRay(
            Ray.fromAffine(new Vector3Dd(3, 3, 1), new Vector3Dd(0, 0, -1)),
            a,
            b,
            c,
            t,
            u,
            v,
        );
        const isFourthHit = Triangle.intersectRay(
            Ray.fromAffine(new Vector3Dd(0.5, 0.5, 1), new Vector3Dd(1, 0, 0)),
            a,
            b,
            c,
            t,
            u,
            v,
        );
        const isFifthHit = Triangle.intersectRay(ray, a, a, c, t, u, v);

        // Assert
        expectTrue(isSecondHit);
        expectFalse(isThirdHit);
        expectFalse(isFourthHit);
        expectFalse(isFifthHit);
    });

    it("ProjectedContainmentAndWindingWorkOnEveryAxis", () => {
        // 1. Arrange
        const first = new Vector3Dd(0, 0, 0);
        const second = [new Vector3Dd(0, 2, 0), new Vector3Dd(2, 0, 0), new Vector3Dd(2, 0, 0)];
        const third = [new Vector3Dd(0, 0, 2), new Vector3Dd(0, 0, 2), new Vector3Dd(0, 2, 0)];
        const inside = [new Vector3Dd(0, 0.5, 0.5), new Vector3Dd(0.5, 0, 0.5), new Vector3Dd(0.5, 0.5, 0)];
        const outside = [new Vector3Dd(0, 2, 2), new Vector3Dd(2, 0, 2), new Vector3Dd(2, 2, 0)];
        const normal = [new Vector3Dd()];
        const distance = [0];

        // Action / Assert
        for (let i = 0; i < 3; ++i) {
            for (let reversed = 0; reversed < 2; ++reversed) {
                let a = first;
                let b = reversed ? third[i] : second[i];
                const c = reversed ? second[i] : third[i];
                const normal = [new Vector3Dd()];
                const distance = [0];
                expectTrue(Triangle.supportingPlane(a, b, c, 1e-9, normal, distance));
                const axis = Triangle.dominantProjection(normal[0]!);
                expectEq(i, axis);
                if (Triangle.requiresProjectionSwap(a, b, c, axis)) {
                    const temporary = a;
                    a = b;
                    b = temporary;
                }
                expectTrue(Triangle.containsProjected(a, b, c, inside[i], axis));
                expectFalse(Triangle.containsProjected(a, b, c, outside[i], axis));
                expectTrue(Triangle.containsProjected(a, b, c, a, axis));
            }
        }

        // Action
        const hasFirstPlane = Triangle.supportingPlane(first, first, first, 1e-9, normal, distance);
        const hasSecondPlane = Triangle.supportingPlane(first, first, first, 0, normal, distance);

        // Assert
        expectFalse(hasFirstPlane);
        expectFalse(hasSecondPlane);
    });
});
