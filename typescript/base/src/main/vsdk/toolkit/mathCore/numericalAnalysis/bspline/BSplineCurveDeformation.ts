import { Double } from "../../../../../java/lang/Double.js";
import type { RangedArray } from "../../../common/dataStructures/RangedArray.js";
import { RangedArray2DOfDoubles } from "../../../common/dataStructures/RangedArray2DOfDoubles.js";
import { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import type { Vector3Dd } from "../../linealAlgebra/Vector3Dd.js";
import { PolynomialAlgorithms } from "../polynomial/PolynomialAlgorithms.js";
import { RationalDerivatives } from "../polynomial/RationalDerivatives.js";
import { BSplineCurveAlgorithms } from "./BSplineCurveAlgorithms.js";
import { BSplineKnotAlgorithms } from "./BSplineKnotAlgorithms.js";
import { InvalidBSplineException } from "./InvalidBSplineException.js";
import { _BSplineCurveTraits } from "./_BSplineCurveTraits.js";

/**
 * Moves poles of a B-spline curve so that a point of it, or a point and its tangent, reaches a new value. The knots do not change.
 *
 * It was part of the `BSplCLib` of OCCT.
 */
export class BSplineCurveDeformation {
    /**
     * Find the new poles which allows an old point (with a
     * given <u> as parameter) to reach a new position
     * firstPole and lastPole indicate the range of poles we can move
     * (1, getNumberOfPoles-1) or (2, getNumberOfPoles) -> no constraint for one side
     * don't enter (1,getNumberOfPoles) -> error: rigid move
     * (2, getNumberOfPoles-1) -> the ends are enforced
     * (3, getNumberOfPoles-2) -> the ends and the tangency are enforced
     * if Problem in BSplineBasis calculation, or if the poles of the range
     * have no influence on the point, no change for the curve
     * and firstModifiedPole, lastModifiedPole = 0
     * On a periodic curve firstModifiedPole is greater than lastModifiedPole if the
     * poles that move pass from the last one to the first one
     */
    public static movePoint<Point>(
        parameter: number,
        displacement: Point,
        firstPole: number,
        lastPole: number,
        degree: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        flatKnots: RangedArrayOfDoubles,
        firstModifiedPole: Int32Array,
        lastModifiedPole: Int32Array,
        newPoles: RangedArray<Point>,
    ): void {
        BSplineCurveDeformation.movePolesToReachPoint(
            parameter,
            displacement,
            firstPole,
            lastPole,
            degree,
            poles,
            weights,
            flatKnots,
            firstModifiedPole,
            lastModifiedPole,
            newPoles,
        );
    }

    /**
     * This is the dimension free version of the utility
     * U is the parameter must be within the first flatKnots and the
     * last flatKnots displacement is the amount the curve has to be moved
     * derivativeChange is the amount the derivative has to be moved.
     * displacement and derivativeChange must be array of dimension
     * poleDimension degree is the degree of the BSpline and the
     * flatKnots are the knots of the BSpline Starting Condition if =
     * -1 means the starting point of the curve can move
     * = 0 means the
     * starting point of the curve cannot move but tangent starting
     * point of the curve cannot move
     * = 1 means the starting point and tangents cannot move
     * = 2 means the starting point tangent and curvature cannot move
     * = ...
     * Same holds for endingCondition
     * poles are the poles of the curve
     * weights are the weights of the curve if not NULL
     * newPoles are the poles of the deformed curve
     * errorStatus will be 0 if no error happened
     * 1 if there are not enough knots/poles
     * the imposed conditions
     * The way to solve this problem is to add knots to the BSpline
     * If StartCondition = 1 and EndCondition = 1 then you need at least
     * 4 + 2 = 6 poles so for example to have a C1 cubic you will need
     * have at least 2 internal knots.
     */
    public static movePointAndTangent(
        parameter: number,
        poleDimension: number,
        displacement: Float64Array,
        displacementOffset: number,
        derivativeChange: Float64Array,
        derivativeChangeOffset: number,
        tolerance: number,
        degree: number,
        startingCondition: number,
        endingCondition: number,
        poles: Float64Array,
        polesOffset: number,
        weights: RangedArrayOfDoubles | null,
        flatKnots: RangedArrayOfDoubles,
        newPoles: Float64Array,
        newPolesOffset: number,
    ): number;

    /**
     * This is the dimension free version of the utility
     * U is the parameter must be within the first flatKnots and the
     * last flatKnots displacement is the amount the curve has to be moved
     * derivativeChange is the amount the derivative has to be moved.
     * displacement and derivativeChange must be array of dimension
     * poleDimension degree is the degree of the BSpline and the
     * flatKnots are the knots of the BSpline Starting Condition if =
     * -1 means the starting point of the curve can move
     * = 0 means the
     * starting point of the curve cannot move but tangent starting
     * point of the curve cannot move
     * = 1 means the starting point and tangents cannot move
     * = 2 means the starting point tangent and curvature cannot move
     * = ...
     * Same holds for endingCondition
     * poles are the poles of the curve
     * weights are the weights of the curve if not NULL
     * newPoles are the poles of the deformed curve
     * errorStatus will be 0 if no error happened
     * 1 if there are not enough knots/poles
     * the imposed conditions
     * The way to solve this problem is to add knots to the BSpline
     * If StartCondition = 1 and EndCondition = 1 then you need at least
     * 4 + 2 = 6 poles so for example to have a C1 cubic you will need
     * have at least 2 internal knots.
     */
    public static movePointAndTangent<Point>(
        parameter: number,
        displacement: Point,
        derivativeChange: Point,
        tolerance: number,
        degree: number,
        startingCondition: number,
        endingCondition: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        flatKnots: RangedArrayOfDoubles,
        newPoles: RangedArray<Point>,
    ): number;
    public static movePointAndTangent(...args: unknown[]): number {
        if (typeof args[1] === "number") {
            return BSplineCurveDeformation.movePointAndTangentOfCoordinates(
                ...(args as [
                    parameter: number,
                    poleDimension: number,
                    displacement: Float64Array,
                    displacementOffset: number,
                    derivativeChange: Float64Array,
                    derivativeChangeOffset: number,
                    tolerance: number,
                    degree: number,
                    startingCondition: number,
                    endingCondition: number,
                    poles: Float64Array,
                    polesOffset: number,
                    weights: RangedArrayOfDoubles | null,
                    flatKnots: RangedArrayOfDoubles,
                    newPoles: Float64Array,
                    newPolesOffset: number,
                ]),
            );
        }
        return BSplineCurveDeformation.movePointAndTangentOfRangedPoles(
            ...(args as [
                parameter: number,
                displacement: Vector3Dd,
                derivativeChange: Vector3Dd,
                tolerance: number,
                degree: number,
                startingCondition: number,
                endingCondition: number,
                poles: RangedArray<Vector3Dd>,
                weights: RangedArrayOfDoubles | null,
                flatKnots: RangedArrayOfDoubles,
                newPoles: RangedArray<Vector3Dd>,
            ]),
        );
    }

    private static movePointAndTangentOfCoordinates(
        parameter: number,
        poleDimension: number,
        displacement: Float64Array,
        displacementOffset: number,
        derivativeChange: Float64Array,
        derivativeChangeOffset: number,
        tolerance: number,
        degree: number,
        startingCondition: number,
        endingCondition: number,
        poles: Float64Array,
        polesOffset: number,
        weights: RangedArrayOfDoubles | null,
        flatKnots: RangedArrayOfDoubles,
        newPoles: Float64Array,
        newPolesOffset: number,
    ): number {
        let errorStatus: number;
        const index = new Int32Array(1);
        let otherIndex: number;

        const newParameter = new Float64Array(1);
        let relativePosition: number;
        let endValue: number;
        let startValue: number;

        errorStatus = 0;
        let weightsArray: Float64Array | null = null;
        let weightsArrayOffset = 0;
        if (weights !== null) {
            weightsArray = weights.getData();
            weightsArrayOffset = weights.getPosition(weights.getLower());
        }

        const polesArray = poles;
        const polesArrayOffset = polesOffset;
        const newPolesArray = newPoles;
        const newPolesArrayOffset = newPolesOffset;
        const displacementArray = displacement;
        const displacementArrayOffset = displacementOffset;
        const derivativeChangeArray = derivativeChange;
        const derivativeChangeArrayOffset = derivativeChangeOffset;
        const order = degree + 1;
        const numberOfKnots = flatKnots.getLength();
        const numberOfPoles = numberOfKnots - order;
        let conditions = startingCondition + endingCondition + 4;
        //
        // check validity of input data
        //
        if (
            startingCondition >= -1 &&
            startingCondition <= degree &&
            endingCondition >= -1 &&
            endingCondition <= degree &&
            conditions <= numberOfPoles
        ) {
            //
            // check the parameter is within bounds
            //
            let startIndex = flatKnots.getLower() + degree;
            let endIndex = flatKnots.getUpper() - degree;
            //
            //  check if there is enough room to move the poles
            //
            conditions = 1;
            if (startingCondition === -1) {
                conditions = conditions !== 0 && flatKnots.getValue(startIndex) <= parameter ? 1 : 0;
            } else {
                conditions = conditions !== 0 && flatKnots.getValue(startIndex) + tolerance < parameter ? 1 : 0;
            }
            if (endingCondition === -1) {
                conditions = conditions !== 0 && flatKnots.getValue(endIndex) >= parameter ? 1 : 0;
            } else {
                conditions = conditions !== 0 && flatKnots.getValue(endIndex) - tolerance > parameter ? 1 : 0;
            }

            if (conditions !== 0) {
                //
                // build 2 auxiliary functions
                //
                const schoenbergPoints = new RangedArrayOfDoubles(1, numberOfPoles);
                const firstFunction = new RangedArrayOfDoubles(1, numberOfPoles);
                const secondFunction = new RangedArrayOfDoubles(1, numberOfPoles);

                BSplineKnotAlgorithms.buildSchoenbergPoints(degree, flatKnots, schoenbergPoints);
                startIndex = startingCondition + 2;
                endIndex = numberOfPoles - endingCondition - 1;
                BSplineKnotAlgorithms.locateParameter(
                    schoenbergPoints,
                    parameter,
                    false,
                    startIndex,
                    endIndex,
                    index,
                    newParameter,
                    0,
                    1,
                );

                if (index[0]! === startIndex) {
                    otherIndex = index[0]! + 1;
                } else if (index[0]! === endIndex) {
                    otherIndex = index[0]! - 1;
                } else if (parameter - flatKnots.getValue(index[0]!) < flatKnots.getValue(index[0]! + 1) - parameter) {
                    otherIndex = index[0]! - 1;
                } else {
                    otherIndex = index[0]! + 1;
                }
                const exponent = 3;

                const firstMovablePole = startingCondition + 2;
                const lastMovablePole = numberOfPoles - endingCondition - 1;
                if (firstMovablePole === 1) {
                    startValue = schoenbergPoints.getValue(numberOfPoles) - schoenbergPoints.getValue(1);
                    startValue = schoenbergPoints.getValue(1) - startValue;
                } else {
                    startValue = schoenbergPoints.getValue(firstMovablePole - 1);
                }
                if (lastMovablePole === numberOfPoles) {
                    endValue = schoenbergPoints.getValue(numberOfPoles) - schoenbergPoints.getValue(1);
                    endValue = schoenbergPoints.getValue(numberOfPoles) + endValue;
                } else {
                    endValue = schoenbergPoints.getValue(lastMovablePole + 1);
                }

                for (let poleIndex = 1; poleIndex < firstMovablePole; poleIndex++) {
                    firstFunction.setValue(poleIndex, 0);
                    secondFunction.setValue(poleIndex, 0.0);
                }

                for (let poleIndex = lastMovablePole + 1; poleIndex <= numberOfPoles; poleIndex++) {
                    firstFunction.setValue(poleIndex, 0);
                    secondFunction.setValue(poleIndex, 0.0);
                }
                let inverseDistance = 1.0 / (schoenbergPoints.getValue(index[0]!) - startValue);

                for (let poleIndex = firstMovablePole; poleIndex <= index[0]!; poleIndex++) {
                    relativePosition = schoenbergPoints.getValue(poleIndex) - startValue;
                    relativePosition *= inverseDistance;
                    firstFunction.setValue(poleIndex, 1.0);

                    for (let power = 0; power < exponent; power++) {
                        firstFunction.setValue(poleIndex, firstFunction.getValue(poleIndex) * relativePosition);
                    }
                }
                inverseDistance = 1.0 / (endValue - schoenbergPoints.getValue(index[0]!));

                for (let poleIndex = index[0]!; poleIndex <= lastMovablePole; poleIndex++) {
                    relativePosition = endValue - schoenbergPoints.getValue(poleIndex);
                    relativePosition *= inverseDistance;
                    firstFunction.setValue(poleIndex, 1.0);

                    for (let power = 0; power < exponent; power++) {
                        firstFunction.setValue(poleIndex, firstFunction.getValue(poleIndex) * relativePosition);
                    }
                }

                inverseDistance = 1.0 / (schoenbergPoints.getValue(otherIndex) - startValue);

                for (let poleIndex = firstMovablePole; poleIndex <= otherIndex; poleIndex++) {
                    relativePosition = schoenbergPoints.getValue(poleIndex) - startValue;
                    relativePosition *= inverseDistance;
                    secondFunction.setValue(poleIndex, 1.0);

                    for (let power = 0; power < exponent; power++) {
                        secondFunction.setValue(poleIndex, secondFunction.getValue(poleIndex) * relativePosition);
                    }
                }
                inverseDistance = 1.0 / (endValue - schoenbergPoints.getValue(otherIndex));

                for (let poleIndex = otherIndex; poleIndex <= lastMovablePole; poleIndex++) {
                    relativePosition = endValue - schoenbergPoints.getValue(poleIndex);
                    relativePosition *= inverseDistance;
                    secondFunction.setValue(poleIndex, 1.0);

                    for (let power = 0; power < exponent; power++) {
                        secondFunction.setValue(poleIndex, secondFunction.getValue(poleIndex) * relativePosition);
                    }
                }

                //
                //  compute the point and derivatives of both functions
                //
                const results: Float64Array[] = Array.from({ length: 2 }, () => new Float64Array(2));
                const weightsResults: Float64Array[] = Array.from({ length: 2 }, () => new Float64Array(2));
                const extrapolationModes = new Int32Array(2);
                const derivativeRequest = 1;
                const dimension = 1;
                const periodic = false;

                extrapolationModes[0] = degree;
                extrapolationModes[1] = degree;
                if (weights !== null) {
                    //
                    // evaluate in homogenised form
                    //
                    BSplineCurveAlgorithms.evaluate(
                        parameter,
                        periodic,
                        derivativeRequest,
                        extrapolationModes,
                        0,
                        degree,
                        flatKnots,
                        dimension,
                        firstFunction.getData(),
                        firstFunction.getPosition(1),
                        weightsArray!,
                        weightsArrayOffset,
                        results[0]!,
                        0,
                        weightsResults[0]!,
                        0,
                    );

                    BSplineCurveAlgorithms.evaluate(
                        parameter,
                        periodic,
                        derivativeRequest,
                        extrapolationModes,
                        0,
                        degree,
                        flatKnots,
                        dimension,
                        secondFunction.getData(),
                        secondFunction.getPosition(1),
                        weightsArray!,
                        weightsArrayOffset,
                        results[1]!,
                        0,
                        weightsResults[1]!,
                        0,
                    );
                    //
                    //  compute the rational derivatives values
                    //
                    for (let functionIndex = 0; functionIndex < 2; functionIndex++) {
                        RationalDerivatives.computeRationalDerivatives(
                            1,
                            1,
                            results[functionIndex]!,
                            0,
                            weightsResults[functionIndex]!,
                            0,
                            results[functionIndex]!,
                            0,
                        );
                    }
                } else {
                    BSplineCurveAlgorithms.evaluate(
                        parameter,
                        false,
                        1,
                        extrapolationModes,
                        0,
                        degree,
                        flatKnots,
                        1,
                        firstFunction.getData(),
                        firstFunction.getPosition(1),
                        results[0]!,
                        0,
                    );

                    BSplineCurveAlgorithms.evaluate(
                        parameter,
                        false,
                        1,
                        extrapolationModes,
                        0,
                        degree,
                        flatKnots,
                        1,
                        secondFunction.getData(),
                        secondFunction.getPosition(1),
                        results[1]!,
                        0,
                    );
                }
                // the inverse of the matrix of the results
                const determinant = results[1]![1]! * results[0]![0]! - results[0]![1]! * results[1]![0]!;
                if (Math.abs(determinant) <= Double.MIN_NORMAL) {
                    throw new InvalidBSplineException(
                        "BSplineCurveDeformation.movePointAndTangent() - matrix has zero determinant",
                    );
                }
                const inverse = 1.0 / determinant;
                const inverse00 = results[1]![1]! * inverse;
                const inverse01 = -results[0]![1]! * inverse;
                const inverse10 = -results[1]![0]! * inverse;
                const inverse11 = results[0]![0]! * inverse;
                const firstCoefficients = new RangedArrayOfDoubles(0, poleDimension - 1);
                const secondCoefficients = new RangedArrayOfDoubles(0, poleDimension - 1);

                for (let coordinate = 0; coordinate < poleDimension; coordinate++) {
                    firstCoefficients.setValue(
                        coordinate,
                        inverse00 * displacementArray[displacementArrayOffset + coordinate]! +
                            inverse10 * derivativeChangeArray[derivativeChangeArrayOffset + coordinate]!,
                    );
                    secondCoefficients.setValue(
                        coordinate,
                        inverse01 * displacementArray[displacementArrayOffset + coordinate]! +
                            inverse11 * derivativeChangeArray[derivativeChangeArrayOffset + coordinate]!,
                    );
                }
                index[0] = 0;

                for (let poleIndex = 0; poleIndex < numberOfPoles; poleIndex++) {
                    for (let coordinate = 0; coordinate < poleDimension; coordinate++) {
                        newPolesArray[newPolesArrayOffset + index[0]!] = polesArray[polesArrayOffset + index[0]!]!;
                        newPolesArray[newPolesArrayOffset + index[0]!]! +=
                            firstFunction.getValue(poleIndex + 1) * firstCoefficients.getValue(coordinate);
                        newPolesArray[newPolesArrayOffset + index[0]!]! +=
                            secondFunction.getValue(poleIndex + 1) * secondCoefficients.getValue(coordinate);
                        index[0]! += 1;
                    }
                }
            } else {
                errorStatus = 1;
            }
        } else {
            errorStatus = 2;
        }
        return errorStatus;
    }

    private static movePointAndTangentOfRangedPoles<Point>(
        parameter: number,
        displacement: Point,
        derivativeChange: Point,
        tolerance: number,
        degree: number,
        startingCondition: number,
        endingCondition: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        flatKnots: RangedArrayOfDoubles,
        newPoles: RangedArray<Point>,
    ): number {
        return BSplineCurveDeformation.movePolesToReachPointAndTangent(
            parameter,
            displacement,
            derivativeChange,
            tolerance,
            degree,
            startingCondition,
            endingCondition,
            poles,
            weights,
            flatKnots,
            newPoles,
        );
    }

    /**
     * Moves a point on the B-spline curve by modifying poles
     * @param parameter parameter value where point is moved
     * @param displacement displacement vector
     * @param firstPole first pole index to modify
     * @param lastPole last pole index to modify
     * @param degree degree of the B-spline
     * @param poles original poles
     * @param weights optional weights for rational curves
     * @param flatKnots flat knot sequence
     * @param firstModifiedPole first modified pole index
     * @param lastModifiedPole last modified pole index
     * @param newPoles resulting poles
     */
    private static movePolesToReachPoint<Point>(
        parameter: number,
        displacement: Point,
        firstPole: number,
        lastPole: number,
        degree: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        flatKnots: RangedArrayOfDoubles,
        firstModifiedPole: Int32Array,
        lastModifiedPole: Int32Array,
        newPoles: RangedArray<Point>,
    ): void {
        for (let poleIndex = poles.getLower(); poleIndex <= poles.getUpper(); poleIndex++) {
            newPoles.setValue(poleIndex, poles.getValue(poleIndex));
        }

        const shares = new BSplineCurveDeformation.PoleShares(
            parameter,
            degree,
            flatKnots,
            poles.getLength(),
            firstPole,
            lastPole,
        );
        firstModifiedPole[0] = shares.getFirstMovedPole();
        lastModifiedPole[0] = shares.getLastMovedPole();
        if (shares.isEmpty()) {
            return;
        }

        // compute the vector of displacement
        let distributedShare = 0.0;
        let totalWeight = 0.0;
        for (let functionIndex = 0; functionIndex < shares.getNumberOfFunctions(); functionIndex++) {
            let functionValue = shares.getValue(functionIndex);
            if (weights !== null) {
                functionValue = weights.getValue(shares.getPole(functionIndex)) * shares.getValue(functionIndex);
                totalWeight += functionValue;
            }
            if (shares.isMovable(functionIndex)) {
                distributedShare += (1 / (shares.getDistance(functionIndex) + 1)) * functionValue;
            }
        }
        const coefficient = weights !== null ? totalWeight / distributedShare : 1 / distributedShare;

        // compute the new poles
        const traits = _BSplineCurveTraits.ofPoint(displacement);
        for (let functionIndex = 0; functionIndex < shares.getNumberOfFunctions(); functionIndex++) {
            if (shares.isMovable(functionIndex)) {
                const poleIndex = shares.getPole(functionIndex);
                newPoles.setValue(
                    poleIndex,
                    traits.addMultiplied(
                        poles.getValue(poleIndex),
                        displacement,
                        coefficient / (shares.getDistance(functionIndex) + 1),
                    ),
                );
            }
        }
    }

    /**
     * Moves a point and tangent on the B-spline curve by modifying poles
     * @param parameter parameter value where point and tangent are moved
     * @param displacement displacement vector for point
     * @param derivativeChange displacement vector for tangent
     * @param tolerance tolerance for computation
     * @param degree degree of the B-spline
     * @param startingCondition starting boundary condition
     * @param endingCondition ending boundary condition
     * @param poles original poles
     * @param weights optional weights for rational curves
     * @param flatKnots flat knot sequence
     * @param newPoles resulting poles
     * @param errorStatus error status of the operation
     */
    private static movePolesToReachPointAndTangent<Point>(
        parameter: number,
        displacement: Point,
        derivativeChange: Point,
        tolerance: number,
        degree: number,
        startingCondition: number,
        endingCondition: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        flatKnots: RangedArrayOfDoubles,
        newPoles: RangedArray<Point>,
    ): number {
        const numberOfPoles = poles.getLength();

        if (newPoles.getLength() !== numberOfPoles) {
            throw new InvalidBSplineException("BSplineCurveDeformation: the arrays of poles have different lengths");
        }
        const traits = _BSplineCurveTraits.ofPoint(displacement);
        const dimension = traits.getDimension();
        const displacementArray = new Float64Array(dimension);
        traits.convertPointToCoordinates(displacementArray, 0, displacement);
        const derivativeChangeArray = new Float64Array(dimension);
        traits.convertPointToCoordinates(derivativeChangeArray, 0, derivativeChange);
        const polesArray = new RangedArrayOfDoubles(1, dimension * numberOfPoles);
        PolynomialAlgorithms.copyPolesToCoordinates(poles, polesArray);
        const newPolesArray = new RangedArrayOfDoubles(1, dimension * numberOfPoles);

        const errorStatus = BSplineCurveDeformation.movePointAndTangent(
            parameter,
            dimension,
            displacementArray,
            0,
            derivativeChangeArray,
            0,
            tolerance,
            degree,
            startingCondition,
            endingCondition,
            polesArray.getData(),
            polesArray.getPosition(1),
            weights,
            flatKnots,
            newPolesArray.getData(),
            newPolesArray.getPosition(1),
        );
        if (errorStatus === 0) {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPolesArray, newPoles);
        }
        return errorStatus;
    }
}

