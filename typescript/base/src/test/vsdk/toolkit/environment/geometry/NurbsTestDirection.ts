import { RangedArrayOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "vsdk/toolkit/common/dataStructures/RangedArrayOfInts.js";

/** Degree and knots of a curve, or of one of the parameters of a surface. */
export class NurbsTestDirection {
    public constructor(
        public readonly degree: number,
        public readonly knotValues: readonly number[],
        public readonly multiplicityValues: readonly number[],
        public readonly periodic: boolean,
    ) {}

    public getNumberOfPoles(): number {
        let total = this.periodic ? -this.multiplicityValues[this.multiplicityValues.length - 1]! : -this.degree - 1;
        for (const multiplicity of this.multiplicityValues) {
            total += multiplicity;
        }
        return total;
    }

    public getKnots(): RangedArrayOfDoubles {
        return NurbsTestDirection.toArrayOfDoubles(this.knotValues);
    }

    public getMultiplicities(): RangedArrayOfInts {
        return NurbsTestDirection.toArrayOfInts(this.multiplicityValues);
    }

    public static toArrayOfDoubles(values: readonly number[]): RangedArrayOfDoubles {
        return new RangedArrayOfDoubles(Float64Array.from(values), 0, 1, values.length);
    }

    public static toArrayOfInts(values: readonly number[]): RangedArrayOfInts {
        return new RangedArrayOfInts(Int32Array.from(values), 0, 1, values.length);
    }
}
