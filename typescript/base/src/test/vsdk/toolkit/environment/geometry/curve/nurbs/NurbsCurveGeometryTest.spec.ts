import { describe, expect, it } from "vitest";
import { NurbsCurve } from "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { NurbsTestDirection } from "../../NurbsTestDirection.js";
import { NurbsTestReference } from "../../NurbsTestReference.js";
import { SampleNurbsCurve } from "../../SampleNurbsCurve.js";

/** The evaluation is rounded, so a point can be out of the box by less than this value. */
const TOLERANCE = 1e-12;

function isInside(point: Vector3Dd, bounds: GeometryBounds): boolean {
    const minimum = bounds.getMinimum();
    const maximum = bounds.getMaximum();
    return (
        point.x() >= minimum.x() - TOLERANCE &&
        point.y() >= minimum.y() - TOLERANCE &&
        point.z() >= minimum.z() - TOLERANCE &&
        point.x() <= maximum.x() + TOLERANCE &&
        point.y() <= maximum.y() + TOLERANCE &&
        point.z() <= maximum.z() + TOLERANCE
    );
}

function sample(): NurbsCurve {
    return new SampleNurbsCurve(new NurbsTestDirection(2, [0, 1, 3], [3, 1, 3], false), true);
}

describe("NurbsCurve as a geometry", () => {
    it("has a box that contains the curve", () => {
        let numberOfPointsOutside = 0;
        for (const direction of NurbsTestReference.getNurbsTestDirections()) {
            for (const rational of [false, true]) {
                const curve = new SampleNurbsCurve(direction, rational);
                const bounds = new GeometryBounds();
                curve.getBounds(bounds);
                expect(bounds.getKind()).toBe(GeometryBounds.Kind.Finite);
                const first = curve.getFirstParameter();
                const last = curve.getLastParameter();
                for (let step = 0; step <= 100; step++) {
                    if (!isInside(curve.evaluatePoint(first + ((last - first) * step) / 100), bounds)) {
                        numberOfPointsOutside++;
                    }
                }
            }
        }
        expect(numberOfPointsOutside).toBe(0);
    });

    it("has the box of its poles", () => {
        const curve = sample();
        curve.setPole(1, new Vector3Dd(-10, 20, -30));
        const minMax = curve.getMinMax();
        expect(minMax[0]).toBe(-10);
        expect(minMax[4]).toBe(20);
        expect(minMax[2]).toBe(-30);

        const bounds = new GeometryBounds();
        curve.getBounds(bounds);
        expect(bounds.getMinimum().y()).toBe(minMax[1]);
        expect(bounds.getMaximum().x()).toBe(minMax[3]);
        expect(bounds.getMaximum().z()).toBe(minMax[5]);

        curve.setPole(1, new Vector3Dd(Infinity, 0, 0));
        curve.getBounds(bounds);
        expect(bounds.getKind()).toBe(GeometryBounds.Kind.Indeterminate);
    });

    it("has copies that are independent", () => {
        const curve = sample();
        const point = curve.evaluatePoint(0.5);
        const copy = curve.copyGeometry();
        curve.setPole(1, new Vector3Dd(100, 100, 100));

        expect(curve).toBeInstanceOf(Geometry);
        expect(copy).toBeInstanceOf(NurbsCurve);
        expect((copy as NurbsCurve).evaluatePoint(0.5)).toEqual(point);
    });

    it("is not found by the rays", () => {
        const ray = new Ray(new Vector3Dd(0, 0, 10), new Vector3Dd(0, 0, -1));
        expect(sample().doIntersectionFirstHit(ray, new RayHit())).toBe(false);
    });
});
