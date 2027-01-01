import { Double } from "../../../../../java/lang/Double.js";
import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import type { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import type { RangedArrayOfInts } from "../../../common/dataStructures/RangedArrayOfInts.js";
import { RationalDerivatives } from "../polynomial/RationalDerivatives.js";
import { BSplineBasisRecurrence } from "./BSplineBasisRecurrence.js";
import { BSplineCurveAlgorithms } from "./BSplineCurveAlgorithms.js";
import { BSplineKnotAlgorithms } from "./BSplineKnotAlgorithms.js";
import { _BSplineCurveDataContainer } from "./_BSplineCurveDataContainer.js";
import type { _BSplineCurveTraits } from "./_BSplineCurveTraits.js";

/** Evaluation of B-spline curves whose points have 1, 2 or 3 dimensions: the traits tell which ones. */
export class _BSplineCurveComputation {
    /**
     * Common binary exponent for the active cyclic weight range; see the scalar overload.
     * The range must be nonempty and contain finite weights.
     */
    public static weightScaleExponent(weights: RangedArrayOfDoubles, first: number, count: number): number {
        let minimumWeight = Double.POSITIVE_INFINITY;
        let maximumWeight = 0.0;
        let index = first;
        for (let step = 0; step < count; ++step) {
            const weight = Math.abs(weights.at(index));
            if (++index === weights.size()) {
                index = 0;
            }
            if (weight > 0.0) {
                if (weight < minimumWeight) {
                    minimumWeight = weight;
                }
                if (weight > maximumWeight) {
                    maximumWeight = weight;
                }
            }
        }
        return BSplineBasisRecurrence.weightScaleExponent(minimumWeight, maximumWeight);
    }

    /** Reverses the order of the elements between two indices, both included. */
    private static reverseRange<Point, PointArray>(
        traits: _BSplineCurveTraits<Point, PointArray>,
        array: PointArray,
        first: number,
        last: number,
    ): void {
        for (; first < last; first++, last--) {
            const element = traits.getValue(array, first);
            traits.setValue(array, first, traits.getValue(array, last));
            traits.setValue(array, last, element);
        }
    }

    /**
     * Reverses the order of elements in the array.
     * @param array array to be reversed
     * @param last length parameter for reversal
     */
    public static reverse<Point, PointArray>(
        traits: _BSplineCurveTraits<Point, PointArray>,
        array: PointArray,
        last: number,
    ): void {
        const lowerIndex = traits.getLower(array);
        const upperIndex = traits.getUpper(array);
        const reversedLast = lowerIndex + ((last - lowerIndex) % (upperIndex - lowerIndex + 1));

        _BSplineCurveComputation.reverseRange(traits, array, lowerIndex, reversedLast);
        if (reversedLast < upperIndex) {
            _BSplineCurveComputation.reverseRange(traits, array, reversedLast + 1, upperIndex);
        }
    }

    /**
     * Builds the local array for B-spline evaluation
     * @param degree degree of the B-spline
     * @param index starting index in poles array
     * @param poles poles array
     * @param weights optional weights for rational curves
     * @param localPoles local poles array for evaluation
     * @param normalize scale internal rational coefficients by a common binary factor
     */
    public static buildEvaluationPoles<Point, PointArray>(
        traits: _BSplineCurveTraits<Point, PointArray>,
        degree: number,
        index: number,
        poles: PointArray,
        weights: RangedArrayOfDoubles | null,
        localPoles: Float64Array,
        localPolesOffset: number,
        normalize: boolean,
    ): void {
        const dimension = traits.getDimension();
        const numberOfPoles = traits.getSize(poles);
        let localPoleOffset = localPolesOffset;
        let poleIndex = index;
        if (weights === null) {
            for (let functionIndex = 0; functionIndex <= degree; ++functionIndex) {
                if (_BSplineCurveComputation.isOutOfRange(poleIndex, numberOfPoles)) {
                    poleIndex = 0;
                }
                const point = traits.at(poles, poleIndex++);
                traits.convertPointToCoordinates(localPoles, localPoleOffset, point);
                localPoleOffset += dimension;
            }
        } else {
            const firstPole = _BSplineCurveComputation.isOutOfRange(poleIndex, numberOfPoles) ? 0 : poleIndex;
            const scaleExponent = normalize
                ? _BSplineCurveComputation.weightScaleExponent(weights, firstPole, degree + 1)
                : 0;
            for (let functionIndex = 0; functionIndex <= degree; ++functionIndex) {
                if (_BSplineCurveComputation.isOutOfRange(poleIndex, numberOfPoles)) {
                    poleIndex = 0;
                }
                const point = traits.at(poles, poleIndex);
                const weight = JavaMath.scalb(weights.at(poleIndex++), -scaleExponent);
                localPoles[localPoleOffset + dimension] = weight;
                traits.convertPointToCoordinatesScaled(localPoles, localPoleOffset, point, weight);
                localPoleOffset += dimension + 1;
            }
        }
    }

    private static isOutOfRange(index: number, size: number): boolean {
        return index < 0 || index >= size;
    }

    /**
     * Prepares data for B-spline evaluation by storing poles and knots in local arrays
     * @param parameter parameter value; at the end, the one inside of the period
     * @param index knot span index; at the end, the one of the first pole
     * @param dimension number of coordinates of each local pole, with its weight
     * @param rational whether the curve is rational
     * @param degree degree of the B-spline
     * @param periodic whether the curve is periodic
     * @param poles poles array
     * @param weights optional weights for rational curves
     * @param knots knot sequence
     * @param multiplicities multiplicities
     * @param evaluationData data container for evaluation
     * @param origin optional Cartesian origin for rational differentiation
     */
    public static prepareEvaluation<Point, PointArray>(
        traits: _BSplineCurveTraits<Point, PointArray>,
        parameter: Float64Array,
        index: Int32Array,
        dimension: Int32Array,
        rational: boolean[],
        degree: number,
        periodic: boolean,
        poles: PointArray,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
        evaluationData: _BSplineCurveDataContainer,
        origin: Float64Array | null,
    ): void {
        const pointDimension = traits.getDimension();
        const localPoles = evaluationData.getPoles();

        // Set the Index
        BSplineKnotAlgorithms.locateParameter(degree, knots, multiplicities, parameter[0]!, periodic, index, parameter);

        // make the knots
        BSplineKnotAlgorithms.buildKnots(
            degree,
            index[0]!,
            periodic,
            knots,
            multiplicities,
            evaluationData.getKnots(),
            0,
        );
        if (multiplicities === null) {
            index[0]! -= knots.getLower() + degree;
        } else {
            index[0] = BSplineKnotAlgorithms.getPoleIndex(degree, index[0]!, periodic, multiplicities);
        }

        // check truly rational
        rational[0] = weights !== null;
        if (rational[0]!) {
            const firstWeight = weights!.getLower() + index[0]!;
            rational[0] = BSplineCurveAlgorithms.isRational(weights!, firstWeight, firstWeight + degree);
        }

        // make the poles
        if (rational[0]!) {
            dimension[0] = pointDimension + 1;
            if (origin === null) {
                _BSplineCurveComputation.buildEvaluationPoles(
                    traits,
                    degree,
                    index[0]!,
                    poles,
                    weights,
                    localPoles,
                    0,
                    true,
                );
            } else {
                // Differentiate Cartesian differences before applying rational weights.
                // Constant coordinates then have exactly zero derivatives.
                _BSplineCurveComputation.buildEvaluationPoles(
                    traits,
                    degree,
                    index[0]!,
                    poles,
                    BSplineCurveAlgorithms.noWeights(),
                    localPoles,
                    0,
                    false,
                );
                BSplineBasisRecurrence.translateControlPolygon(degree + 1, pointDimension, localPoles, 0, origin, 0);
                const numberOfPoles = traits.getSize(poles);
                const firstPole = _BSplineCurveComputation.isOutOfRange(index[0]!, numberOfPoles) ? 0 : index[0]!;
                const scaleExponent = _BSplineCurveComputation.weightScaleExponent(weights!, firstPole, degree + 1);
                // Expand in reverse order to preserve the unread Cartesian coordinates.
                for (let poleIndex = degree; poleIndex >= 0; --poleIndex) {
                    const weight = JavaMath.scalb(weights!.at((firstPole + poleIndex) % numberOfPoles), -scaleExponent);
                    for (let coordinate = pointDimension - 1; coordinate >= 0; --coordinate) {
                        localPoles[poleIndex * (pointDimension + 1) + coordinate] =
                            localPoles[poleIndex * pointDimension + coordinate]! * weight;
                    }
                    localPoles[poleIndex * (pointDimension + 1) + pointDimension] = weight;
                }
            }
        } else {
            dimension[0] = pointDimension;
            _BSplineCurveComputation.buildEvaluationPoles(
                traits,
                degree,
                index[0]!,
                poles,
                BSplineCurveAlgorithms.noWeights(),
                localPoles,
                0,
                false,
            );
        }
    }

    /**
     * Evaluates the point on the B-spline curve at parameter U
     * @param parameter parameter value
     * @param knotIndex knot span index
     * @param degree degree of the B-spline
     * @param periodic whether the curve is periodic
     * @param poles poles array
     * @param weights optional weights for rational curves
     * @param knots knot sequence
     * @param multiplicities multiplicities
     * @return resulting point
     */
    public static computePoint<Point, PointArray>(
        traits: _BSplineCurveTraits<Point, PointArray>,
        parameter: number,
        knotIndex: number,
        degree: number,
        periodic: boolean,
        poles: PointArray,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point {
        const dimension = new Int32Array(1);
        const poleIndex = Int32Array.of(knotIndex);
        const newParameter = Float64Array.of(parameter);
        const rational: boolean[] = new Array<boolean>(1);
        const evaluationData = new _BSplineCurveDataContainer(traits.getDimension());
        _BSplineCurveComputation.prepareEvaluation(
            traits,
            newParameter,
            poleIndex,
            dimension,
            rational,
            degree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
            evaluationData,
            null,
        );
        BSplineCurveAlgorithms.evaluate(
            newParameter[0]!,
            degree,
            evaluationData.getKnots(),
            0,
            dimension[0]!,
            evaluationData.getPoles(),
            0,
        );

        if (rational[0]!) {
            const weight = evaluationData.getPoles()[traits.getDimension()]!;
            return traits.convertCoordinatesToPointScaled(evaluationData.getPoles(), 0, weight);
        }
        return traits.convertCoordinatesToPoint(evaluationData.getPoles(), 0);
    }

    /**
     * Evaluates the point and the first derivatives on the B-spline curve at parameter U
     * @param parameter parameter value
     * @param derivativeRequest number of derivatives, from 1 to 3
     * @param knotIndex knot span index
     * @param degree degree of the B-spline
     * @param periodic whether the curve is periodic
     * @param poles poles array
     * @param weights optional weights for rational curves
     * @param knots knot sequence
     * @param multiplicities multiplicities
     * @return the point and its derivatives
     */
    private static computeUpToDerivative<Point, PointArray>(
        traits: _BSplineCurveTraits<Point, PointArray>,
        parameter: number,
        derivativeRequest: number,
        knotIndex: number,
        degree: number,
        periodic: boolean,
        poles: PointArray,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point[] {
        const pointDimension = traits.getDimension();
        const dimension = new Int32Array(1);
        const poleIndex = Int32Array.of(knotIndex);
        const newParameter = Float64Array.of(parameter);
        const rational: boolean[] = new Array<boolean>(1);
        const evaluationData = new _BSplineCurveDataContainer(pointDimension);
        const origin = new Float64Array(pointDimension);
        _BSplineCurveComputation.prepareEvaluation(
            traits,
            newParameter,
            poleIndex,
            dimension,
            rational,
            degree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
            evaluationData,
            origin,
        );
        BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
            newParameter[0]!,
            degree,
            derivativeRequest,
            evaluationData.getKnots(),
            0,
            dimension[0]!,
            evaluationData.getPoles(),
            0,
        );
        let result = evaluationData.getPoles();
        if (rational[0]!) {
            RationalDerivatives.computeRationalDerivative(
                degree,
                derivativeRequest,
                pointDimension,
                evaluationData.getPoles(),
                0,
                evaluationData.getDerivatives(),
                0,
            );
            result = evaluationData.getDerivatives();
            for (let coordinate = 0; coordinate < pointDimension; ++coordinate) {
                result[coordinate]! += origin[coordinate]!;
            }
        }

        const values: Point[] = traits.createPoints(derivativeRequest + 1);
        values[0] = traits.convertCoordinatesToPoint(result, 0);
        values[1] = traits.convertCoordinatesToVector(result, pointDimension);
        for (let derivativeOrder = 2; derivativeOrder <= derivativeRequest; derivativeOrder++) {
            if (!rational[0]! && degree < derivativeOrder) {
                values[derivativeOrder] = traits.getNullVector();
            } else {
                values[derivativeOrder] = traits.convertCoordinatesToVector(result, derivativeOrder * pointDimension);
            }
        }
        return values;
    }

    /** @return {point, firstDerivative} */
    public static computeUpToFirstDerivative<Point, PointArray>(
        traits: _BSplineCurveTraits<Point, PointArray>,
        parameter: number,
        knotIndex: number,
        degree: number,
        periodic: boolean,
        poles: PointArray,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point[] {
        return _BSplineCurveComputation.computeUpToDerivative(
            traits,
            parameter,
            1,
            knotIndex,
            degree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
        );
    }

    /** @return {point, firstDerivative, secondDerivative} */
    public static computeUpToSecondDerivative<Point, PointArray>(
        traits: _BSplineCurveTraits<Point, PointArray>,
        parameter: number,
        knotIndex: number,
        degree: number,
        periodic: boolean,
        poles: PointArray,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point[] {
        return _BSplineCurveComputation.computeUpToDerivative(
            traits,
            parameter,
            2,
            knotIndex,
            degree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
        );
    }

    /** @return {point, firstDerivative, secondDerivative, thirdDerivative} */
    public static computeUpToThirdDerivative<Point, PointArray>(
        traits: _BSplineCurveTraits<Point, PointArray>,
        parameter: number,
        knotIndex: number,
        degree: number,
        periodic: boolean,
        poles: PointArray,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point[] {
        return _BSplineCurveComputation.computeUpToDerivative(
            traits,
            parameter,
            3,
            knotIndex,
            degree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
        );
    }

    /**
     * Evaluates the Nth derivative on the B-spline curve at parameter U
     * @param parameter parameter value
     * @param derivativeOrder order of derivative
     * @param knotIndex knot span index
     * @param degree degree of the B-spline
     * @param periodic whether the curve is periodic
     * @param poles poles array
     * @param weights optional weights for rational curves
     * @param knots knot sequence
     * @param multiplicities multiplicities
     * @return Nth derivative vector
     */
    public static computeDerivative<Point, PointArray>(
        traits: _BSplineCurveTraits<Point, PointArray>,
        parameter: number,
        derivativeOrder: number,
        knotIndex: number,
        degree: number,
        periodic: boolean,
        poles: PointArray,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
    ): Point {
        const pointDimension = traits.getDimension();
        const dimension = new Int32Array(1);
        const poleIndex = Int32Array.of(knotIndex);
        const newParameter = Float64Array.of(parameter);
        const rational: boolean[] = new Array<boolean>(1);
        const evaluationData = new _BSplineCurveDataContainer(pointDimension);
        const origin = new Float64Array(pointDimension);
        _BSplineCurveComputation.prepareEvaluation(
            traits,
            newParameter,
            poleIndex,
            dimension,
            rational,
            degree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
            evaluationData,
            derivativeOrder > 0 ? origin : null,
        );
        BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
            newParameter[0]!,
            degree,
            derivativeOrder,
            evaluationData.getKnots(),
            0,
            dimension[0]!,
            evaluationData.getPoles(),
            0,
        );

        if (rational[0]!) {
            const derivativeCoordinates = new Float64Array(pointDimension);
            RationalDerivatives.computeRationalDerivative(
                degree,
                derivativeOrder,
                pointDimension,
                evaluationData.getPoles(),
                0,
                derivativeCoordinates,
                0,
                false,
            );
            return traits.convertCoordinatesToVector(derivativeCoordinates, 0);
        }
        if (derivativeOrder > degree) {
            return traits.getNullVector();
        }
        return traits.convertCoordinatesToVector(evaluationData.getPoles(), derivativeOrder * pointDimension);
    }
}
