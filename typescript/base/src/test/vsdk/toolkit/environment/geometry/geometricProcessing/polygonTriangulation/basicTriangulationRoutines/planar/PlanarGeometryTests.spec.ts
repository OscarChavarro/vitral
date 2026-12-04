// Checks the exact predicates and the constructions in cases that the example polygons do not reach.

import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math";
import { Vector2Dd } from "vsdk/toolkit/common/linealAlgebra/Vector2Dd";
import { _PlanarConstructions } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions";
import { _PlanarPredicates } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates";
import { _PlanarSegment } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarSegment";
import { _PlanarTriangle } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarTriangle";

function above(value: number): number {
    return JavaMath.nextAfter(value, 1e300);
}

function below(value: number): number {
    return JavaMath.nextAfter(value, -1e300);
}

function point(x: number, y: number): Vector2Dd {
    return new Vector2Dd(x, y);
}

function segment(x0: number, y0: number, x1: number, y1: number): _PlanarSegment {
    return new _PlanarSegment(point(x0, y0), point(x1, y1));
}

function checkCrossing(first: _PlanarSegment, other: _PlanarSegment, expected: Vector2Dd, message: string): void {
    const reversed = new _PlanarSegment(first.target, first.source);
    for (const crossing of [
        _PlanarConstructions.closestToCrossing(first, other),
        _PlanarConstructions.closestToCrossing(other, first),
        _PlanarConstructions.closestToCrossing(reversed, other),
    ]) {
        expect(crossing.x === expected.x && crossing.y === expected.y, message).toBe(true);
    }
}

describe("PlanarGeometryTests", () => {
    it("orientation", () => {
        const q = point(12.0, 12.0);
        const r = point(24.0, 24.0);
        expect(_PlanarPredicates.orientation(point(0.5, 0.5), q, r), "orientation: collinear").toBe(0);
        expect(_PlanarPredicates.orientation(point(above(0.5), 0.5), q, r), "orientation: right by 1 ulp").toBe(-1);
        expect(_PlanarPredicates.orientation(point(0.5, above(0.5)), q, r), "orientation: left by 1 ulp").toBe(1);
        expect(_PlanarPredicates.orientation(point(0.5, above(0.5)), r, q), "orientation: exchanged points").toBe(-1);
        expect(
            _PlanarPredicates.orientation(point(0.0, 0.0), point(1e-200, 0.0), point(0.0, 1e-200)),
            "orientation: underflow",
        ).toBe(1);
    });

    it("circle", () => {
        const p = point(1.0, 0.0);
        const q = point(0.0, 1.0);
        const r = point(-1.0, 0.0);
        expect(_PlanarPredicates.sideOfOrientedCircle(p, q, r, point(0.0, -1.0)), "circle: cocircular").toBe(0);
        expect(
            _PlanarPredicates.sideOfOrientedCircle(p, q, r, point(0.0, above(-1.0))),
            "circle: inside by 1 ulp",
        ).toBe(1);
        expect(
            _PlanarPredicates.sideOfOrientedCircle(p, q, r, point(0.0, below(-1.0))),
            "circle: outside by 1 ulp",
        ).toBe(-1);
        expect(_PlanarPredicates.sideOfOrientedCircle(r, q, p, point(0.0, 0.0)), "circle: clockwise").toBe(-1);
    });

    it("otherPredicates", () => {
        const origin = point(0.0, 0.0);
        const right = point(1.0, 0.0);
        expect(_PlanarPredicates.angle(right, origin, point(0.0, 1.0)), "angle: right").toBe(0);
        expect(_PlanarPredicates.angle(right, origin, point(1e-300, 1.0)), "angle: acute").toBe(1);
        expect(_PlanarPredicates.angle(right, origin, point(-1e-300, 1.0)), "angle: obtuse").toBe(-1);

        expect(_PlanarPredicates.compareDistance(origin, point(3.0, 4.0), point(5.0, 0.0)), "distance: equal").toBe(0);
        expect(
            _PlanarPredicates.compareDistance(origin, point(3.0, 4.0), point(above(5.0), 0.0)),
            "distance: closer by 1 ulp",
        ).toBe(-1);

        const triangle = new _PlanarTriangle(origin, point(2.0, 0.0), point(0.0, 2.0));
        expect(
            _PlanarPredicates.sideOfCircumcenter(new _PlanarSegment(origin, point(3.0, 3.0)), triangle),
            "circumcenter: on the line",
        ).toBe(0);
        expect(
            _PlanarPredicates.sideOfCircumcenter(new _PlanarSegment(origin, point(0.0, 1.0)), triangle),
            "circumcenter: to the right",
        ).toBe(-1);
        expect(
            _PlanarPredicates.sideOfCircumcenter(new _PlanarSegment(point(0.0, 1.0), origin), triangle),
            "circumcenter: to the left",
        ).toBe(1);
    });

    it("crossing", () => {
        // CGAL 6.3-beta1 gives (7, 0) for this one.
        checkCrossing(segment(0.0, 0.0, 4.0, 0.0), segment(1.0, -1.0, 1.0, 3.0), point(1.0, 0.0), "crossing: exact");
        checkCrossing(
            segment(0.0, 0.0, 1.0, 1.0),
            segment(0.0, 1.0, 1.0, -1.0),
            point(1.0 / 3.0, 1.0 / 3.0),
            "crossing: rounded 1/3",
        );
        checkCrossing(
            segment(0.0, 0.0, 10.0, 10.0),
            segment(0.0, 22.0, 4.0, -2.0),
            point(22.0 / 7.0, 22.0 / 7.0),
            "crossing: rounded 22/7",
        );

        const unchanged = point(5.0, 5.0);
        expect(
            !_PlanarConstructions.intersect(segment(0.0, 0.0, 1.0, 0.0), segment(0.0, 1.0, 1.0, 1.0), unchanged) &&
                unchanged.x === 5.0 &&
                unchanged.y === 5.0,
            "intersection: parallel segments",
        ).toBe(true);
    });
});
