import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { RangedArray } from "vsdk/toolkit/common/dataStructures/RangedArray.js";
import { Curve } from "vsdk/toolkit/environment/geometry/curve/Curve.js";
import { CurveSampler } from "vsdk/toolkit/environment/geometry/curve/nurbs/CurveSampler.js";
import { NurbsCurve } from "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.js";
import { GeometryCalligraphicExporter } from "vsdk/toolkit/environment/geometry/geometricProcessing/GeometryCalligraphicExporter.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { NurbsTestDirection } from "../../NurbsTestDirection.js";
import { NurbsTestReference } from "../../NurbsTestReference.js";
import { SampleNurbsCurve } from "../../SampleNurbsCurve.js";

/** Half of a circle of radius 1. */
function createHalfCircle(): NurbsCurve {
    const points = [
        new Vector3Dd(1, 0, 0),
        new Vector3Dd(1, 1, 0),
        new Vector3Dd(0, 1, 0),
        new Vector3Dd(-1, 1, 0),
        new Vector3Dd(-1, 0, 0),
    ];
    const w = Math.sqrt(0.5);
    const direction = new NurbsTestDirection(2, [0, 1, 2], [3, 2, 3], false);
    return new NurbsCurve(
        new RangedArray<Vector3Dd>(points, 0, 1, 5),
        NurbsTestDirection.toArrayOfDoubles([1, w, 1, w, 1]),
        direction.getKnots(),
        direction.getMultiplicities(),
        2,
    );
}

describe("CurveSampler", () => {
    it("has segments that follow a circle", () => {
        const circle = createHalfCircle();
        for (const deflection of [1e-2, 1e-3, 1e-4]) {
            const sampler = new CurveSampler(circle, 1, deflection);
            sampler.divide(0, 2, new ArrayList<number>());
            const points = sampler.getPoints();
            const parameters = sampler.getParameters();
            expect(points.size()).toBeGreaterThan(2);
            expect(parameters.get(0)).toBe(0);
            expect(parameters.get(points.size() - 1)).toBe(2);
            for (let i = 0; i + 1 < points.size(); i++) {
                expect(parameters.get(i)).toBeLessThan(parameters.get(i + 1));
                const middle = points
                    .get(i)
                    .add(points.get(i + 1))
                    .multiply(0.5);
                expect(1 - middle.length()).toBeLessThanOrEqual(1.01 * deflection);
            }
            expect(points.size()).toBeLessThan(3 / Math.sqrt(deflection));
        }
    });

    it("divides because of the angle when the distance does not", () => {
        const sampler = new CurveSampler(createHalfCircle(), 0.1, 10);
        sampler.divide(0, 2, new ArrayList<number>());
        const points = sampler.getPoints();
        for (let i = 0; i + 1 < points.size(); i++) {
            expect(Math.acos(Math.min(1, points.get(i).dotProduct(points.get(i + 1))))).toBeLessThanOrEqual(0.11);
        }
    });

    it("gives only the corners of a polyline", () => {
        const polyline = new SampleNurbsCurve(new NurbsTestDirection(1, [0, 1, 2, 3], [2, 1, 1, 2], false), false);
        const lines = polyline.exportToCalligraphic3DBuffer();
        expect(lines.getNumLines()).toBe(3);
        const [start, end] = lines.get3DLine(1);
        expect(start!.distance(polyline.getPole(2))).toBe(0);
        expect(end!.distance(polyline.getPole(3))).toBe(0);
    });

    it("gives a continuous line for all the curves", () => {
        for (const direction of NurbsTestReference.getNurbsTestDirections()) {
            const curve = new SampleNurbsCurve(direction, true);
            expect(curve).toBeInstanceOf(Curve);
            const lines = GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(curve)!;
            expect(lines.getNumLines()).toBeGreaterThan(0);
            expect(lines.getNumLines()).toBeLessThan(400);
            let end = curve.evaluatePoint(curve.getFirstParameter());
            expect(lines.get3DLine(0)[0]!.distance(end)).toBeLessThan(1e-12);
            end = lines.get3DLine(0)[1]!;
            for (let i = 1; i < lines.getNumLines(); i++) {
                const [next, last] = lines.get3DLine(i);
                expect(next!.distance(end)).toBe(0);
                end = last!;
            }
            expect(end.distance(curve.evaluatePoint(curve.getLastParameter()))).toBeLessThan(1e-12);
        }
    });
});
