import { describe, expect, it } from "vitest";
import { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { ComputationalGeometry } from "vsdk/toolkit/processing/ComputationalGeometry.js";
import { Containment } from "vsdk/toolkit/processing/Containment.js";

describe("ComputationalGeometryTest", () => {
    it("clips with unordered rectangle corners and the tolerance inset", () => {
        // Action
        const result = ComputationalGeometry.cohenSutherlandLineClipping2DResult(
            new Vector2Dd(-1, 1),
            new Vector2Dd(3, 1),
            new Vector2Dd(2, 2),
            new Vector2Dd(0, 0),
            0.125,
        );

        // Assert
        expect(result.accepted()).toBe(true);
        expect(result.clipped0()).toEqual(new Vector2Dd(0.125, 1));
        expect(result.clipped1()).toEqual(new Vector2Dd(1.875, 1));
    });

    it("reports an unordered point-to-segment distance as outside", () => {
        // 1. Arrange
        const origin = new Vector3Dd(0, 0, 0);
        const end = new Vector3Dd(1, 0, 0);
        const point = new Vector3Dd(NaN, 0, 0);

        // Action
        const pointContainment = ComputationalGeometry.lineSegmentContainmentTest(origin, end, point, 1);
        const secondContainment = ComputationalGeometry.lineSegmentContainmentTest(origin, end, origin, NaN);

        // Assert
        expect(pointContainment).toBe(Containment.OUTSIDE);
        expect(secondContainment).toBe(Containment.OUTSIDE);
    });

    it("clips with a larger rectangle when the tolerance is negative", () => {
        // Action
        const result = ComputationalGeometry.cohenSutherlandLineClipping2DResult(
            new Vector2Dd(-5, 1),
            new Vector2Dd(9, 1),
            new Vector2Dd(0, 0),
            new Vector2Dd(4, 2),
            -0.5,
        );

        // Assert
        expect(result.accepted()).toBe(true);
        expect(result.clipped0().x()).toBeCloseTo(-0.5, 12);
        expect(result.clipped1().x()).toBeCloseTo(4.5, 12);
    });

    it("rejects the lines when the tolerance is larger than the rectangle", () => {
        // Action
        const isAccepted = ComputationalGeometry.cohenSutherlandLineClipping2D(
            new Vector2Dd(-5, 0.5),
            new Vector2Dd(9, 1.5),
            new Vector2Dd(0, 0),
            new Vector2Dd(4, 2),
            1.5,
        );

        // Assert
        expect(isAccepted).toBe(false);
    });

    // The nearest point may be out of the two given ones
    it.each([
        [9, 1, 0, 0, Containment.LIMIT],
        [100, 4, 4, 5, Containment.OUTSIDE],
        [0, 1, 2, 2, Containment.OUTSIDE],
        [3, 1, 2, 2, Containment.OUTSIDE],
    ])("measures the distance from (%d, %d, %d) to an infinite line", (x, y, z, expected, containment) => {
        // 1. Arrange
        const start = new Vector3Dd(1, 1, 0);
        const end = new Vector3Dd(5, 1, 0);
        const point = new Vector3Dd(x, y, z);

        // Action
        const distance = ComputationalGeometry.lineToPointDistance(start, end, point);
        const inLine = ComputationalGeometry.lineContainmentTest(start, end, point, 0.01);

        // Assert
        expect(distance).toBeCloseTo(expected, 12);
        expect(inLine).toBe(containment);
    });
});
