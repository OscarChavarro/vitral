// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/QuadricRayExpansionTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectGt, expectLt, expectNear, expectTrue } from "../../../GTestAssertions.js";
import { QuadricRayExpansion } from "vsdk/toolkit/environment/geometry/volume/QuadricRayExpansion.js";
import { QuadricSurface } from "vsdk/toolkit/environment/geometry/volume/QuadricSurface.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("QuadricRayExpansionTest", () => {
    it("ExpansionMatchesQuadricAlongRay", () => {
        // 1. Arrange
        const quadric = new QuadricSurface(
            new Vector3Dd(1.5, -0.75, 2.0),
            new Vector3Dd(0.5, -1.25, 0.375),
            new Vector3Dd(-0.25, 1.0, 0.625),
            -3.0,
        );
        // new Q(origin) < 0 and a > 0, so the ray crosses the surface twice.
        const origin = new Vector3Dd(0.25, -0.125, 0.5);
        const direction = new Vector3Dd(1.0, 0.25, 0.5);
        const first = [0];
        const second = [0];

        // Action
        const a = QuadricRayExpansion.squareTerm(
            quadric,
            true,
            direction.multiply(direction),
            QuadricRayExpansion.mixedProducts(direction, direction),
        );
        const b = QuadricRayExpansion.linearTerm(
            quadric,
            origin.multiply(direction),
            direction,
            QuadricRayExpansion.symmetricMixedProducts(origin, direction),
        );
        const c = QuadricRayExpansion.constantTerm(
            quadric,
            QuadricRayExpansion.constantTermWithoutMixed(quadric, origin.multiply(origin), origin),
            QuadricRayExpansion.mixedProducts(origin, origin),
        );
        const originEvaluated = quadric.evaluate(origin);

        // Assert
        expectNear(c, originEvaluated, 1e-12);

        for (let i = -4; i <= 4; i++) {
            // 1. Arrange
            const t = 0.75 * i;

            // Action
            const evaluated = quadric.evaluate(origin.add(direction.multiply(t)));

            // Assert
            expectNear((a * t + b) * t + c, evaluated, 1e-11);
        }

        // Action
        const isSolved = QuadricSurface.solve(a, b, c, first, second);
        const secondEvaluated = quadric.evaluate(origin.add(direction.multiply(first[0]!)));
        const thirdEvaluated = quadric.evaluate(origin.add(direction.multiply(second[0]!)));

        // Assert
        expectGt(a, 0.0);
        expectLt(c, 0.0);
        expectTrue(isSolved);
        expectGt(first[0]!, 0.0);
        expectLt(second[0]!, 0.0);
        expectNear(secondEvaluated, 0.0, 1e-9);
        expectNear(thirdEvaluated, 0.0, 1e-9);
    });

    it("QuadricWithoutSquareTermsIsLinearAlongRay", () => {
        // 1. Arrange
        const plane = new QuadricSurface(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 2), -1.0);
        const origin = new Vector3Dd(0.25, 0.5, -1.5);
        const direction = new Vector3Dd(0, 0.5, 1);
        const first = [0];
        const second = [0];

        // Action
        const a = QuadricRayExpansion.squareTerm(
            plane,
            false,
            direction.multiply(direction),
            QuadricRayExpansion.mixedProducts(direction, direction),
        );
        const b = QuadricRayExpansion.linearTerm(
            plane,
            origin.multiply(direction),
            direction,
            QuadricRayExpansion.symmetricMixedProducts(origin, direction),
        );
        const c = QuadricRayExpansion.constantTerm(
            plane,
            QuadricRayExpansion.constantTermWithoutMixed(plane, origin.multiply(origin), origin),
            QuadricRayExpansion.mixedProducts(origin, origin),
        );
        const isSolved = QuadricSurface.solve(a, b, c, first, second);

        // Assert
        expectEq(a, 0.0);
        expectTrue(isSolved);
        expectDoubleEq(first[0]!, 2.0);
        expectDoubleEq(second[0]!, 2.0);
    });
});
