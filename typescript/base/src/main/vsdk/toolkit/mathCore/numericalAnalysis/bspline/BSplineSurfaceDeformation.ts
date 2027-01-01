import type { RangedArray2D } from "../../../common/dataStructures/RangedArray2D.js";
import type { RangedArray2DOfDoubles } from "../../../common/dataStructures/RangedArray2DOfDoubles.js";
import type { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import type { Vector3Dd } from "../../linealAlgebra/Vector3Dd.js";
import { BSplineCurveDeformation } from "./BSplineCurveDeformation.js";

/**
 * Moves poles of a B-spline surface so that one of its points reaches a given position.
 *
 * It was part of the `BSplSLib` of OCCT.
 */
export class BSplineSurfaceDeformation {
    /**
     * Find the new poles which allows an old point (with a
     * given u,v as parameters) to reach a new position
     * uFirstPole,uLastPole indicate the range of poles we can
     * move for U
     * (1, UNbPoles-1) or (2, UNbPoles) -> no constraint
     * for one side in U
     * (2, UNbPoles-1) -> the ends are enforced for U
     * don't enter (1,getNumberOfPoles) and (1,VNbPoles)
     * -> error: rigid move
     * if problem in BSplineBasis calculation, or if the poles
     * of the ranges have no influence on the point, no change
     * for the surface and
     * uFirstModifiedPole, vLastModifiedPole = 0
     * vFirstModifiedPole, vLastModifiedPole = 0
     * In a periodic direction the first index is greater than
     * the last one if the poles that move pass from the last
     * one to the first one
     */
    public static movePoint(
        uParameter: number,
        vParameter: number,
        displacement: Vector3Dd,
        uFirstPole: number,
        uLastPole: number,
        vFirstPole: number,
        vLastPole: number,
        uDegree: number,
        vDegree: number,
        rational: boolean,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        uFlatKnots: RangedArrayOfDoubles,
        vFlatKnots: RangedArrayOfDoubles,
        uFirstModifiedPole: Int32Array,
        uLastModifiedPole: Int32Array,
        vFirstModifiedPole: Int32Array,
        vLastModifiedPole: Int32Array,
        newPoles: RangedArray2D<Vector3Dd>,
    ): void {
        for (let row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
            for (let column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                newPoles.setValue(row, column, poles.getValue(row, column));
            }
        }

        const uShares = new BSplineCurveDeformation.PoleShares(
            uParameter,
            uDegree,
            uFlatKnots,
            poles.getNumberOfRows(),
            uFirstPole,
            uLastPole,
        );
        const vShares = new BSplineCurveDeformation.PoleShares(
            vParameter,
            vDegree,
            vFlatKnots,
            poles.getNumberOfColumns(),
            vFirstPole,
            vLastPole,
        );
        if (uShares.isEmpty() || vShares.isEmpty()) {
            uFirstModifiedPole[0] = 0;
            uLastModifiedPole[0] = 0;
            vFirstModifiedPole[0] = 0;
            vLastModifiedPole[0] = 0;
            return;
        }
        uFirstModifiedPole[0] = uShares.getFirstMovedPole();
        uLastModifiedPole[0] = uShares.getLastMovedPole();
        vFirstModifiedPole[0] = vShares.getFirstMovedPole();
        vLastModifiedPole[0] = vShares.getLastMovedPole();

        // compute the vector of displacement
        let distributedShare = 0.0;
        let totalWeight = 0.0;
        for (let uFunctionIndex = 0; uFunctionIndex < uShares.getNumberOfFunctions(); uFunctionIndex++) {
            for (let vFunctionIndex = 0; vFunctionIndex < vShares.getNumberOfFunctions(); vFunctionIndex++) {
                let functionValue: number;
                if (rational) {
                    functionValue =
                        weights!.getValue(uShares.getPole(uFunctionIndex), vShares.getPole(vFunctionIndex)) *
                        uShares.getValue(uFunctionIndex) *
                        vShares.getValue(vFunctionIndex);
                    totalWeight += functionValue;
                } else {
                    functionValue = uShares.getValue(uFunctionIndex) * vShares.getValue(vFunctionIndex);
                }
                if (uShares.isMovable(uFunctionIndex) && vShares.isMovable(vFunctionIndex)) {
                    distributedShare +=
                        (1 / (uShares.getDistance(uFunctionIndex) + vShares.getDistance(vFunctionIndex) + 1)) *
                        functionValue;
                }
            }
        }
        const coefficient = rational ? totalWeight / distributedShare : 1 / distributedShare;

        // compute the new poles
        for (let uFunctionIndex = 0; uFunctionIndex < uShares.getNumberOfFunctions(); uFunctionIndex++) {
            for (let vFunctionIndex = 0; vFunctionIndex < vShares.getNumberOfFunctions(); vFunctionIndex++) {
                if (uShares.isMovable(uFunctionIndex) && vShares.isMovable(vFunctionIndex)) {
                    const share =
                        coefficient / (uShares.getDistance(uFunctionIndex) + vShares.getDistance(vFunctionIndex) + 1);
                    const row = uShares.getPole(uFunctionIndex);
                    const column = vShares.getPole(vFunctionIndex);
                    newPoles.setValue(row, column, poles.getValue(row, column).add(displacement.multiply(share)));
                }
            }
        }
    }
}
