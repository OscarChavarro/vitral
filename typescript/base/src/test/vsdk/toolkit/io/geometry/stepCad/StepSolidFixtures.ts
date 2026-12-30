// Port of java/base/src/test/vsdk/toolkit/io/geometry/stepCad/StepSolidFixtures.java
import { ByteArrayInputStream } from "java/io/ByteArrayInputStream.js";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { ParametricCurve } from "vsdk/toolkit/environment/geometry/curve/ParametricCurve.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerConstructions } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.js";
import type { StepLengthUnit } from "vsdk/toolkit/io/geometry/stepCad/StepLengthUnit.js";
import { StepReader } from "vsdk/toolkit/io/geometry/stepCad/reader/StepReader.js";
import { StepWriter } from "vsdk/toolkit/io/geometry/stepCad/writer/StepWriter.js";
import { PrismFixtures } from "../../../environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PrismFixtures.js";

/** Solids and STEP texts shared by the tests of the writer and the reader. */
export class StepSolidFixtures {
    /** A box of 2 x 1 x 3 with a corner at the origin. */
    public static box(): PolyhedralBoundedSolid {
        return PrismFixtures.prism(
            [
                [0, 0],
                [2, 0],
                [2, 1],
                [0, 1],
            ],
            3.0,
        );
    }

    /** A square frame of 4 x 4 with a square hole of 2 x 2, 2 high. */
    public static frame(): PolyhedralBoundedSolid {
        const curve = new ParametricCurve();
        StepSolidFixtures.addContour(curve, [
            [0, 0],
            [4, 0],
            [4, 4],
            [0, 4],
        ]);
        curve.addPoint(null, ParametricCurve.BREAK);
        StepSolidFixtures.addContour(curve, [
            [1, 1],
            [1, 3],
            [3, 3],
            [3, 1],
        ]);
        const solid = PolyhedralBoundedSolidModeler.createBrepFromParametricCurve(curve);
        PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
            solid,
            solid.getPolygonsList().get(0),
            new Matrix4x4d().translation(0, 0, 2),
        );
        return solid;
    }

    private static addContour(curve: ParametricCurve, points: number[][]): void {
        for (const point of points) {
            curve.addPoint([new Vector3Dd(point[0]!, point[1]!, 0)], ParametricCurve.CORNER);
        }
        curve.addPoint([new Vector3Dd(points[0]![0]!, points[0]![1]!, 0)], ParametricCurve.CORNER);
    }

    public static write(solid: PolyhedralBoundedSolid, name: string | null, unit: StepLengthUnit): string {
        const out = new ByteArrayOutputStream();

        StepWriter.exportSolid(solid, out, name, unit);
        return out.toString();
    }

    public static read(text: string): PolyhedralBoundedSolid {
        return StepReader.readSolid(new ByteArrayInputStream(new TextEncoder().encode(text)));
    }

    /** The vertex positions, sorted, as "x y z" rounded to 1e-9. */
    public static positions(solid: PolyhedralBoundedSolid): string[] {
        const positions: string[] = [];
        for (let i = 0; i < solid.getVerticesList().size(); i++) {
            const p = solid.getVerticesList().get(i).getPosition();
            positions.push(
                StepSolidFixtures.round(p.x()) +
                    " " +
                    StepSolidFixtures.round(p.y()) +
                    " " +
                    StepSolidFixtures.round(p.z()),
            );
        }
        positions.sort();
        return positions;
    }

    private static round(value: number): string {
        return String(Math.round(value * 1e9) / 1e9 + 0.0);
    }

    /** How many times the text has the part. */
    public static count(text: string, part: string): number {
        let count = 0;
        for (let at = text.indexOf(part); at >= 0; at = text.indexOf(part, at + 1)) {
            count++;
        }
        return count;
    }
}
