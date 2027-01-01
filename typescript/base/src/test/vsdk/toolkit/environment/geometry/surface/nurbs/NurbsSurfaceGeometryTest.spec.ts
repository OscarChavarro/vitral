import { describe, expect, it } from "vitest";
import { NurbsSurface } from "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { NurbsTestDirection } from "../../NurbsTestDirection.js";
import { NurbsTestReference } from "../../NurbsTestReference.js";
import { SampleNurbsSurface } from "../../SampleNurbsSurface.js";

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

function sample(): NurbsSurface {
    return new SampleNurbsSurface(
        new NurbsTestDirection(2, [0, 1, 3], [3, 1, 3], false),
        new NurbsTestDirection(1, [0, 1], [2, 2], false),
        true,
        true,
    );
}

describe("NurbsSurface as a geometry", () => {
    it("has a box that contains the surface", () => {
        let numberOfPointsOutside = 0;
        for (const uDirection of NurbsTestReference.getNurbsTestDirections()) {
            for (const vDirection of NurbsTestReference.getNurbsTestDirections()) {
                const surface = new SampleNurbsSurface(uDirection, vDirection, true, true);
                const bounds = new GeometryBounds();
                surface.getBounds(bounds);
                expect(bounds.getKind()).toBe(GeometryBounds.Kind.Finite);
                const uFirst = new Float64Array(1);
                const uLast = new Float64Array(1);
                const vFirst = new Float64Array(1);
                const vLast = new Float64Array(1);
                surface.computeBounds(uFirst, uLast, vFirst, vLast);
                for (let uStep = 0; uStep <= 20; uStep++) {
                    for (let vStep = 0; vStep <= 20; vStep++) {
                        const uParameter = uFirst[0]! + ((uLast[0]! - uFirst[0]!) * uStep) / 20;
                        const vParameter = vFirst[0]! + ((vLast[0]! - vFirst[0]!) * vStep) / 20;
                        if (!isInside(surface.evaluatePoint(uParameter, vParameter), bounds)) {
                            numberOfPointsOutside++;
                        }
                    }
                }
            }
        }
        expect(numberOfPointsOutside).toBe(0);
    });

    it("has the box of its poles", () => {
        const surface = sample();
        surface.setPole(1, 1, new Vector3Dd(-10, 20, -30));
        const minMax = surface.getMinMax();
        expect(minMax[0]).toBe(-10);
        expect(minMax[4]).toBe(20);
        expect(minMax[2]).toBe(-30);

        const bounds = new GeometryBounds();
        surface.getBounds(bounds);
        expect(bounds.getMinimum().y()).toBe(minMax[1]);
        expect(bounds.getMaximum().x()).toBe(minMax[3]);
        expect(bounds.getMaximum().z()).toBe(minMax[5]);

        surface.setPole(1, 1, new Vector3Dd(Infinity, 0, 0));
        surface.getBounds(bounds);
        expect(bounds.getKind()).toBe(GeometryBounds.Kind.Indeterminate);
    });

    it("has copies that are independent", () => {
        const surface = sample();
        const point = surface.evaluatePoint(0.5, 0.5);
        const copy = surface.copyGeometry();
        surface.setPole(1, 1, new Vector3Dd(100, 100, 100));

        expect(surface).toBeInstanceOf(Geometry);
        expect(copy).toBeInstanceOf(NurbsSurface);
        expect((copy as NurbsSurface).evaluatePoint(0.5, 0.5)).toEqual(point);
    });

    it("is not found by the rays", () => {
        const ray = new Ray(new Vector3Dd(0, 0, 10), new Vector3Dd(0, 0, -1));
        expect(sample().doIntersectionFirstHit(ray, new RayHit())).toBe(false);
    });
});