export namespace BSplineCurveDeformation {
    /**
     * Share of a displacement that each pole takes when a point moves, along one direction of a curve or a surface.
     *
     * The functions of the basis that are not zero at the parameter are numbered from 0. Each one multiplies a different
     * pole: on a periodic basis the poles continue after the last one with the first one, and when there are fewer poles
     * than functions, the functions of the same pole are added.
     */
    export class PoleShares {
        private readonly values: RangedArrayOfDoubles;
        private firstFunction = 0;
        private numberOfFunctions = 0;
        private readonly numberOfPoles: number;
        private readonly firstPole: number;
        private readonly lastPole: number;
        private firstMain = -1;
        private lastMain = -1;

        /** Poles start at 1; only the ones from firstPole to lastPole can move. */
        public constructor(
            parameter: number,
            degree: number,
            flatKnots: RangedArrayOfDoubles,
            numberOfPoles: number,
            firstPole: number,
            lastPole: number,
        ) {
            this.values = new RangedArrayOfDoubles(0, degree);
            this.numberOfPoles = numberOfPoles;
            this.firstPole = firstPole;
            this.lastPole = lastPole;
            const order = degree + 1;
            const basis = new RangedArray2DOfDoubles(this.values.getData(), this.values.getPosition(0), 1, 1, 1, order);
            const firstIndex = Int32Array.of(0);
            const errorCode = BSplineCurveAlgorithms.evaluateBSplineBasis(
                0,
                order,
                flatKnots,
                parameter,
                firstIndex,
                basis,
            );
            this.firstFunction = firstIndex[0]!;
            if (errorCode !== 0) {
                return;
            }
            this.numberOfFunctions = Math.min(order, numberOfPoles);
            for (let functionIndex = this.numberOfFunctions; functionIndex < order; functionIndex++) {
                this.values.setValue(
                    functionIndex % numberOfPoles,
                    this.values.getValue(functionIndex % numberOfPoles) + this.values.getValue(functionIndex),
                );
            }

            let maximumValue = 0.0;
            for (let functionIndex = 0; functionIndex < this.numberOfFunctions; functionIndex++) {
                if (this.isMovable(functionIndex) && this.values.getValue(functionIndex) > maximumValue) {
                    this.firstMain = functionIndex;
                    maximumValue = this.values.getValue(functionIndex);
                }
            }

            // two poles have the same influence if there is a symmetry
            this.lastMain = this.firstMain;
            const nextFunction = this.firstMain + 1;
            if (
                !this.isEmpty() &&
                nextFunction < this.numberOfFunctions &&
                this.isMovable(nextFunction) &&
                Math.abs(this.values.getValue(nextFunction) - maximumValue) < 1e-10
            ) {
                this.lastMain = nextFunction;
            }
        }

