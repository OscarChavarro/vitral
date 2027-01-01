import type { RangedArray2D } from "../../../common/dataStructures/RangedArray2D.js";
import type { RangedArray2DOfDoubles } from "../../../common/dataStructures/RangedArray2DOfDoubles.js";
import { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import type { RangedArrayOfInts } from "../../../common/dataStructures/RangedArrayOfInts.js";
import type { Vector3Dd } from "../../linealAlgebra/Vector3Dd.js";
import { BSplineKnotAlgorithms } from "./BSplineKnotAlgorithms.js";

/**
 * Computes the tolerances in the parameters of a B-spline surface that correspond to a tolerance in the space.
 *
 * It was part of the `BSplSLib` of OCCT.
 */
export class BSplineSurfaceParametricTolerance {
    /**
     * Given a tolerance in 3D space returns two
     * tolerances, one in U one in V such that for
     * all (u1,v1) and (u0,v0) in the domain of
     * the surface f(u,v) we have :
     * | u1 - u0 | < uTolerance and
     * | v1 - v0 | < vTolerance
     * we have |f (u1,v1) - f (u0,v0)| < tolerance3D
     */
    public static computeParametricTolerance(
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        uKnots: RangedArrayOfDoubles,
        vKnots: RangedArrayOfDoubles,
        uMultiplicities: RangedArrayOfInts,
        vMultiplicities: RangedArrayOfInts,
        uDegree: number,
        vDegree: number,
        uRational: boolean,
        vRational: boolean,
        uPeriodic: boolean,
        vPeriodic: boolean,
        tolerance3D: number,
        uTolerance: Float64Array,
        vTolerance: Float64Array,
    ): void {
        let difference: number;
        let derivativeBound: number;
        let minimumWeight = 0;
        let inverseKnotDistance: number;
        const maximumDerivative = new Float64Array(2);

        maximumDerivative[0] = maximumDerivative[1] = 0.0;

        let mainPoleIndex: number;
        let crossPoleIndex: number;
        let firstNeighborPoleIndex: number;
        let secondNeighborPoleIndex: number;
        let previousPoleIndex: number;
        const upper = new Int32Array(2);
        const lower = new Int32Array(2);
        const polesLength = new Int32Array(2);
        const numberOfFunctions = new Int32Array(2);
        const numberOfFlatKnots = new Int32Array(2);

        numberOfFlatKnots[0] = BSplineKnotAlgorithms.getKnotSequenceLength(uMultiplicities, uDegree, uPeriodic);
        numberOfFlatKnots[1] = BSplineKnotAlgorithms.getKnotSequenceLength(vMultiplicities, vDegree, vPeriodic);
        const uFlatKnots = new RangedArrayOfDoubles(1, numberOfFlatKnots[0]!);
        const vFlatKnots = new RangedArrayOfDoubles(1, numberOfFlatKnots[1]!);
        BSplineKnotAlgorithms.computeKnotSequence(uKnots, uMultiplicities, uDegree, uPeriodic, uFlatKnots);
        BSplineKnotAlgorithms.computeKnotSequence(vKnots, vMultiplicities, vDegree, vPeriodic, vFlatKnots);
        const rowLength = poles.getRowLength();
        const columnLength = poles.getColLength();
        if (uRational || vRational) {
            const numberOfWeights = rowLength * columnLength;
            const weightGrid = weights;
            const weightArray = weightGrid!.getData();
            const weightArrayOffset = weightGrid!.getPosition(weightGrid!.getLowerRow(), weightGrid!.getLowerCol());
            minimumWeight = weightArray[weightArrayOffset]!;

            for (let weightIndex = 1; weightIndex < numberOfWeights; weightIndex++) {
                const weight = weightArray[weightArrayOffset + weightIndex]!;
                if (minimumWeight > weight) {
                    minimumWeight = weight;
                }
            }
        }
        const uOrder = uDegree + 1;
        const vOrder = vDegree + 1;
        numberOfFunctions[0] = numberOfFlatKnots[0]! - uOrder;
        numberOfFunctions[1] = numberOfFlatKnots[1]! - vOrder;
        polesLength[0] = columnLength;
        polesLength[1] = rowLength;
        if (uRational) {
            const doubleUDegree = uDegree << 1;
            const doubleVDegree = vDegree << 1;

            for (let mainIndex = 2; mainIndex <= numberOfFunctions[0]!; mainIndex++) {
                mainPoleIndex = ((mainIndex - 1) % polesLength[0]!) + 1;
                previousPoleIndex = ((mainIndex - 2) % polesLength[0]!) + 1;
                inverseKnotDistance = uFlatKnots.getValue(mainIndex + uDegree) - uFlatKnots.getValue(mainIndex);
                inverseKnotDistance = 1.0 / inverseKnotDistance;
                lower[0] = mainIndex - uOrder;
                if (lower[0]! < 1) {
                    lower[0] = 1;
                }
                upper[0] = mainIndex + doubleUDegree + 1;
                if (upper[0]! > numberOfFunctions[0]!) {
                    upper[0] = numberOfFunctions[0]!;
                }

                for (let crossIndex = 1; crossIndex <= numberOfFunctions[1]!; crossIndex++) {
                    crossPoleIndex = ((crossIndex - 1) % polesLength[1]!) + 1;
                    lower[1] = crossIndex - vOrder;
                    if (lower[1]! < 1) {
                        lower[1] = 1;
                    }
                    upper[1] = crossIndex + doubleVDegree + 1;
                    if (upper[1]! > numberOfFunctions[1]!) {
                        upper[1] = numberOfFunctions[1]!;
                    }
                    const pole = poles.getValue(mainPoleIndex, crossPoleIndex);
                    const weight = weights!.getValue(mainPoleIndex, crossPoleIndex);
                    const previousPole = poles.getValue(previousPoleIndex, crossPoleIndex);
                    const previousWeight = weights!.getValue(previousPoleIndex, crossPoleIndex);
                    const poleX = pole.x();
                    const poleY = pole.y();
                    const poleZ = pole.z();
                    const previousPoleX = previousPole.x();
                    const previousPoleY = previousPole.y();
                    const previousPoleZ = previousPole.z();

                    for (let firstNeighbor = lower[0]!; firstNeighbor <= upper[0]!; firstNeighbor++) {
                        firstNeighborPoleIndex = ((firstNeighbor - 1) % polesLength[0]!) + 1;

                        for (let secondNeighbor = lower[1]!; secondNeighbor <= upper[1]!; secondNeighbor++) {
                            derivativeBound = 0.0;
                            secondNeighborPoleIndex = ((secondNeighbor - 1) % polesLength[1]!) + 1;
                            const neighborPole = poles.getValue(firstNeighborPoleIndex, secondNeighborPoleIndex);
                            const neighborX = neighborPole.x();
                            const neighborY = neighborPole.y();
                            const neighborZ = neighborPole.z();
                            difference = (neighborX - poleX) * weight;
                            difference -= (neighborX - previousPoleX) * previousWeight;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            difference = (neighborY - poleY) * weight;
                            difference -= (neighborY - previousPoleY) * previousWeight;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            difference = (neighborZ - poleZ) * weight;
                            difference -= (neighborZ - previousPoleZ) * previousWeight;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            derivativeBound *= inverseKnotDistance;
                            if (maximumDerivative[0]! < derivativeBound) {
                                maximumDerivative[0] = derivativeBound;
                            }
                        }
                    }
                }
            }
            maximumDerivative[0]! /= minimumWeight;
        } else {
            for (let mainIndex = 2; mainIndex <= numberOfFunctions[0]!; mainIndex++) {
                mainPoleIndex = ((mainIndex - 1) % polesLength[0]!) + 1;
                previousPoleIndex = ((mainIndex - 2) % polesLength[0]!) + 1;
                inverseKnotDistance = uFlatKnots.getValue(mainIndex + uDegree) - uFlatKnots.getValue(mainIndex);
                inverseKnotDistance = 1.0 / inverseKnotDistance;

                for (let crossIndex = 1; crossIndex <= numberOfFunctions[1]!; crossIndex++) {
                    crossPoleIndex = ((crossIndex - 1) % polesLength[1]!) + 1;
                    derivativeBound = 0.0;
                    const pole = poles.getValue(mainPoleIndex, crossPoleIndex);
                    const previousPole = poles.getValue(previousPoleIndex, crossPoleIndex);
                    difference = pole.x() - previousPole.x();
                    if (difference < 0) {
                        difference = -difference;
                    }
                    derivativeBound += difference;
                    difference = pole.y() - previousPole.y();
                    if (difference < 0) {
                        difference = -difference;
                    }
                    derivativeBound += difference;
                    difference = pole.z() - previousPole.z();
                    if (difference < 0) {
                        difference = -difference;
                    }
                    derivativeBound += difference;
                    derivativeBound *= inverseKnotDistance;
                    if (maximumDerivative[0]! < derivativeBound) {
                        maximumDerivative[0] = derivativeBound;
                    }
                }
            }
        }
        maximumDerivative[0]! *= uDegree;
        if (vRational) {
            const doubleUDegree = uDegree << 1;
            const doubleVDegree = vDegree << 1;

            for (let mainIndex = 2; mainIndex <= numberOfFunctions[1]!; mainIndex++) {
                mainPoleIndex = ((mainIndex - 1) % polesLength[1]!) + 1;
                previousPoleIndex = ((mainIndex - 2) % polesLength[1]!) + 1;
                inverseKnotDistance = vFlatKnots.getValue(mainIndex + vDegree) - vFlatKnots.getValue(mainIndex);
                inverseKnotDistance = 1.0 / inverseKnotDistance;
                lower[0] = mainIndex - vOrder;
                if (lower[0]! < 1) {
                    lower[0] = 1;
                }
                upper[0] = mainIndex + doubleVDegree + 1;
                if (upper[0]! > numberOfFunctions[1]!) {
                    upper[0] = numberOfFunctions[1]!;
                }

                for (let crossIndex = 1; crossIndex <= numberOfFunctions[0]!; crossIndex++) {
                    crossPoleIndex = ((crossIndex - 1) % polesLength[0]!) + 1;
                    lower[1] = crossIndex - uOrder;
                    if (lower[1]! < 1) {
                        lower[1] = 1;
                    }
                    upper[1] = crossIndex + doubleUDegree + 1;
                    if (upper[1]! > numberOfFunctions[0]!) {
                        upper[1] = numberOfFunctions[0]!;
                    }
                    const pole = poles.getValue(crossPoleIndex, mainPoleIndex);
                    const weight = weights!.getValue(crossPoleIndex, mainPoleIndex);
                    const previousPole = poles.getValue(crossPoleIndex, previousPoleIndex);
                    const previousWeight = weights!.getValue(crossPoleIndex, previousPoleIndex);
                    const poleX = pole.x();
                    const poleY = pole.y();
                    const poleZ = pole.z();
                    const previousPoleX = previousPole.x();
                    const previousPoleY = previousPole.y();
                    const previousPoleZ = previousPole.z();

                    for (let firstNeighbor = lower[0]!; firstNeighbor <= upper[0]!; firstNeighbor++) {
                        firstNeighborPoleIndex = ((firstNeighbor - 1) % polesLength[1]!) + 1;

                        for (let secondNeighbor = lower[1]!; secondNeighbor <= upper[1]!; secondNeighbor++) {
                            derivativeBound = 0.0;
                            secondNeighborPoleIndex = ((secondNeighbor - 1) % polesLength[0]!) + 1;
                            const neighborPole = poles.getValue(secondNeighborPoleIndex, firstNeighborPoleIndex);
                            const neighborX = neighborPole.x();
                            const neighborY = neighborPole.y();
                            const neighborZ = neighborPole.z();
                            difference = (neighborX - poleX) * weight;
                            difference -= (neighborX - previousPoleX) * previousWeight;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            difference = (neighborY - poleY) * weight;
                            difference -= (neighborY - previousPoleY) * previousWeight;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            difference = (neighborZ - poleZ) * weight;
                            difference -= (neighborZ - previousPoleZ) * previousWeight;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            derivativeBound *= inverseKnotDistance;
                            if (maximumDerivative[1]! < derivativeBound) {
                                maximumDerivative[1] = derivativeBound;
                            }
                        }
                    }
                }
            }
            maximumDerivative[1]! /= minimumWeight;
        } else {
            for (let mainIndex = 2; mainIndex <= numberOfFunctions[1]!; mainIndex++) {
                mainPoleIndex = ((mainIndex - 1) % polesLength[1]!) + 1;
                previousPoleIndex = ((mainIndex - 2) % polesLength[1]!) + 1;
                inverseKnotDistance = vFlatKnots.getValue(mainIndex + vDegree) - vFlatKnots.getValue(mainIndex);
                inverseKnotDistance = 1.0 / inverseKnotDistance;

                for (let crossIndex = 1; crossIndex <= numberOfFunctions[0]!; crossIndex++) {
                    crossPoleIndex = ((crossIndex - 1) % polesLength[0]!) + 1;
                    derivativeBound = 0.0;
                    const pole = poles.getValue(crossPoleIndex, mainPoleIndex);
                    const previousPole = poles.getValue(crossPoleIndex, previousPoleIndex);
                    difference = pole.x() - previousPole.x();
                    if (difference < 0) {
                        difference = -difference;
                    }
                    derivativeBound += difference;
                    difference = pole.y() - previousPole.y();
                    if (difference < 0) {
                        difference = -difference;
                    }
                    derivativeBound += difference;
                    difference = pole.z() - previousPole.z();
                    if (difference < 0) {
                        difference = -difference;
                    }
                    derivativeBound += difference;
                    derivativeBound *= inverseKnotDistance;
                    if (maximumDerivative[1]! < derivativeBound) {
                        maximumDerivative[1] = derivativeBound;
                    }
                }
            }
        }
        maximumDerivative[1]! *= vDegree;
        maximumDerivative[0]! *= Math.sqrt(2.0);
        maximumDerivative[1]! *= Math.sqrt(2.0);
        if (maximumDerivative[0]! !== 0.0 && maximumDerivative[1]! !== 0.0) {
            uTolerance[0] = tolerance3D / maximumDerivative[0]!;
            vTolerance[0] = tolerance3D / maximumDerivative[1]!;
        } else {
            uTolerance[0] = vTolerance[0] = 0.0;
        }
    }
}
