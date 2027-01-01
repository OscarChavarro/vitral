import { RangedArray2D } from "vsdk/toolkit/common/dataStructures/RangedArray2D.js";
import { RangedArray2DOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArray2DOfDoubles.js";
import { NurbsSurface } from "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import type { NurbsTestDirection } from "./NurbsTestDirection.js";

/** Surface whose poles are not in a plane. The weights can change in each one of the parameters. */
export class SampleNurbsSurface extends NurbsSurface {
    public constructor(
        uDirection: NurbsTestDirection,
        vDirection: NurbsTestDirection,
        changesWithU: boolean,
        changesWithV: boolean,
    ) {
        super(
            SampleNurbsSurface.getSamplePoles(uDirection.getNumberOfPoles(), vDirection.getNumberOfPoles()),
            SampleNurbsSurface.getSampleWeights(
                uDirection.getNumberOfPoles(),
                vDirection.getNumberOfPoles(),
                changesWithU,
                changesWithV,
            ),
            uDirection.getKnots(),
            vDirection.getKnots(),
            uDirection.getMultiplicities(),
            vDirection.getMultiplicities(),
            uDirection.degree,
            vDirection.degree,
            uDirection.periodic,
            vDirection.periodic,
        );
    }

    private static getSamplePoles(rows: number, columns: number): RangedArray2D<Vector3Dd> {
        const poles = new RangedArray2D<Vector3Dd>(1, rows, 1, columns);
        for (let row = 1; row <= rows; row++) {
            for (let column = 1; column <= columns; column++) {
                poles.setValue(
                    row,
                    column,
                    new Vector3Dd(row + 0.1 * column, 1.5 * column, (row * row + 2 * column) % 5),
                );
            }
        }
        return poles;
    }

    private static getSampleWeights(
        rows: number,
        columns: number,
        changesWithU: boolean,
        changesWithV: boolean,
    ): RangedArray2DOfDoubles {
        const weights = new RangedArray2DOfDoubles(1, rows, 1, columns);
        for (let row = 1; row <= rows; row++) {
            for (let column = 1; column <= columns; column++) {
                weights.setValue(
                    row,
                    column,
                    (changesWithU ? 1 + 0.25 * (row % 3) : 1) * (changesWithV ? 1 + 0.5 * (column % 2) : 1),
                );
            }
        }
        return weights;
    }
}
