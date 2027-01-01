import { RangedArray } from "vsdk/toolkit/common/dataStructures/RangedArray.js";
import { RangedArrayOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArrayOfDoubles.js";
import { NurbsCurve } from "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import type { NurbsTestDirection } from "./NurbsTestDirection.js";

/** Curve whose poles are not in a plane. */
export class SampleNurbsCurve extends NurbsCurve {
    public constructor(direction: NurbsTestDirection, rational: boolean) {
        super(
            SampleNurbsCurve.getSamplePoles(direction.getNumberOfPoles()),
            SampleNurbsCurve.getSampleWeights(direction.getNumberOfPoles(), rational),
            direction.getKnots(),
            direction.getMultiplicities(),
            direction.degree,
            direction.periodic,
        );
    }

    private static getSamplePoles(numberOfPoles: number): RangedArray<Vector3Dd> {
        const poles = new RangedArray<Vector3Dd>(1, numberOfPoles);
        for (let index = 1; index <= numberOfPoles; index++) {
            poles.setValue(index, new Vector3Dd(1.5 * index, (3 * index * index) % 7, ((5 * index) % 4) - 1));
        }
        return poles;
    }

    private static getSampleWeights(numberOfPoles: number, rational: boolean): RangedArrayOfDoubles {
        const weights = new RangedArrayOfDoubles(1, numberOfPoles);
        for (let index = 1; index <= numberOfPoles; index++) {
            weights.setValue(index, rational ? 1 + 0.25 * ((3 * index) % 5) : 1);
        }
        return weights;
    }
}
