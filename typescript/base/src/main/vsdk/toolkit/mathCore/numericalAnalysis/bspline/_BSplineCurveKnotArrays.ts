import { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "../../../common/dataStructures/RangedArrayOfInts.js";

/** Knots {0, 1} and multiplicities {degree + 1, degree + 1} of a Bezier curve. */
export class _BSplineCurveKnotArrays {
    private readonly knot: RangedArrayOfDoubles;
    private readonly multiplicity: RangedArrayOfInts;
    public constructor(degree: number) {
        this.knot = new RangedArrayOfDoubles(Float64Array.of(0.0, 1.0), 0, 1, 2);
        this.multiplicity = new RangedArrayOfInts(Int32Array.of(degree + 1, degree + 1), 0, 1, 2);
    }

    public getMultiplicity(): RangedArrayOfInts {
        return this.multiplicity;
    }

    public getKnot(): RangedArrayOfDoubles {
        return this.knot;
    }
}