        /** Tells if the poles that can move have no influence on the point, or the basis can not be evaluated. */
        public isEmpty(): boolean {
            return this.firstMain < 0;
        }

        public getNumberOfFunctions(): number {
            return this.numberOfFunctions;
        }

        public getValue(functionIndex: number): number {
            return this.values.getValue(functionIndex);
        }

        public getPole(functionIndex: number): number {
            return ((this.firstFunction + functionIndex - 1) % this.numberOfPoles) + 1;
        }

        public isMovable(functionIndex: number): boolean {
            const poleIndex = this.getPole(functionIndex);
            return poleIndex >= this.firstPole && poleIndex <= this.lastPole;
        }

        /** Number of poles from this one to the ones with the greatest influence. */
        public getDistance(functionIndex: number): number {
            if (functionIndex < this.firstMain) {
                return this.firstMain - functionIndex;
            }
            return functionIndex > this.lastMain ? functionIndex - this.lastMain : 0.0;
        }

        /** Pole of the first function that can move, or 0. It is greater than the last one if they pass by the end of a period. */
        public getFirstMovedPole(): number {
            for (let functionIndex = 0; functionIndex < this.numberOfFunctions && !this.isEmpty(); functionIndex++) {
                if (this.isMovable(functionIndex)) {
                    return this.getPole(functionIndex);
                }
            }
            return 0;
        }

        /** Pole of the last function that can move, or 0. */
        public getLastMovedPole(): number {
            for (
                let functionIndex = this.numberOfFunctions - 1;
                functionIndex >= 0 && !this.isEmpty();
                functionIndex--
            ) {
                if (this.isMovable(functionIndex)) {
                    return this.getPole(functionIndex);
                }
            }
            return 0;
        }
    }
}
