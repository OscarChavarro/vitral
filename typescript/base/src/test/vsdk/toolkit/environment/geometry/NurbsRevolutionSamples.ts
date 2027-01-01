import { RangedArray2D } from "vsdk/toolkit/common/dataStructures/RangedArray2D.js";
import { RangedArray2DOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArray2DOfDoubles.js";
import type { RangedArrayOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArrayOfDoubles.js";
import type { RangedArrayOfInts } from "vsdk/toolkit/common/dataStructures/RangedArrayOfInts.js";
import { NurbsSurface } from "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { NurbsTestDirection } from "./NurbsTestDirection.js";

/** A pole of the profile: distance to the axis, height and weight. */
type ProfilePole = readonly [radius: number, height: number, weight: number];

/** Exact NURBS surfaces of revolution around the z axis: u turns around it, and v goes along the profile. */
export class NurbsRevolutionSamples {
    /** With the knots of a profile of arcs of degree 2, or of segments if the degree is 1. */
    public static revolve(profile: readonly ProfilePole[], degree: number): NurbsSurface {
        const xs = [1, 1, 0, -1, -1, -1, 0, 1, 1];
        const ys = [0, 1, 1, 1, 0, -1, -1, -1, 0];
        const count = profile.length;
        const poles = new RangedArray2D<Vector3Dd>(1, 9, 1, count);
        const weights = new RangedArray2DOfDoubles(1, 9, 1, count);
        for (let i = 0; i < 9; i++) {
            for (let j = 0; j < count; j++) {
                const [radius, height, weight] = profile[j]!;
                poles.setValue(i + 1, j + 1, new Vector3Dd(radius * xs[i]!, radius * ys[i]!, height));
                weights.setValue(i + 1, j + 1, weight * (i % 2 === 1 ? Math.sqrt(0.5) : 1));
            }
        }
        const spans = (count - 1) / degree;
        return new NurbsSurface(
            poles,
            weights,
            this.getKnots(4),
            this.getKnots(spans),
            this.getMultiplicities(4, 2),
            this.getMultiplicities(spans, degree),
            2,
            degree,
        );
    }

    public static createSphere(radius: number): NurbsSurface {
        const w = Math.sqrt(0.5);
        return this.revolve(
            [
                [0, -radius, 1],
                [radius, -radius, w],
                [radius, 0, 1],
                [radius, radius, w],
                [0, radius, 1],
            ],
            2,
        );
    }

    public static createTorus(major: number, minor: number): NurbsSurface {
        const w = Math.sqrt(0.5);
        return this.revolve(
            [
                [major + minor, 0, 1],
                [major + minor, minor, w],
                [major, minor, 1],
                [major - minor, minor, w],
                [major - minor, 0, 1],
                [major - minor, -minor, w],
                [major, -minor, 1],
                [major + minor, -minor, w],
                [major + minor, 0, 1],
            ],
            2,
        );
    }

    public static createOpenCylinder(radius: number, height: number): NurbsSurface {
        return this.revolve(
            [
                [radius, 0, 1],
                [radius, height, 1],
            ],
            1,
        );
    }

    /** Waves in both directions, over the square from (0, 0) to (1, 1). */
    public static createWaves(): NurbsSurface {
        const poles = new RangedArray2D<Vector3Dd>(1, 7, 1, 7);
        for (let i = 0; i < 7; i++) {
            for (let j = 0; j < 7; j++) {
                poles.setValue(i + 1, j + 1, new Vector3Dd(i / 6, j / 6, 0.2 * Math.sin(1.9 * i) * Math.cos(1.3 * j)));
            }
        }
        const knots = this.getKnots(4);
        const multiplicities = NurbsTestDirection.toArrayOfInts([4, 1, 1, 1, 4]);
        return new NurbsSurface(poles, knots, knots, multiplicities, multiplicities, 3, 3);
    }

    private static getKnots(spans: number): RangedArrayOfDoubles {
        return NurbsTestDirection.toArrayOfDoubles(Array.from({ length: spans + 1 }, (_, index) => index));
    }

    private static getMultiplicities(spans: number, degree: number): RangedArrayOfInts {
        return NurbsTestDirection.toArrayOfInts(
            Array.from({ length: spans + 1 }, (_, index) => (index === 0 || index === spans ? degree + 1 : degree)),
        );
    }
}
