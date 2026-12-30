import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { ParametricCurve } from "vsdk/toolkit/environment/geometry/curve/ParametricCurve.js";

function v(x: number, y: number): Vector3Dd {
    return new Vector3Dd(x, y, 0);
}

function expectPoint(actual: Vector3Dd | null | undefined, x: number, y: number): void {
    expect(actual!.x()).toBeCloseTo(x, 12);
    expect(actual!.y()).toBeCloseTo(y, 12);
    expect(actual!.z()).toBeCloseTo(0, 12);
}

// From <0, 0> to <2, 0> with control point <1, 2>
function quadratic(): ParametricCurve {
    const curve = new ParametricCurve();

    curve.addPoint([v(0, 0)], ParametricCurve.CORNER);
    curve.addPoint([v(2, 0), v(1, 2)], ParametricCurve.QUAD);
    return curve;
}

describe("ParametricCurveTest", () => {
    // (1-t)^2 p0 + 2t(1-t) p1 + t^2 p2
    it.each([
        [0, 0, 0],
        [0.25, 0.5, 0.75],
        [0.5, 1, 1],
        [0.75, 1.5, 0.75],
        [1, 2, 0],
    ])("evaluates the quadratic Bezier curve at %d", (t, x, y) => {
        // 1. Arrange
        const curve = quadratic();

        // Action
        const point = curve.evaluate(1, t);

        // Assert
        expectPoint(point, x, y);
    });

    it("evaluates Bezier and Hermite with the controls of both ends", () => {
        // 1. Arrange
        const bezier = new ParametricCurve();
        const hermite = new ParametricCurve();
        bezier.addPoint([v(0, 0), v(-9, -9), v(0, 2)], ParametricCurve.BEZIER);
        bezier.addPoint([v(3, 0), v(3, 2), v(-9, -9)], ParametricCurve.BEZIER);
        hermite.addPoint([v(0, 0), v(-9, -9), v(0, 6)], ParametricCurve.HERMITE);
        hermite.addPoint([v(3, 0), v(0, -6), v(-9, -9)], ParametricCurve.HERMITE);

        // Action
        const bezierPoint = bezier.evaluate(1, 0.5);
        const hermitePoint = hermite.evaluate(1, 0.5);

        // Assert
        expectPoint(bezierPoint, 1.5, 1.5);
        expectPoint(hermitePoint, 1.5, 1.5);
    });

    it("goes forward in the segments of a B-spline", () => {
        // 1. Arrange
        const curve = new ParametricCurve();
        for (const p of [v(0, 0), v(1, 3), v(3, 3), v(4, 0), v(6, -1), v(8, 2)]) {
            curve.addPoint([p], ParametricCurve.UNRBSPLINE);
        }

        // Action
        const start = curve.evaluate(3, 0);
        const end = curve.evaluate(3, 1)!;
        const next = curve.evaluate(4, 0);

        // Assert
        expectPoint(start, (0 + 4 * 1 + 3) / 6, (0 + 4 * 3 + 3) / 6);
        expectPoint(end, (1 + 4 * 3 + 4) / 6, (3 + 4 * 3 + 0) / 6);
        expectPoint(next, end.x(), end.y());
    });

    // The first segment after a break used to be drawn as a straight line
    it("samples the first segment after a break as a curve", () => {
        // 1. Arrange
        const curve = quadratic();
        curve.addPoint(null, ParametricCurve.BREAK);
        curve.addPoint([v(10, 0)], ParametricCurve.CORNER);
        curve.addPoint([v(12, 0), v(11, 2)], ParametricCurve.QUAD);
        curve.setApproximationSteps(2);

        // Action
        const breakSegment = curve.calculatePoints(2, false);
        const startSegment = curve.calculatePoints(3, false);
        const polyline = curve.calculatePoints(4, false);

        // Assert
        expect(curve.getNumPieces()).toBe(2);
        expect(breakSegment).toHaveLength(0);
        expect(startSegment).toHaveLength(0);
        expect(polyline).toHaveLength(3);
        expectPoint(polyline[1], 11, 1);
    });

    it("samples a B-spline after a break from its fourth point", () => {
        // 1. Arrange
        const curve = quadratic();
        curve.addPoint(null, ParametricCurve.BREAK);
        for (let i = 0; i < 4; i++) {
            curve.addPoint([v(i, 5)], ParametricCurve.UNRBSPLINE);
        }
        curve.setApproximationSteps(1);

        // Action
        const third = curve.calculatePoints(5, false);
        const fourth = curve.calculatePoints(6, false);

        // Assert
        expect(third).toHaveLength(0);
        expect(fourth).toHaveLength(2);
        expectPoint(fourth[0], 1, 5);
        expectPoint(fourth[1], 2, 5);
    });

    it("has a tight box with negative coordinates", () => {
        // 1. Arrange
        const curve = new ParametricCurve();
        curve.addPoint([new Vector3Dd(-5, -6, -7)], ParametricCurve.CORNER);
        curve.addPoint([new Vector3Dd(-1, -8, -2)], ParametricCurve.CORNER);

        // Action
        const minMax = curve.getMinMax();

        // Assert
        expect(Array.from(minMax)).toEqual([-5, -8, -7, -1, -6, -2]);
    });

    // The inner points of a straight segment used to be outside
    it.each([
        [0, 0, true],
        [2, 0, true],
        [4, 0, true],
        [2, 0.05, true],
        [2, 0.2, false],
        [-0.2, 0, false],
        [4.2, 0, false],
        [7, 0, false],
        [10, 3, true],
        [10, 6.2, false],
    ])("tells if (%d, %d) is in its segments", (x, y, isLimit) => {
        // 1. Arrange
        const curve = new ParametricCurve();
        curve.addPoint([v(0, 0)], ParametricCurve.CORNER);
        curve.addPoint([v(4, 0)], ParametricCurve.CORNER);
        curve.addPoint(null, ParametricCurve.BREAK);
        curve.addPoint([v(10, 0)], ParametricCurve.CORNER);
        curve.addPoint([v(10, 6)], ParametricCurve.CORNER);

        // Action
        const containment = curve.doContainmentTest(v(x, y), 0.1);

        // Assert
        expect(containment).toBe(isLimit ? Geometry.LIMIT : Geometry.OUTSIDE);
    });

    it("stores consecutive equal points once", () => {
        // 1. Arrange
        const curve = new ParametricCurve();

        // Action
        curve.addPoint([v(1, 1)], ParametricCurve.CORNER);
        curve.addPoint([v(1, 1)], ParametricCurve.CORNER);
        curve.addPoint([v(1, 1), v(0, 1), v(2, 1)], ParametricCurve.BEZIER);
        curve.addPoint([v(1, 1), v(0, 1), v(2, 1 + 1.0e-7)], ParametricCurve.BEZIER);
        curve.addPoint(null, ParametricCurve.BREAK);
        curve.addPoint([v(1, 1)], ParametricCurve.CORNER);

        // Assert
        expect(curve.getPointSize()).toBe(4);
    });

    it("stores consecutive points with a different parameter", () => {
        // 1. Arrange
        const curve = new ParametricCurve();

        // Action: always the same place, with another control, type or number of controls
        curve.addPoint([v(1, 1), v(0, 1), v(2, 1)], ParametricCurve.BEZIER);
        curve.addPoint([v(1, 1), v(0, 2), v(2, 1)], ParametricCurve.BEZIER);
        curve.addPoint([v(1, 1), v(0, 2), v(3, 1)], ParametricCurve.BEZIER);
        curve.addPoint([v(1, 1), v(0, 2), v(3, 1)], ParametricCurve.HERMITE);
        curve.addPoint([v(1, 1), v(0, 2)], ParametricCurve.QUAD);
        curve.addPoint([v(1, 1)], ParametricCurve.CORNER);
        curve.addPoint([v(1, 1 + 1.0e-5)], ParametricCurve.CORNER);

        // Assert
        expect(curve.getPointSize()).toBe(7);
    });
});
