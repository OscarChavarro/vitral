import { Double } from "../../../../../java/lang/Double.js";
import type { RangedArray } from "../../../common/dataStructures/RangedArray.js";
import { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import type { Vector3Dd } from "../../linealAlgebra/Vector3Dd.js";
import { PolynomialAlgorithms } from "../polynomial/PolynomialAlgorithms.js";
import { _BSplineCurveTraits } from "./_BSplineCurveTraits.js";

/**
 * Converts a tolerance in the space of a B-spline curve to a tolerance in its parameter, with an upper bound of the derivative.
 *
 * It was part of the `BSplCLib` of OCCT.
 */
export class BSplineCurveParametricTolerance {
    /**
     * given a tolerance in 3D space returns a
     * tolerance in U parameter space such that
     * all u1 and u0 in the domain of the curve f(u)
     * | u1 - u0 | < uTolerance and
     * we have |f (u1) - f (u0)| < tolerance3D
     */
    public static computeParametricTolerance(
        poles: Float64Array,
        polesOffset: number,
        dimension: number,
        numberOfPoles: number,
        weights: RangedArrayOfDoubles | null,
        flatKnots: RangedArrayOfDoubles,
        degree: number,
        tolerance3D: number,
    ): number;

    /**
     * given a tolerance in 3D space returns a
     * tolerance in U parameter space such that
     * all u1 and u0 in the domain of the curve f(u)
     * | u1 - u0 | < uTolerance and
     * we have |f (u1) - f (u0)| < tolerance3D
     */
    public static computeParametricTolerance<Point>(
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        numberOfPoles: number,
        flatKnots: RangedArrayOfDoubles,
        degree: number,
        tolerance3D: number,
    ): number;
    public static computeParametricTolerance(...args: unknown[]): number {
        if (args[0] instanceof Float64Array) {
            return BSplineCurveParametricTolerance.computeParametricToleranceOfCoordinates(
                ...(args as [
                    poles: Float64Array,
                    polesOffset: number,
                    dimension: number,
                    numberOfPoles: number,
                    weights: RangedArrayOfDoubles | null,
                    flatKnots: RangedArrayOfDoubles,
                    degree: number,
                    tolerance3D: number,
                ]),
            );
        }
        return BSplineCurveParametricTolerance.computeParametricToleranceOfRangedPoles(
            ...(args as [
                poles: RangedArray<Vector3Dd>,
                weights: RangedArrayOfDoubles | null,
                numberOfPoles: number,
                flatKnots: RangedArrayOfDoubles,
                degree: number,
                tolerance3D: number,
            ]),
        );
    }

    private static computeParametricToleranceOfCoordinates(
        poles: Float64Array,
        polesOffset: number,
        dimension: number,
        numberOfPoles: number,
        weights: RangedArrayOfDoubles | null,
        flatKnots: RangedArrayOfDoubles,
        degree: number,
        tolerance3D: number,
    ): number {
        let uTolerance: number;
        let poleIndex: number;
        let neighborCoordinateIndex: number;
        let coordinateIndex: number;
        let lower: number;
        let upper: number;
        let previousPoleIndex: number;
        let previousCoordinateIndex: number;
        const order = degree + 1;
        const neighborSpan = (degree << 1) + 1;
        let derivativeBound: number;
        let difference: number;
        let weight: number;
        let minimumWeight: number;
        let inverseKnotDistance: number;
        let poleX: number;
        let poleY: number;
        let poleZ: number;
        let previousPoleX: number;
        let previousPoleY: number;
        let previousPoleZ: number;
        let poleWeight: number;
        let previousPoleWeight: number;
        const knotArray = flatKnots.getData();
        const knotArrayOffset = flatKnots.getPosition(flatKnots.getLower());
        const poleArray = poles;
        const poleArrayOffset = polesOffset;
        let maximumDerivative = 0.0;
        const numberOfFunctions = flatKnots.getLength() - order;
        switch (dimension) {
            case 2: {
                if (weights !== null) {
                    const weightArray = weights.getData();
                    const weightArrayOffset = weights.getPosition(weights.getLower());
                    minimumWeight = weightArray[weightArrayOffset]!;

                    for (let weightIndex = 1; weightIndex < numberOfPoles; weightIndex++) {
                        weight = weightArray[weightArrayOffset + weightIndex]!;
                        if (weight < minimumWeight) {
                            minimumWeight = weight;
                        }
                    }

                    for (let functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                        poleIndex = functionIndex % numberOfPoles;
                        coordinateIndex = poleIndex << 1;
                        previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                        previousCoordinateIndex = previousPoleIndex << 1;
                        poleX = poleArray[poleArrayOffset + coordinateIndex]!;
                        coordinateIndex++;
                        poleY = poleArray[poleArrayOffset + coordinateIndex]!;
                        previousPoleX = poleArray[poleArrayOffset + previousCoordinateIndex]!;
                        previousCoordinateIndex++;
                        previousPoleY = poleArray[poleArrayOffset + previousCoordinateIndex]!;
                        poleWeight = weightArray[weightArrayOffset + poleIndex]!;
                        previousPoleWeight = weightArray[weightArrayOffset + previousPoleIndex]!;
                        inverseKnotDistance =
                            knotArray[knotArrayOffset + functionIndex + degree]! -
                            knotArray[knotArrayOffset + functionIndex]!;
                        inverseKnotDistance = 1.0 / inverseKnotDistance;
                        lower = functionIndex - order;
                        if (lower < 0) {
                            lower = 0;
                        }
                        upper = neighborSpan + functionIndex;
                        if (upper > numberOfFunctions) {
                            upper = numberOfFunctions;
                        }

                        for (let neighbor = lower; neighbor < upper; neighbor++) {
                            neighborCoordinateIndex = neighbor % numberOfPoles;
                            neighborCoordinateIndex = neighborCoordinateIndex << 1;
                            derivativeBound = 0.0;
                            difference =
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - poleX) * poleWeight -
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - previousPoleX) *
                                    previousPoleWeight;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            neighborCoordinateIndex++;
                            difference =
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - poleY) * poleWeight -
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - previousPoleY) *
                                    previousPoleWeight;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            derivativeBound *= inverseKnotDistance;
                            if (maximumDerivative < derivativeBound) {
                                maximumDerivative = derivativeBound;
                            }
                        }
                    }
                    maximumDerivative /= minimumWeight;
                } else {
                    for (let functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                        poleIndex = functionIndex % numberOfPoles;
                        poleIndex = poleIndex << 1;
                        previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                        previousPoleIndex = previousPoleIndex << 1;
                        inverseKnotDistance =
                            knotArray[knotArrayOffset + functionIndex + degree]! -
                            knotArray[knotArrayOffset + functionIndex]!;
                        inverseKnotDistance = 1.0 / inverseKnotDistance;
                        derivativeBound = 0.0;
                        difference =
                            poleArray[poleArrayOffset + poleIndex]! - poleArray[poleArrayOffset + previousPoleIndex]!;
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        poleIndex++;
                        previousPoleIndex++;
                        difference =
                            poleArray[poleArrayOffset + poleIndex]! - poleArray[poleArrayOffset + previousPoleIndex]!;
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        derivativeBound *= inverseKnotDistance;
                        if (maximumDerivative < derivativeBound) {
                            maximumDerivative = derivativeBound;
                        }
                    }
                }
                break;
            }
            case 3: {
                if (weights !== null) {
                    const weightArray = weights.getData();
                    const weightArrayOffset = weights.getPosition(weights.getLower());
                    minimumWeight = weightArray[weightArrayOffset]!;

                    for (let weightIndex = 1; weightIndex < numberOfPoles; weightIndex++) {
                        weight = weightArray[weightArrayOffset + weightIndex]!;
                        if (weight < minimumWeight) {
                            minimumWeight = weight;
                        }
                    }

                    for (let functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                        poleIndex = functionIndex % numberOfPoles;
                        coordinateIndex = (poleIndex << 1) + poleIndex;
                        previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                        previousCoordinateIndex = (previousPoleIndex << 1) + previousPoleIndex;
                        poleX = poleArray[poleArrayOffset + coordinateIndex]!;
                        coordinateIndex++;
                        poleY = poleArray[poleArrayOffset + coordinateIndex]!;
                        coordinateIndex++;
                        poleZ = poleArray[poleArrayOffset + coordinateIndex]!;
                        previousPoleX = poleArray[poleArrayOffset + previousCoordinateIndex]!;
                        previousCoordinateIndex++;
                        previousPoleY = poleArray[poleArrayOffset + previousCoordinateIndex]!;
                        previousCoordinateIndex++;
                        previousPoleZ = poleArray[poleArrayOffset + previousCoordinateIndex]!;
                        poleWeight = weightArray[weightArrayOffset + poleIndex]!;
                        previousPoleWeight = weightArray[weightArrayOffset + previousPoleIndex]!;
                        inverseKnotDistance =
                            knotArray[knotArrayOffset + functionIndex + degree]! -
                            knotArray[knotArrayOffset + functionIndex]!;
                        inverseKnotDistance = 1.0 / inverseKnotDistance;
                        lower = functionIndex - order;
                        if (lower < 0) {
                            lower = 0;
                        }
                        upper = neighborSpan + functionIndex;
                        if (upper > numberOfFunctions) {
                            upper = numberOfFunctions;
                        }

                        for (let neighbor = lower; neighbor < upper; neighbor++) {
                            neighborCoordinateIndex = neighbor % numberOfPoles;
                            neighborCoordinateIndex = (neighborCoordinateIndex << 1) + neighborCoordinateIndex;
                            derivativeBound = 0.0;
                            difference =
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - poleX) * poleWeight -
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - previousPoleX) *
                                    previousPoleWeight;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            neighborCoordinateIndex++;
                            difference =
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - poleY) * poleWeight -
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - previousPoleY) *
                                    previousPoleWeight;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            neighborCoordinateIndex++;
                            difference =
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - poleZ) * poleWeight -
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - previousPoleZ) *
                                    previousPoleWeight;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            derivativeBound *= inverseKnotDistance;
                            if (maximumDerivative < derivativeBound) {
                                maximumDerivative = derivativeBound;
                            }
                        }
                    }
                    maximumDerivative /= minimumWeight;
                } else {
                    for (let functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                        poleIndex = functionIndex % numberOfPoles;
                        poleIndex = (poleIndex << 1) + poleIndex;
                        previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                        previousPoleIndex = (previousPoleIndex << 1) + previousPoleIndex;
                        inverseKnotDistance =
                            knotArray[knotArrayOffset + functionIndex + degree]! -
                            knotArray[knotArrayOffset + functionIndex]!;
                        inverseKnotDistance = 1.0 / inverseKnotDistance;
                        derivativeBound = 0.0;
                        difference =
                            poleArray[poleArrayOffset + poleIndex]! - poleArray[poleArrayOffset + previousPoleIndex]!;
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        poleIndex++;
                        previousPoleIndex++;
                        difference =
                            poleArray[poleArrayOffset + poleIndex]! - poleArray[poleArrayOffset + previousPoleIndex]!;
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        poleIndex++;
                        previousPoleIndex++;
                        difference =
                            poleArray[poleArrayOffset + poleIndex]! - poleArray[poleArrayOffset + previousPoleIndex]!;
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        derivativeBound *= inverseKnotDistance;
                        if (maximumDerivative < derivativeBound) {
                            maximumDerivative = derivativeBound;
                        }
                    }
                }
                break;
            }
            case 4: {
                if (weights !== null) {
                    const weightArray = weights.getData();
                    const weightArrayOffset = weights.getPosition(weights.getLower());
                    minimumWeight = weightArray[weightArrayOffset]!;

                    for (let weightIndex = 1; weightIndex < numberOfPoles; weightIndex++) {
                        weight = weightArray[weightArrayOffset + weightIndex]!;
                        if (weight < minimumWeight) {
                            minimumWeight = weight;
                        }
                    }

                    for (let functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                        poleIndex = functionIndex % numberOfPoles;
                        coordinateIndex = poleIndex << 2;
                        previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                        previousCoordinateIndex = previousPoleIndex << 2;
                        poleX = poleArray[poleArrayOffset + coordinateIndex]!;
                        coordinateIndex++;
                        poleY = poleArray[poleArrayOffset + coordinateIndex]!;
                        coordinateIndex++;
                        poleZ = poleArray[poleArrayOffset + coordinateIndex]!;
                        coordinateIndex++;
                        const poleW = poleArray[poleArrayOffset + coordinateIndex]!;
                        previousPoleX = poleArray[poleArrayOffset + previousCoordinateIndex]!;
                        previousCoordinateIndex++;
                        previousPoleY = poleArray[poleArrayOffset + previousCoordinateIndex]!;
                        previousCoordinateIndex++;
                        previousPoleZ = poleArray[poleArrayOffset + previousCoordinateIndex]!;
                        previousCoordinateIndex++;
                        const previousPoleW = poleArray[poleArrayOffset + previousCoordinateIndex]!;
                        poleWeight = weightArray[weightArrayOffset + poleIndex]!;
                        previousPoleWeight = weightArray[weightArrayOffset + previousPoleIndex]!;
                        inverseKnotDistance =
                            knotArray[knotArrayOffset + functionIndex + degree]! -
                            knotArray[knotArrayOffset + functionIndex]!;
                        inverseKnotDistance = 1.0 / inverseKnotDistance;
                        lower = functionIndex - order;
                        if (lower < 0) {
                            lower = 0;
                        }
                        upper = neighborSpan + functionIndex;
                        if (upper > numberOfFunctions) {
                            upper = numberOfFunctions;
                        }

                        for (let neighbor = lower; neighbor < upper; neighbor++) {
                            neighborCoordinateIndex = neighbor % numberOfPoles;
                            neighborCoordinateIndex = neighborCoordinateIndex << 2;
                            derivativeBound = 0.0;
                            difference =
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - poleX) * poleWeight -
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - previousPoleX) *
                                    previousPoleWeight;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            neighborCoordinateIndex++;
                            difference =
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - poleY) * poleWeight -
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - previousPoleY) *
                                    previousPoleWeight;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            neighborCoordinateIndex++;
                            difference =
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - poleZ) * poleWeight -
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - previousPoleZ) *
                                    previousPoleWeight;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            neighborCoordinateIndex++;
                            difference =
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - poleW) * poleWeight -
                                (poleArray[poleArrayOffset + neighborCoordinateIndex]! - previousPoleW) *
                                    previousPoleWeight;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                            derivativeBound *= inverseKnotDistance;
                            if (maximumDerivative < derivativeBound) {
                                maximumDerivative = derivativeBound;
                            }
                        }
                    }
                    maximumDerivative /= minimumWeight;
                } else {
                    for (let functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                        poleIndex = functionIndex % numberOfPoles;
                        poleIndex = poleIndex << 2;
                        previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                        previousPoleIndex = previousPoleIndex << 2;
                        inverseKnotDistance =
                            knotArray[knotArrayOffset + functionIndex + degree]! -
                            knotArray[knotArrayOffset + functionIndex]!;
                        inverseKnotDistance = 1.0 / inverseKnotDistance;
                        derivativeBound = 0.0;
                        difference =
                            poleArray[poleArrayOffset + poleIndex]! - poleArray[poleArrayOffset + previousPoleIndex]!;
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        poleIndex++;
                        previousPoleIndex++;
                        difference =
                            poleArray[poleArrayOffset + poleIndex]! - poleArray[poleArrayOffset + previousPoleIndex]!;
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        poleIndex++;
                        previousPoleIndex++;
                        difference =
                            poleArray[poleArrayOffset + poleIndex]! - poleArray[poleArrayOffset + previousPoleIndex]!;
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        poleIndex++;
                        previousPoleIndex++;
                        difference =
                            poleArray[poleArrayOffset + poleIndex]! - poleArray[poleArrayOffset + previousPoleIndex]!;
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        derivativeBound *= inverseKnotDistance;
                        if (maximumDerivative < derivativeBound) {
                            maximumDerivative = derivativeBound;
                        }
                    }
                }
                break;
            }
            default: {
                if (weights !== null) {
                    const weightArray = weights.getData();
                    const weightArrayOffset = weights.getPosition(weights.getLower());
                    minimumWeight = weightArray[weightArrayOffset]!;

                    for (let weightIndex = 1; weightIndex < numberOfPoles; weightIndex++) {
                        weight = weightArray[weightArrayOffset + weightIndex]!;
                        if (weight < minimumWeight) {
                            minimumWeight = weight;
                        }
                    }

                    for (let functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                        poleIndex = functionIndex % numberOfPoles;
                        coordinateIndex = poleIndex * dimension;
                        previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                        previousCoordinateIndex = previousPoleIndex * dimension;
                        poleWeight = weightArray[weightArrayOffset + poleIndex]!;
                        previousPoleWeight = weightArray[weightArrayOffset + previousPoleIndex]!;
                        inverseKnotDistance =
                            knotArray[knotArrayOffset + functionIndex + degree]! -
                            knotArray[knotArrayOffset + functionIndex]!;
                        inverseKnotDistance = 1.0 / inverseKnotDistance;
                        lower = functionIndex - order;
                        if (lower < 0) {
                            lower = 0;
                        }
                        upper = neighborSpan + functionIndex;
                        if (upper > numberOfFunctions) {
                            upper = numberOfFunctions;
                        }

                        for (let neighbor = lower; neighbor < upper; neighbor++) {
                            neighborCoordinateIndex = neighbor % numberOfPoles;
                            neighborCoordinateIndex *= dimension;
                            derivativeBound = 0.0;

                            for (let coordinate = 0; coordinate < dimension; coordinate++) {
                                difference =
                                    (poleArray[poleArrayOffset + neighborCoordinateIndex + coordinate]! -
                                        poleArray[poleArrayOffset + coordinateIndex + coordinate]!) *
                                        poleWeight -
                                    (poleArray[poleArrayOffset + neighborCoordinateIndex + coordinate]! -
                                        poleArray[poleArrayOffset + previousCoordinateIndex + coordinate]!) *
                                        previousPoleWeight;
                                if (difference < 0) {
                                    difference = -difference;
                                }
                                derivativeBound += difference;
                            }
                            derivativeBound *= inverseKnotDistance;
                            if (maximumDerivative < derivativeBound) {
                                maximumDerivative = derivativeBound;
                            }
                        }
                    }
                    maximumDerivative /= minimumWeight;
                } else {
                    for (let functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                        poleIndex = functionIndex % numberOfPoles;
                        poleIndex *= dimension;
                        previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                        previousPoleIndex *= dimension;
                        inverseKnotDistance =
                            knotArray[knotArrayOffset + functionIndex + degree]! -
                            knotArray[knotArrayOffset + functionIndex]!;
                        inverseKnotDistance = 1.0 / inverseKnotDistance;
                        derivativeBound = 0.0;

                        for (let coordinate = 0; coordinate < dimension; coordinate++) {
                            difference =
                                poleArray[poleArrayOffset + poleIndex + coordinate]! -
                                poleArray[poleArrayOffset + previousPoleIndex + coordinate]!;
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                        }
                        derivativeBound *= inverseKnotDistance;
                        if (maximumDerivative < derivativeBound) {
                            maximumDerivative = derivativeBound;
                        }
                    }
                }
            }
        }
        maximumDerivative *= degree;
        if (maximumDerivative > Double.MIN_NORMAL) {
            uTolerance = tolerance3D / maximumDerivative;
        } else {
            uTolerance = tolerance3D / Double.MIN_NORMAL;
        }
        return uTolerance;
    }

    private static computeParametricToleranceOfRangedPoles<Point>(
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        numberOfPoles: number,
        flatKnots: RangedArrayOfDoubles,
        degree: number,
        tolerance3D: number,
    ): number {
        return BSplineCurveParametricTolerance.computeParametricToleranceOfPoints(
            poles,
            weights,
            numberOfPoles,
            flatKnots,
            degree,
            tolerance3D,
        );
    }

    /**
     * Computes the parametric tolerance corresponding to a 3D tolerance
     * @param poles poles array
     * @param weights optional weights for rational curves
     * @param numberOfPoles number of poles
     * @param flatKnots flat knot sequence
     * @param degree degree of the B-spline
     * @param tolerance3D 3D tolerance
     * @return computed parametric tolerance
     */
    private static computeParametricToleranceOfPoints<Point>(
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        numberOfPoles: number,
        flatKnots: RangedArrayOfDoubles,
        degree: number,
        tolerance3D: number,
    ): number {
        const dimension = _BSplineCurveTraits.of(poles).getDimension();
        const polesArray = new RangedArrayOfDoubles(1, dimension * poles.getLength());
        PolynomialAlgorithms.copyPolesToCoordinates(poles, polesArray);
        return BSplineCurveParametricTolerance.computeParametricTolerance(
            polesArray.getData(),
            polesArray.getPosition(1),
            dimension,
            numberOfPoles,
            weights,
            flatKnots,
            degree,
            tolerance3D,
        );
    }
}
