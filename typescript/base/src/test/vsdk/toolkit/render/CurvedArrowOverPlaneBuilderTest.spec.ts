// Port of java/base/src/test/vsdk/toolkit/render/CurvedArrowOverPlaneBuilderTest.java
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { CurvedArrowOverPlaneBuilder } from "vsdk/toolkit/render/CurvedArrowOverPlaneBuilder.js";

/**
Exercises the segments of the arrows curved over a plane.
*/
describe("CurvedArrowOverPlaneBuilderTest", () => {
    const EPS = 1.0e-9;
    const SEGMENTS = CurvedArrowOverPlaneBuilder.SEGMENTS;

    it("given_curveFunctions_when_evaluated_then_areAHalfSineAndItsSlope", () => {
        // Action / Assert
        expect(Math.abs(CurvedArrowOverPlaneBuilder.curveFactor(0, 10, 0.1) - 0.0)).toBeLessThanOrEqual(EPS);
        expect(Math.abs(CurvedArrowOverPlaneBuilder.curveFactor(5, 10, 0.1) - 1.0)).toBeLessThanOrEqual(EPS);
        expect(Math.abs(CurvedArrowOverPlaneBuilder.curveSlope(0, 10, 0.1) - 0.1 * Math.PI)).toBeLessThanOrEqual(EPS);
        expect(Math.abs(CurvedArrowOverPlaneBuilder.curveSlope(5, 10, 0.1) - 0.0)).toBeLessThanOrEqual(EPS);
    });

    it("given_arrowOverPlane_when_built_then_bodyIsCurvedInThePlaneAndHeadHasTwoSegments", () => {
        // 1. Arrange
        const start = new Vector3Dd(0, 0, 0);
        const end = new Vector3Dd(10, 0, 0);
        const normal = new Vector3Dd(0, 0, 1);

        // Action
        const segments = CurvedArrowOverPlaneBuilder.buildSegments(start, end, normal, 1.0, 0.8, 0.1);

        // Assert
        expect(segments).toHaveLength(2 * (SEGMENTS + 2));
        expect(Vector3Dd.distance(segments[0]!, start)).toBeLessThan(EPS);
        // Connected body, in the plane z = 0, curved to -Y (x cross z)
        for (let i = 0; i < 2 * SEGMENTS; i++) {
            expect(Math.abs(segments[i]!.z())).toBeLessThanOrEqual(EPS);
            expect(segments[i]!.y()).toBeLessThanOrEqual(EPS);
        }
        for (let i = 1; i + 1 < 2 * SEGMENTS; i += 2) {
            expect(Vector3Dd.distance(segments[i]!, segments[i + 1]!)).toBeLessThan(EPS);
        }
        // The body ends at 80% of the line, where the head starts
        const tip = segments[2 * SEGMENTS - 1]!;
        expect(Math.abs(tip.x() - 8.0)).toBeLessThanOrEqual(EPS);
        expect(Vector3Dd.distance(segments[2 * SEGMENTS]!, tip)).toBeLessThan(EPS);
    });

    it("given_degenerateCases_when_built_then_straightLineOrNothing", () => {
        // 1. Arrange
        const start = new Vector3Dd(0, 0, 0);
        const end = new Vector3Dd(0, 0, 5);

        // Action
        // The plane normal is along the line: no side to curve to
        const straight = CurvedArrowOverPlaneBuilder.buildSegments(start, end, new Vector3Dd(0, 0, 1), 1.0, 0.8, 0.1);
        const none = CurvedArrowOverPlaneBuilder.buildSegments(start, start, new Vector3Dd(0, 0, 1), 1.0, 0.8, 0.1);

        // Assert
        expect(straight).toEqual([start, end]);
        expect(none).toHaveLength(0);
    });
});
