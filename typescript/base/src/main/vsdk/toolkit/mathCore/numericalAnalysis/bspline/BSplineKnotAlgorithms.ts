import { Double } from "../../../../../java/lang/Double.js";
import { IllegalArgumentException } from "../../../../../java/lang/IllegalArgumentException.js";
import { IndexOutOfBoundsException } from "../../../../../java/lang/IndexOutOfBoundsException.js";
import { Integer } from "../../../../../java/lang/Integer.js";
import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "../../../common/dataStructures/RangedArrayOfInts.js";
import { PeriodicParameter } from "../../numerics/PeriodicParameter.js";
import { PolynomialAlgorithms } from "../polynomial/PolynomialAlgorithms.js";
import { BSplineKnotDistribution } from "./BSplineKnotDistribution.js";
import { BSplineKnotSpacing } from "./BSplineKnotSpacing.js";
import { BSplineMultiplicityDistribution } from "./BSplineMultiplicityDistribution.js";

/**
 * Algorithms over the knots of a B-spline and their multiplicities. No method needs the poles.
 *
 * They locate the span of a parameter, change between knots with multiplicities and flat knots (each knot repeated as many times as its
 * multiplicity), analyse, reparametrize, reverse and merge knots, and give the intervals of a continuity. A curve and each direction of a
 * surface use them in the same way.
 *
 * No multiplicities (BSplineKnotAlgorithms.noMultiplicities()) means that the knots are flat.
 *
 * It was part of the `BSplCLib` of OCCT.
 */
export class BSplineKnotAlgorithms {
    /** Flat knots for a Bezier curve of maximum 25 degree: 26 zeros and 26 ones. */
    private static readonly BEZIER_KNOTS: Float64Array = BSplineKnotAlgorithms.createBezierKnots();
    private static createBezierKnots(): Float64Array {
        const knots = new Float64Array(52);
        for (let index = 26; index < knots.length; index++) {
            knots[index] = 1.0;
        }
        return knots;
    }

    /**
     * This routine searches the position of the real value x
     * in the monotonically increasing set of real values array using bisection algorithm.
     *
     * If the given value is out of range or array values, algorithm returns either
     * array.getLower()-1 or array.getUpper()+1 depending on x position in the ordered set.
     *
     * This routine is used to locate a knot value in a set of knots.
     */
    public static findPosition(array: RangedArrayOfDoubles, value: number, position: number): number {
        // replaced by simple dichotomy (RLE)
        if (array.getFirst() > value) {
            position = array.getLower() - 1;
            return position;
        } else if (array.getLast() < value) {
            position = array.getUpper() + 1;
            return position;
        }

        position = array.getLower();
        if (array.getLength() <= 1) {
            return position;
        }

        let upper = array.getUpper();
        while (upper - position !== 1) {
            const middle = Math.trunc((upper + position) / 2);
            if (array.getValue(middle) < value) {
                position = middle;
            } else {
                upper = middle;
            }
        }
        return position;
    }

    /**
     * Computes the index of the knots value which gives
     * the start point of the curve.
     */
    public static getFirstUKnotIndex(degree: number, multiplicities: RangedArrayOfInts): number {
        let index = multiplicities.getLower();
        let multiplicitySum = multiplicities.getValue(index);

        while (multiplicitySum <= degree) {
            index++;
            multiplicitySum += multiplicities.getValue(index);
        }
        return index;
    }

    /**
     * Computes the index of the knots value which gives
     * the end point of the curve.
     */
    public static getLastUKnotIndex(degree: number, multiplicities: RangedArrayOfInts): number {
        let index = multiplicities.getUpper();
        let multiplicitySum = multiplicities.getValue(index);

        while (multiplicitySum <= degree) {
            index--;
            multiplicitySum += multiplicities.getValue(index);
        }
        return index;
    }

    /**
     * Locates the parametric value U in the knots
     * sequence between the knot K1 and the knot K2.
     * The value return in Index verifies.
     *
     * knots(Index) <= U < knots(Index + 1)
     * if U <= knots (K1) then Index = K1
     * if U >= knots (K2) then Index = K2 - 1
     *
     * If Periodic is True U may be modified to fit in
     * the range knots(K1), knots(K2). In any case the
     * correct value is returned in newParameter.
     *
     * Warnings: Index is used as input data to initialize the
     * searching function.
     * Warning: knots have to be "with repetitions"
     */
    public static locateParameter(
        degree: number,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
        parameter: number,
        isPeriodic: boolean,
        firstKnotIndex: number,
        lastKnotIndex: number,
        knotIndex: Int32Array,
        newParameter: Float64Array,
    ): void;

    /**
     * Locates the parametric value U in the knots
     * sequence between the knot K1 and the knot K2.
     * The value return in Index verifies.
     *
     * knots(Index) <= U < knots(Index + 1)
     * if U <= knots (K1) then Index = K1
     * if U >= knots (K2) then Index = K2 - 1
     *
     * If Periodic is True U may be modified to fit in
     * the range knots(K1), knots(K2). In any case the
     * correct value is returned in newParameter.
     *
     * Warnings: Index is used as input data to initialize the
     * searching function.
     * Warning: knots have to be "flat"
     */
    public static locateParameter(
        degree: number,
        knots: RangedArrayOfDoubles,
        parameter: number,
        isPeriodic: boolean,
        firstKnotIndex: number,
        lastKnotIndex: number,
        knotIndex: Int32Array,
        newParameter: Float64Array,
    ): void;

    /**
     * Locates the knot span for U.
     * For nonperiodic flat knots, extrapolation uses the nearest nonempty end span.
     * @param degree B-spline degree
     * @param knots distinct knots, or the expanded knot sequence when multiplicities is null
     * @param multiplicities multiplicities of distinct knots, or null for flat knots
     * @param parameter to locate
     * @param periodic whether to normalize U into the periodic domain
     * @param knotIndex optional span hint on input and selected span on output
     * @param newParameter normalized parameter, or U for a retained hint or nonperiodic curve
     */
    public static locateParameter(
        degree: number,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
        parameter: number,
        periodic: boolean,
        knotIndex: Int32Array,
        newParameter: Float64Array,
    ): void;

    /**
     * Locates u between the knots firstKnotIndex and lastKnotIndex, in a domain that goes from uf to ue. The other forms take that domain from the knots or from the
     * multiplicities.
     */
    public static locateParameter(
        knots: RangedArrayOfDoubles,
        parameter: number,
        isPeriodic: boolean,
        firstKnotIndex: number,
        lastKnotIndex: number,
        knotIndex: Int32Array,
        newParameter: Float64Array,
        firstParameter: number,
        lastParameter: number,
    ): void;
    public static locateParameter(...args: unknown[]): void {
        if (args.length === 9 && typeof args[0] === "number") {
            BSplineKnotAlgorithms.locateParameterBetweenKnots(
                ...(args as [
                    degree: number,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts | null,
                    parameter: number,
                    isPeriodic: boolean,
                    firstKnotIndex: number,
                    lastKnotIndex: number,
                    knotIndex: Int32Array,
                    newParameter: Float64Array,
                ]),
            );
            return;
        }
        if (args.length === 8) {
            BSplineKnotAlgorithms.locateParameterBetweenFlatKnots(
                ...(args as [
                    degree: number,
                    knots: RangedArrayOfDoubles,
                    parameter: number,
                    isPeriodic: boolean,
                    firstKnotIndex: number,
                    lastKnotIndex: number,
                    knotIndex: Int32Array,
                    newParameter: Float64Array,
                ]),
            );
            return;
        }
        if (args.length === 7) {
            BSplineKnotAlgorithms.locateParameterInKnots(
                ...(args as [
                    degree: number,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts | null,
                    parameter: number,
                    periodic: boolean,
                    knotIndex: Int32Array,
                    newParameter: Float64Array,
                ]),
            );
            return;
        }
        BSplineKnotAlgorithms.locateParameterInDomain(
            ...(args as [
                knots: RangedArrayOfDoubles,
                parameter: number,
                isPeriodic: boolean,
                firstKnotIndex: number,
                lastKnotIndex: number,
                knotIndex: Int32Array,
                newParameter: Float64Array,
                firstParameter: number,
                lastParameter: number,
            ]),
        );
    }

    private static locateParameterBetweenKnots(
        degree: number,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
        parameter: number,
        isPeriodic: boolean,
        firstKnotIndex: number,
        lastKnotIndex: number,
        knotIndex: Int32Array,
        newParameter: Float64Array,
    ): void {
        let firstParameter = 0;
        let lastParameter = 1;
        if (isPeriodic) {
            firstParameter = knots.getValue(knots.getLower());
            lastParameter = knots.getValue(knots.getUpper());
        }
        BSplineKnotAlgorithms.locateParameter(
            knots,
            parameter,
            isPeriodic,
            firstKnotIndex,
            lastKnotIndex,
            knotIndex,
            newParameter,
            firstParameter,
            lastParameter,
        );
        knotIndex[0] = BSplineKnotAlgorithms.locateFlatSpan(
            knots,
            Math.min(firstKnotIndex, lastKnotIndex),
            newParameter[0]!,
            knotIndex[0]!,
        );
    }

    private static locateParameterBetweenFlatKnots(
        degree: number,
        knots: RangedArrayOfDoubles,
        parameter: number,
        isPeriodic: boolean,
        firstKnotIndex: number,
        lastKnotIndex: number,
        knotIndex: Int32Array,
        newParameter: Float64Array,
    ): void {
        if (isPeriodic) {
            BSplineKnotAlgorithms.locateParameter(
                knots,
                parameter,
                isPeriodic,
                firstKnotIndex,
                lastKnotIndex,
                knotIndex,
                newParameter,
                knots.getValue(knots.getLower() + degree),
                knots.getValue(knots.getUpper() - degree),
            );
        } else {
            BSplineKnotAlgorithms.locateParameter(
                knots,
                parameter,
                isPeriodic,
                firstKnotIndex,
                lastKnotIndex,
                knotIndex,
                newParameter,
                0,
                1,
            );
        }

        knotIndex[0] = BSplineKnotAlgorithms.locateFlatSpan(
            knots,
            Math.min(firstKnotIndex, lastKnotIndex),
            newParameter[0]!,
            knotIndex[0]!,
        );
    }

    private static locateParameterInKnots(
        degree: number,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
        parameter: number,
        periodic: boolean,
        knotIndex: Int32Array,
        newParameter: Float64Array,
    ): void {
        let firstIndex: number;
        let lastIndex: number;
        if (multiplicities !== null) {
            if (periodic) {
                firstIndex = knots.getLower();
                lastIndex = knots.getUpper();
            } else {
                firstIndex = BSplineKnotAlgorithms.getFirstUKnotIndex(degree, multiplicities);
                lastIndex = BSplineKnotAlgorithms.getLastUKnotIndex(degree, multiplicities);
            }
        } else {
            firstIndex = knots.getLower() + degree;
            lastIndex = knots.getUpper() - degree;
        }
        // Nonperiodic flat knots continue the curve outside its domain on the first or last
        // nonempty domain span. A reversed domain (fewer poles than the order) keeps the plain
        // location.
        const isFlat = multiplicities === null;
        const isBounded = !periodic && firstIndex < lastIndex;
        const isEndSpans = isFlat && isBounded;
        // A hint can select the derivative side at a seam. The last nonperiodic knot ends a span.
        const lastHint = isBounded ? lastIndex - 1 : lastIndex;
        if (
            knotIndex[0]! < firstIndex ||
            knotIndex[0]! > lastHint ||
            (isFlat && knotIndex[0]! < knots.getUpper() && BSplineKnotAlgorithms.isEmptyFlatSpan(knots, knotIndex[0]!))
        ) {
            BSplineKnotAlgorithms.locateParameter(
                knots,
                parameter,
                periodic,
                firstIndex,
                lastIndex,
                knotIndex,
                newParameter,
                knots.getValue(firstIndex),
                knots.getValue(lastIndex),
            );
            if (isEndSpans) {
                // The tolerance scan over equal knots may pass the last domain span.
                knotIndex[0] = Math.min(knotIndex[0]!, lastIndex - 1);
            }
        } else {
            newParameter[0] = parameter;
        }

        if (isFlat) {
            knotIndex[0] = BSplineKnotAlgorithms.locateFlatSpan(knots, firstIndex, newParameter[0]!, knotIndex[0]!);
            if (isEndSpans) {
                knotIndex[0] = BSplineKnotAlgorithms.selectNonemptyEndSpan(
                    knots,
                    firstIndex,
                    lastIndex,
                    newParameter[0]!,
                    knotIndex[0]!,
                );
            }
        }
    }

    private static locateParameterInDomain(
        knots: RangedArrayOfDoubles,
        parameter: number,
        isPeriodic: boolean,
        firstKnotIndex: number,
        lastKnotIndex: number,
        knotIndex: Int32Array,
        newParameter: Float64Array,
        firstParameter: number,
        lastParameter: number,
    ): void {
        /*
         Let knots are distributed as follows (the array is sorted in ascending order):

         K1, K1,..., K1, K1, K2, K2,..., K2, K2,..., Kn, Kn,..., Kn
         M1 times             M2 times             Mn times

         getNumberOfKnots = sum(M1+M2+...+Mn)
         If U <= K1 then knotIndex should be equal to M1.
         If U >= Kn then knotIndex should be equal to getNumberOfKnots-Mn-1.
         If Ki <= U < K(i+1) then knotIndex should be equal to sum (M1+M2+...+Mi).
         */
        let firstIndex: number;
        let lastIndex: number;
        if (firstKnotIndex < lastKnotIndex) {
            firstIndex = firstKnotIndex;
            lastIndex = lastKnotIndex;
        } else {
            firstIndex = lastKnotIndex;
            lastIndex = firstKnotIndex;
        }
        const lastSpan = lastIndex - 1;
        newParameter[0] = parameter;
        if (isPeriodic && (newParameter[0]! < firstParameter || newParameter[0]! > lastParameter)) {
            newParameter[0] = PeriodicParameter.getInPeriod(newParameter[0]!, firstParameter, lastParameter);
        }

        knotIndex[0] = BSplineKnotAlgorithms.findPosition(knots, newParameter[0]!, knotIndex[0]!);

        let distance: number;
        const lowerIndex = knots.getLower();
        const upperIndex = knots.getUpper();

        const epsilon = JavaMath.ulp(Math.min(Math.abs(knots.getValue(upperIndex)), Math.abs(parameter)));

        const knotArray = knots.getData();
        let knotArrayOffset = knots.getPosition(lowerIndex);
        knotArrayOffset -= lowerIndex;
        if (knotIndex[0]! < knots.getUpper()) {
            distance = newParameter[0]! - knotArray[knotArrayOffset + knotIndex[0]! + 1]!;
            if (distance < 0) {
                distance = -distance;
            }
            // <= to be coherent with Segment where eps corresponds to a bit of error.
            if (distance <= epsilon) {
                knotIndex[0]!++;
            }
        }
        if (knotIndex[0]! < firstIndex) {
            knotIndex[0] = firstIndex;
        }
        if (knotIndex[0]! > lastSpan) {
            knotIndex[0] = lastSpan;
        }

        if (knotIndex[0]! !== lastSpan) {
            let spanStart = knotArray[knotArrayOffset + knotIndex[0]!]!;
            let spanEnd = knotArray[knotArrayOffset + knotIndex[0]! + 1]!;
            distance = spanEnd - spanStart;
            if (distance < 0) {
                distance = -distance;
            }

            while (distance <= epsilon) {
                knotIndex[0]!++;

                if (knotIndex[0]! >= knots.getUpper()) {
                    break;
                }

                spanStart = spanEnd;
                spanEnd = knotArray[knotArrayOffset + knotIndex[0]! + 1]!;
                distance = spanEnd - spanStart;
                if (distance < 0) {
                    distance = -distance;
                }
            }
        }
    }

    /**
     * Finds the greatest multiplicity in a set of knots
     * between K1 and K2. multiplicities is the multiplicity
     * associated with each knot value.
     */
    public static getMaximumKnotMultiplicity(
        multiplicities: RangedArrayOfInts,
        firstKnotIndex: number,
        lastKnotIndex: number,
    ): number {
        let maximumMultiplicity = multiplicities.getValue(firstKnotIndex);
        for (let index = firstKnotIndex + 1; index <= lastKnotIndex; ++index) {
            maximumMultiplicity = Math.max(maximumMultiplicity, multiplicities.getValue(index));
        }
        return maximumMultiplicity;
    }

    /**
     * Returns the number of poles of the curve. Returns 0 if
     * one of the multiplicities is incorrect.
     *
     * * Non positive.
     *
     * * Greater than degree, or degree+1 at the first and
     * last knot of a non periodic curve.
     *
     * * The last periodicity on a periodic curve is not
     * equal to the first.
     *
     * * The sum of all of them on a periodic curve is not
     * greater than degree.
     */
    public static getNumberOfPoles(degree: number, periodic: boolean, multiplicities: RangedArrayOfInts): number {
        const lower = multiplicities.getLower();
        const upper = multiplicities.getUpper();
        const multiplicityArray = multiplicities.getData();
        const multiplicityArrayOffset = multiplicities.getPosition(lower);
        const firstMultiplicity = multiplicityArray[multiplicityArrayOffset]!;
        const lastMultiplicity = multiplicityArray[multiplicityArrayOffset + upper - lower]!;
        if (firstMultiplicity <= 0) {
            return 0;
        }
        if (lastMultiplicity <= 0) {
            return 0;
        }
        let multiplicitySum: number;
        if (periodic) {
            if (firstMultiplicity > degree) {
                return 0;
            }
            if (lastMultiplicity > degree) {
                return 0;
            }
            if (firstMultiplicity !== lastMultiplicity) {
                return 0;
            }
            multiplicitySum = firstMultiplicity;
        } else {
            const order = degree + 1;
            if (firstMultiplicity > order) {
                return 0;
            }
            if (lastMultiplicity > order) {
                return 0;
            }
            multiplicitySum = firstMultiplicity + lastMultiplicity - order;
        }

        for (let offset = 1; offset < upper - lower; offset++) {
            if (multiplicityArray[multiplicityArrayOffset + offset]! <= 0) {
                return 0;
            }
            if (multiplicityArray[multiplicityArrayOffset + offset]! > degree) {
                return 0;
            }
            multiplicitySum += multiplicityArray[multiplicityArrayOffset + offset]!;
        }
        // the sequence of knots of a periodic curve takes the ones that it needs outside of the period from only one more
        if (periodic && multiplicitySum + firstMultiplicity <= degree) {
            return 0;
        }
        return multiplicitySum;
    }

    /**
     * Returns the length of the sequence of knots with
     * repetition.
     *
     * periodic :
     *
     * Sum(multiplicities(i), i = multiplicities.getLower(); i <= multiplicities.getUpper());
     *
     * Non periodic :
     *
     * Sum(multiplicities(i); i = multiplicities.getLower(); i < multiplicities.getUpper())
     * + 2 * degree
     */
    public static getKnotSequenceLength(multiplicities: RangedArrayOfInts, degree: number, periodic: boolean): number {
        let length = 0;
        const lower = multiplicities.getLower();
        const upper = multiplicities.getUpper();
        const multiplicityArray = multiplicities.getData();
        let multiplicityArrayOffset = multiplicities.getPosition(lower);
        multiplicityArrayOffset -= lower;

        for (let knotIndex = lower; knotIndex <= upper; knotIndex++) {
            length += multiplicityArray[multiplicityArrayOffset + knotIndex]!;
        }
        if (periodic) {
            length += 2 * (degree + 1 - multiplicityArray[multiplicityArrayOffset + lower]!);
        }
        return length;
    }

    public static computeKnotSequence(
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        knotSequence: RangedArrayOfDoubles,
        periodic?: boolean,
    ): void;

    /**
     * Computes the sequence of knots knotSequence with
     * repetition of the knots of multiplicity greater
     * than 1.
     *
     * Length of knotSequence must be getKnotSequenceLength(multiplicities,degree,periodic)
     */
    public static computeKnotSequence(
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        degree: number,
        periodic: boolean,
        knotSequence: RangedArrayOfDoubles,
    ): void;
    public static computeKnotSequence(...args: unknown[]): void {
        if (args[2] instanceof RangedArrayOfDoubles) {
            BSplineKnotAlgorithms.computeKnotSequenceFromFirstKnot(
                ...(args as [
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts,
                    knotSequence: RangedArrayOfDoubles,
                    periodic?: boolean,
                ]),
            );
            return;
        }
        BSplineKnotAlgorithms.computeKnotSequenceOfDegree(
            ...(args as [
                knots: RangedArrayOfDoubles,
                multiplicities: RangedArrayOfInts,
                degree: number,
                periodic: boolean,
                knotSequence: RangedArrayOfDoubles,
            ]),
        );
    }

    private static computeKnotSequenceFromFirstKnot(
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        knotSequence: RangedArrayOfDoubles,
        periodic = false,
    ): void {
        BSplineKnotAlgorithms.computeKnotSequence(knots, multiplicities, 0, periodic, knotSequence);
    }

    private static computeKnotSequenceOfDegree(
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        degree: number,
        periodic: boolean,
        knotSequence: RangedArrayOfDoubles,
    ): void {
        const lowerMultiplicityIndex = multiplicities.getLower();
        const multiplicityArray = multiplicities.getData();
        let multiplicityArrayOffset = multiplicities.getPosition(lowerMultiplicityIndex);
        multiplicityArrayOffset -= lowerMultiplicityIndex;
        const lowerKnotIndex = knots.getLower();
        const upperKnotIndex = knots.getUpper();
        const knotArray = knots.getData();
        let knotArrayOffset = knots.getPosition(lowerKnotIndex);
        knotArrayOffset -= lowerKnotIndex;
        const numberOfExtraKnots = degree + 1 - multiplicityArray[multiplicityArrayOffset + lowerMultiplicityIndex]!; // for periodic
        let periodicKnotIndex: number;
        let sequenceEnd = periodic ? numberOfExtraKnots + 1 : 1;

        for (let knotIndex = lowerKnotIndex; knotIndex <= upperKnotIndex; knotIndex++) {
            const multiplicity = multiplicityArray[multiplicityArrayOffset + knotIndex]!;
            const knot = knotArray[knotArrayOffset + knotIndex]!;

            for (let repetition = 1; repetition <= multiplicity; repetition++) {
                knotSequence.setValue(sequenceEnd, knot);
                sequenceEnd++;
            }
        }
        if (periodic) {
            const period = knotArray[knotArrayOffset + upperKnotIndex]! - knotArray[knotArrayOffset + lowerKnotIndex]!;
            let repetition = 1;
            periodicKnotIndex = upperKnotIndex - 1;

            for (let sequenceIndex = numberOfExtraKnots; sequenceIndex >= 1; sequenceIndex--) {
                knotSequence.setValue(sequenceIndex, knotArray[knotArrayOffset + periodicKnotIndex]! - period);
                repetition++;
                if (repetition > multiplicityArray[multiplicityArrayOffset + periodicKnotIndex]!) {
                    periodicKnotIndex--;
                    repetition = 1;
                }
            }
            repetition = 1;
            periodicKnotIndex = lowerKnotIndex + 1;

            for (let sequenceIndex = sequenceEnd; sequenceIndex <= knotSequence.getUpper(); sequenceIndex++) {
                knotSequence.setValue(sequenceIndex, knotArray[knotArrayOffset + periodicKnotIndex]! + period);
                repetition++;
                if (repetition > multiplicityArray[multiplicityArrayOffset + periodicKnotIndex]!) {
                    periodicKnotIndex++;
                    repetition = 1;
                }
            }
        }
    }

    /**
     * Computes the sequence of knots knots without
     * repetition of the knots of multiplicity greater
     * than 1.
     *
     * Length of <knots> and <multiplicities> must be
     * the number of different knots of knotSequence
     */
    public static computeKnots(
        knotSequence: RangedArrayOfDoubles,
        knots: RangedArrayOfDoubles,
        multiplicity: RangedArrayOfInts,
        _periodic = false,
    ): void {
        let knot = knotSequence.getValue(1);
        let knotIndex = 1;
        knots.setValue(knotIndex, knot);
        multiplicity.setValue(knotIndex, 1);

        for (let sequenceIndex = 2; sequenceIndex <= knotSequence.getLength(); sequenceIndex++) {
            // test on strict equality on nodes
            if (knotSequence.getValue(sequenceIndex) !== knot) {
                knot = knotSequence.getValue(sequenceIndex);
                knotIndex++;
                knots.setValue(knotIndex, knot);
                multiplicity.setValue(knotIndex, 1);
            } else {
                multiplicity.setValue(knotIndex, multiplicity.getValue(knotIndex) + 1);
            }
        }
    }

    /**
     * Analyses if the knots distribution is "Uniform"
     * or "NonUniform" between the knot firstKnotIndex and the
     * knot lastKnotIndex. There is no repetition of knot in the
     * knots'sequence <knots>.
     */
    public static getKnotSpacing(
        knots: RangedArrayOfDoubles,
        firstKnotIndex: number,
        lastKnotIndex: number,
    ): BSplineKnotSpacing {
        if (firstKnotIndex + 1 > knots.getUpper()) {
            return BSplineKnotSpacing.KNOT_SPACING_UNIFORM;
        }

        let spanStart = Math.abs(knots.getValue(firstKnotIndex));
        let spanEnd = Math.abs(knots.getValue(firstKnotIndex + 1));
        let previousLength = Math.abs(spanEnd - spanStart);
        let epsilon = JavaMath.ulp(spanStart) + JavaMath.ulp(spanEnd) + JavaMath.ulp(previousLength);

        for (let knotIndex = firstKnotIndex + 1; knotIndex < lastKnotIndex; knotIndex++) {
            spanStart = Math.abs(knots.getValue(knotIndex));
            spanEnd = Math.abs(knots.getValue(knotIndex + 1));
            const length = Math.abs(spanEnd - spanStart);

            if (Math.abs(length - previousLength) > epsilon) {
                return BSplineKnotSpacing.KNOT_SPACING_NON_UNIFORM;
            }

            previousLength = length;
            epsilon = JavaMath.ulp(spanStart) + JavaMath.ulp(spanEnd) + JavaMath.ulp(previousLength);
        }

        return BSplineKnotSpacing.KNOT_SPACING_UNIFORM;
    }

    /**
     * Analyses the distribution of multiplicities between
     * the knot firstKnotIndex and the Knot lastKnotIndex.
     */
    public static getMultiplicityDistribution(
        multiplicities: RangedArrayOfInts,
        firstKnotIndex: number,
        lastKnotIndex: number,
    ): BSplineMultiplicityDistribution {
        const firstIndex = Math.min(firstKnotIndex, lastKnotIndex);
        const lastIndex = Math.max(firstKnotIndex, lastKnotIndex);

        if (firstIndex + 1 > multiplicities.getUpper()) {
            return BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_CONSTANT;
        }

        const firstMultiplicity = multiplicities.getValue(firstIndex);
        let distribution = BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_CONSTANT;
        let multiplicity = multiplicities.getValue(firstIndex + 1);

        for (
            let knotIndex = firstIndex + 1;
            knotIndex <= lastIndex &&
            distribution !== BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_NON_CONSTANT;
            knotIndex++
        ) {
            if (knotIndex === firstIndex + 1) {
                if (multiplicity !== firstMultiplicity) {
                    distribution = BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_QUASI_CONSTANT;
                }
            } else if (knotIndex === lastIndex) {
                if (distribution === BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_QUASI_CONSTANT) {
                    if (firstMultiplicity !== multiplicities.getValue(knotIndex)) {
                        distribution = BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_NON_CONSTANT;
                    }
                } else {
                    if (multiplicity !== multiplicities.getValue(knotIndex)) {
                        distribution = BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_NON_CONSTANT;
                    }
                }
            } else {
                if (multiplicity !== multiplicities.getValue(knotIndex)) {
                    distribution = BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_NON_CONSTANT;
                }
                multiplicity = multiplicities.getValue(knotIndex);
            }
        }

        return distribution;
    }

    /**
     * Analyzes the array of knots.
     * Returns the form and the maximum knot multiplicity.
     */
    public static analyzeKnots(
        degree: number,
        periodic: boolean,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        knotDistribution: BSplineKnotDistribution[],
        maximumMultiplicity: Int32Array,
    ): void {
        knotDistribution[0] = BSplineKnotDistribution.KNOT_DISTRIBUTION_NON_UNIFORM;

        const knotSpacing = BSplineKnotAlgorithms.getKnotSpacing(knots, 1, knots.getLength());

        if (knotSpacing === BSplineKnotSpacing.KNOT_SPACING_UNIFORM) {
            const multiplicityDistribution = BSplineKnotAlgorithms.getMultiplicityDistribution(
                multiplicities,
                1,
                multiplicities.getLength(),
            );
            switch (multiplicityDistribution) {
                case BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_NON_CONSTANT:
                    break;
                case BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_CONSTANT:
                    if (knots.getLength() === 2) {
                        knotDistribution[0] = BSplineKnotDistribution.KNOT_DISTRIBUTION_PIECEWISE_BEZIER;
                    } else {
                        if (multiplicities.getValue(1) === 1) {
                            knotDistribution[0] = BSplineKnotDistribution.KNOT_DISTRIBUTION_UNIFORM;
                        }
                    }
                    break;
                case BSplineMultiplicityDistribution.MULTIPLICITY_DISTRIBUTION_QUASI_CONSTANT:
                    if (multiplicities.getValue(1) === degree + 1) {
                        const innerMultiplicity = multiplicities.getValue(2);
                        if (innerMultiplicity === degree) {
                            knotDistribution[0] = BSplineKnotDistribution.KNOT_DISTRIBUTION_PIECEWISE_BEZIER;
                        } else if (innerMultiplicity === 1) {
                            knotDistribution[0] = BSplineKnotDistribution.KNOT_DISTRIBUTION_QUASI_UNIFORM;
                        }
                    }
                    break;
            }
        }

        const firstKnotIndex = periodic
            ? knots.getLower()
            : BSplineKnotAlgorithms.getFirstUKnotIndex(degree, multiplicities);
        const lastKnotIndex = periodic
            ? knots.getUpper()
            : BSplineKnotAlgorithms.getLastUKnotIndex(degree, multiplicities);
        maximumMultiplicity[0] = 0;
        if (lastKnotIndex - firstKnotIndex !== 1) {
            for (let knotIndex = firstKnotIndex + 1; knotIndex < lastKnotIndex; knotIndex++) {
                const multiplicity = multiplicities.getValue(knotIndex);
                maximumMultiplicity[0] = Math.max(maximumMultiplicity[0]!, multiplicity);
            }
        }
    }

    /**
     * Reparametrizes a B-spline curve to [U1, U2].
     * The knot values are recomputed such that knots (lower) = U1
     * and knots (upper) = U2 but the knot form is not modified.
     * Warnings:
     * In the array knots the values must be in ascending order.
     * U1 must not be equal to U2 to avoid division by zero.
     */
    public static reparametrize(startParameter: number, endParameter: number, knots: RangedArrayOfDoubles): void {
        const lower = knots.getLower();
        const upper = knots.getUpper();
        const firstParameter = Math.min(startParameter, endParameter);
        const lastParameter = Math.max(startParameter, endParameter);
        const newLength = lastParameter - firstParameter;
        const knotSpacing = BSplineKnotAlgorithms.getKnotSpacing(knots, lower, upper);
        if (knotSpacing === BSplineKnotSpacing.KNOT_SPACING_UNIFORM) {
            const knotStep = newLength / (upper - lower);
            knots.setValue(lower, firstParameter);

            for (let knotIndex = lower + 1; knotIndex <= upper; knotIndex++) {
                knots.setValue(knotIndex, knots.getValue(knotIndex - 1) + knotStep);
            }
        } else {
            let previousKnot = knots.getValue(lower);
            const oldLength = knots.getValue(upper) - knots.getValue(lower);
            knots.setValue(lower, firstParameter);

            for (let knotIndex = lower + 1; knotIndex <= upper; knotIndex++) {
                const knot = knots.getValue(knotIndex);
                const ratio = (knot - previousKnot) / oldLength;
                knots.setValue(knotIndex, knots.getValue(knotIndex - 1) + newLength * ratio);

                // for CheckCurveData
                const epsilon = JavaMath.ulp(Math.abs(knots.getValue(knotIndex - 1)));
                if (knots.getValue(knotIndex) - knots.getValue(knotIndex - 1) <= epsilon) {
                    knots.setValue(
                        knotIndex,
                        JavaMath.nextAfter(knots.getValue(knotIndex - 1) + epsilon, Double.MAX_VALUE),
                    );
                }

                previousKnot = knot;
            }
        }
    }

    /**
     * Reverses the array knots to become the knots
     * sequence of the reversed curve.
     */
    public static reverse(knots: RangedArrayOfDoubles): void;

    /** Reverses the array of multiplicities. */
    public static reverse(multiplicities: RangedArrayOfInts): void;
    public static reverse(...args: unknown[]): void {
        if (args[0] instanceof RangedArrayOfDoubles) {
            BSplineKnotAlgorithms.reverseKnots(...(args as [knots: RangedArrayOfDoubles]));
            return;
        }
        BSplineKnotAlgorithms.reverseMultiplicities(...(args as [multiplicities: RangedArrayOfInts]));
    }

    private static reverseKnots(knots: RangedArrayOfDoubles): void {
        let firstIndex = knots.getLower();
        let lastIndex = knots.getUpper();
        let previousFirstKnot = knots.getValue(firstIndex);
        let previousLastKnot = knots.getValue(lastIndex);
        let newFirstKnot = previousFirstKnot;
        let newLastKnot = previousLastKnot;
        firstIndex++;
        lastIndex--;

        while (firstIndex <= lastIndex) {
            newFirstKnot += previousLastKnot - knots.getValue(lastIndex);
            newLastKnot -= knots.getValue(firstIndex) - previousFirstKnot;
            previousFirstKnot = knots.getValue(firstIndex);
            previousLastKnot = knots.getValue(lastIndex);
            knots.setValue(firstIndex, newFirstKnot);
            knots.setValue(lastIndex, newLastKnot);
            firstIndex++;
            lastIndex--;
        }
    }

    private static reverseMultiplicities(multiplicities: RangedArrayOfInts): void {
        let firstIndex = multiplicities.getLower();
        let lastIndex = multiplicities.getUpper();
        for (; firstIndex < lastIndex; firstIndex++, lastIndex--) {
            const multiplicity = multiplicities.getValue(firstIndex);
            multiplicities.setValue(firstIndex, multiplicities.getValue(lastIndex));
            multiplicities.setValue(lastIndex, multiplicity);
        }
    }

    /** Used as argument for a flatknots evaluation. */
    public static noMultiplicities(): RangedArrayOfInts | null {
        return null;
    }

    /**
     * Stores in localKnots the useful knots for the scheme of de Boor
     * on the span knots(index) - knots(index+1)
     */
    public static buildKnots(
        degree: number,
        index: number,
        periodic: boolean,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
        localKnots: Float64Array,
        localKnotsOffset: number,
    ): void {
        if (multiplicities === null) {
            if (degree > 0) {
                localKnots.set(
                    knots
                        .getData()
                        .subarray(
                            knots.getPosition(index - degree + 1),
                            knots.getPosition(index - degree + 1) + 2 * degree,
                        ),
                    localKnotsOffset,
                );
            }
            return;
        }

        const localKnotArray = localKnots;
        const localKnotArrayOffset = localKnotsOffset;
        const lastLowerPosition = degree - 1;
        const lowerIndex = multiplicities.getLower();
        const upperIndex = multiplicities.getUpper();
        let period = 0;
        let lowerKnotIndex = index;
        let lowerRepetition = 0;
        let upperKnotIndex = index + 1;
        let upperRepetition = 0;
        let lowerOffset = 0;
        let upperOffset = 0;
        let hasLowerKnot = true;
        let hasUpperKnot = true;
        if (periodic) {
            period = knots.getLast() - knots.getFirst();
            if (upperKnotIndex > upperIndex) {
                upperKnotIndex = lowerIndex + 1;
                upperOffset = period;
            }
        }
        // Find the knots around index
        for (let step = 0; step < degree; step++) {
            if (hasLowerKnot) {
                lowerRepetition++;
                if (lowerRepetition > multiplicities.getValue(lowerKnotIndex)) {
                    lowerRepetition = 1;
                    lowerKnotIndex--;
                    hasLowerKnot = lowerKnotIndex >= lowerIndex;
                    if (periodic && !hasLowerKnot) {
                        lowerKnotIndex = upperIndex - 1;
                        lowerOffset = period;
                        hasLowerKnot = true;
                    }
                }
                if (hasLowerKnot) {
                    localKnotArray[localKnotArrayOffset + lastLowerPosition - step] =
                        knots.getValue(lowerKnotIndex) - lowerOffset;
                }
            }
            if (hasUpperKnot) {
                upperRepetition++;
                if (upperRepetition > multiplicities.getValue(upperKnotIndex)) {
                    upperRepetition = 1;
                    upperKnotIndex++;
                    hasUpperKnot = upperKnotIndex <= upperIndex;
                    if (periodic && !hasUpperKnot) {
                        upperKnotIndex = lowerIndex + 1;
                        upperOffset = period;
                        hasUpperKnot = true;
                    }
                }
                if (hasUpperKnot) {
                    localKnotArray[localKnotArrayOffset + degree + step] = knots.getValue(upperKnotIndex) + upperOffset;
                }
            }
        }
    }

    /**
     * Return the index of the first Pole to use on the
     * span multiplicities(index) - multiplicities(index+1). This index
     * must be added to Poles.getLower().
     */
    public static getPoleIndex(
        degree: number,
        index: number,
        periodic: boolean,
        multiplicities: RangedArrayOfInts,
    ): number {
        let poleIndex = 0;

        for (let knotIndex = multiplicities.getLower(); knotIndex <= index; knotIndex++) {
            poleIndex += multiplicities.getValue(knotIndex);
        }
        if (periodic) {
            poleIndex -= multiplicities.getValue(multiplicities.getLower());
        } else {
            poleIndex -= degree + 1;
        }

        return poleIndex;
    }

    /**
     * Merges two knot vector by setting the starting and
     * ending values to startValue and endValue
     */
    public static mergeBSplineKnots(
        tolerance: number,
        startValue: number,
        endValue: number,
        firstDegree: number,
        firstKnots: RangedArrayOfDoubles,
        firstMultiplicities: RangedArrayOfInts,
        secondDegree: number,
        secondKnots: RangedArrayOfDoubles,
        secondMultiplicities: RangedArrayOfInts,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
    ): number {
        let numberOfPoles: number;
        let continuity: number;
        let degree: number;
        let numberOfKnots: number;
        if (startValue < endValue - tolerance) {
            const scaledFirstKnots = new RangedArrayOfDoubles(1, firstKnots.getLength());
            const scaledSecondKnots = new RangedArrayOfDoubles(1, secondKnots.getLength());
            degree = firstDegree + secondDegree;
            let index = 1;

            for (let knotIndex = firstKnots.getLower(); knotIndex <= firstKnots.getUpper(); knotIndex++) {
                scaledFirstKnots.setValue(index, firstKnots.getValue(knotIndex));
                index += 1;
            }
            index = 1;

            for (let knotIndex = secondKnots.getLower(); knotIndex <= secondKnots.getUpper(); knotIndex++) {
                scaledSecondKnots.setValue(index, secondKnots.getValue(knotIndex));
                index += 1;
            }
            BSplineKnotAlgorithms.reparametrize(startValue, endValue, scaledFirstKnots);

            BSplineKnotAlgorithms.reparametrize(startValue, endValue, scaledSecondKnots);
            numberOfKnots = 0;
            let secondIndex = 1;

            for (let firstIndex = 1; firstIndex <= scaledFirstKnots.getLength(); firstIndex++) {
                while (
                    secondIndex <= scaledSecondKnots.getLength() &&
                    scaledSecondKnots.getValue(secondIndex) <= scaledFirstKnots.getValue(firstIndex) - tolerance
                ) {
                    secondIndex += 1;
                    numberOfKnots += 1;
                }

                while (
                    secondIndex <= scaledSecondKnots.getLength() &&
                    scaledSecondKnots.getValue(secondIndex) <= scaledFirstKnots.getValue(firstIndex) + tolerance
                ) {
                    secondIndex += 1;
                }
                numberOfKnots += 1;
            }
            newKnots.move(new RangedArrayOfDoubles(1, numberOfKnots));
            newMultiplicities.move(new RangedArrayOfInts(1, numberOfKnots));
            numberOfKnots = 1;
            secondIndex = 1;

            for (let firstIndex = 1; firstIndex <= scaledFirstKnots.getLength(); firstIndex++) {
                while (
                    secondIndex <= scaledSecondKnots.getLength() &&
                    scaledSecondKnots.getValue(secondIndex) <= scaledFirstKnots.getValue(firstIndex) - tolerance
                ) {
                    newKnots.setValue(numberOfKnots, scaledSecondKnots.getValue(secondIndex));
                    newMultiplicities.setValue(numberOfKnots, secondMultiplicities.getValue(secondIndex) + firstDegree);
                    secondIndex += 1;
                    numberOfKnots += 1;
                }
                let isMultiplicitySet = 0;

                while (
                    secondIndex <= scaledSecondKnots.getLength() &&
                    scaledSecondKnots.getValue(secondIndex) <= scaledFirstKnots.getValue(firstIndex) + tolerance
                ) {
                    continuity = Math.min(
                        firstDegree - firstMultiplicities.getValue(firstIndex),
                        secondDegree - secondMultiplicities.getValue(secondIndex),
                    );
                    isMultiplicitySet = 1;
                    newMultiplicities.setValue(numberOfKnots, degree - continuity);
                    secondIndex += 1;
                }

                newKnots.setValue(numberOfKnots, scaledFirstKnots.getValue(firstIndex));
                if (!(isMultiplicitySet !== 0)) {
                    newMultiplicities.setValue(numberOfKnots, firstMultiplicities.getValue(firstIndex) + secondDegree);
                }
                numberOfKnots += 1;
            }
            numberOfKnots -= 1;
            newMultiplicities.setValue(1, degree + 1);
            newMultiplicities.setValue(numberOfKnots, degree + 1);
            index = 0;

            for (let knotIndex = 1; knotIndex <= numberOfKnots; knotIndex++) {
                index += newMultiplicities.getValue(knotIndex);
            }
            numberOfPoles = index - degree - 1;
        } else {
            degree = firstDegree + secondDegree;
            numberOfKnots = 2;
            newKnots.move(new RangedArrayOfDoubles(1, numberOfKnots));
            newKnots.setValue(1, startValue);
            newKnots.setValue(numberOfKnots, endValue);

            newMultiplicities.move(new RangedArrayOfInts(1, numberOfKnots));
            newMultiplicities.setValue(1, degree + 1);
            newMultiplicities.setValue(numberOfKnots, degree + 1);
            numberOfPoles = BSplineKnotAlgorithms.getNumberOfPoles(degree, false, newMultiplicities);
        }
        return numberOfPoles;
    }

    /**
     * Returns the shared array with the flat knots for a Bezier curve of any degree. The ones of the specified degree start
     * at getFlatBezierKnotsOffset(degree). Do not modify its elements.
     * Raises OutOfRange if degree > getMaximumDegree()
     */
    public static getFlatBezierKnots(degree: number): Float64Array {
        if (degree < 1 || degree > PolynomialAlgorithms.MAXIMUM_DEGREE || PolynomialAlgorithms.MAXIMUM_DEGREE !== 25) {
            throw new IndexOutOfBoundsException("Bezier curve degree greater than maximal supported");
        }

        return BSplineKnotAlgorithms.BEZIER_KNOTS;
    }

    /** Position in getFlatBezierKnots(degree) of the first knot of the degree. */
    public static getFlatBezierKnotsOffset(degree: number): number {
        return BSplineKnotAlgorithms.BEZIER_KNOTS.length / 2 - 1 - degree;
    }

    /**
     * builds the Schoenberg points from the flat knot
     * used to interpolate a BSpline since the
     * BSpline matrix is invertible.
     */
    public static buildSchoenbergPoints(
        degree: number,
        flatKnots: RangedArrayOfDoubles,
        parameters: RangedArrayOfDoubles,
    ): void {
        const inverse = 1.0 / degree;

        for (let parameterIndex = parameters.getLower(); parameterIndex <= parameters.getUpper(); parameterIndex++) {
            parameters.setValue(parameterIndex, 0.0);

            for (let knotOffset = 1; knotOffset <= degree; knotOffset++) {
                parameters.setValue(
                    parameterIndex,
                    parameters.getValue(parameterIndex) + flatKnots.getValue(knotOffset + parameterIndex),
                );
            }
            parameters.setValue(parameterIndex, parameters.getValue(parameterIndex) * inverse);
        }
    }

    /**
     * Splits the given range to BSpline intervals of given continuity.
     * A periodic seam is always an interval boundary.
     * @param knots the knots of BSpline
     * @param multiplicities the knots' multiplicities
     * @param degree the degree of BSpline
     * @param isPeriodic the periodicity of BSpline
     * @param continuity the target interval's continuity
     * @param firstParameter the begin of the target range
     * @param lastParameter the end of the target range
     * @param tolerance the tolerance
     * @param intervals the array to store intervals if isn't null;
     *                an empty array is allocated with bounds [1, count+1]
     * @return the number of intervals
     */
    public static getIntervals(
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        degree: number,
        isPeriodic: boolean,
        continuity: number,
        firstParameter: number,
        lastParameter: number,
        tolerance: number,
        intervals: RangedArrayOfDoubles | null,
    ): number {
        if (intervals !== null && intervals.isEmpty()) {
            const count = BSplineKnotAlgorithms.getIntervals(
                knots,
                multiplicities,
                degree,
                isPeriodic,
                continuity,
                firstParameter,
                lastParameter,
                tolerance,
                null,
            );
            intervals.resize(1, count + 1, false);
        }

        // Domain end knots are implicit. A periodic seam belongs to the next turn.
        const firstKnot = isPeriodic
            ? 0
            : BSplineKnotAlgorithms.getFirstUKnotIndex(degree, multiplicities) - multiplicities.getLower();
        const lastKnot = isPeriodic
            ? knots.size() - 1
            : BSplineKnotAlgorithms.getLastUKnotIndex(degree, multiplicities) - multiplicities.getLower();
        const maximumMultiplicity = degree - continuity;
        const breaks = new Float64Array(lastKnot - firstKnot);
        let numberOfBreaks = 0;
        for (let knotIndex = isPeriodic ? 0 : firstKnot + 1; knotIndex < lastKnot; ++knotIndex) {
            if (knotIndex === 0 || multiplicities.at(knotIndex) > maximumMultiplicity) {
                breaks[numberOfBreaks++] = knots.at(knotIndex);
            }
        }

        const period = isPeriodic ? knots.getLast() - knots.getFirst() : 0.0;
        // Compare in the output parameter space at rounded seams.
        const firstTurn = BSplineKnotAlgorithms.getTurn(knots, isPeriodic, period, firstParameter);
        const lastTurn = BSplineKnotAlgorithms.getTurn(knots, isPeriodic, period, lastParameter);
        // Callers allocate one more boundary than the number of intervals using signed bounds.
        if ((lastTurn - firstTurn + 1) * numberOfBreaks + 2 > Integer.MAX_VALUE) {
            throw new IndexOutOfBoundsException("BSplineKnotAlgorithms.getIntervals: too many interval boundaries");
        }

        let count = 0;

        // Break images are increasing but may coincide after rounding; keep strictly increasing ones.
        // The tolerance removes the first break near first and, unless last is a break,
        // the last break near last.
        BSplineKnotAlgorithms.appendBoundary(intervals, count++, firstParameter);
        let previousParameter = firstParameter;
        let isFirstBreak = true;
        let startsOnBreak = false;
        let endsOnBreak = false;
        for (let turnIndex = firstTurn; turnIndex <= lastTurn && !endsOnBreak; turnIndex += 1.0) {
            const turnShift = turnIndex * period;
            for (let breakIndex = 0; breakIndex < numberOfBreaks; ++breakIndex) {
                const breakParameter = BSplineKnotAlgorithms.getShifted(
                    knots,
                    isPeriodic,
                    period,
                    breaks[breakIndex]!,
                    turnShift,
                );
                if (
                    breakParameter <= previousParameter ||
                    (count === 1 &&
                        BSplineKnotAlgorithms.isSameParameter(isPeriodic, period, breakParameter, firstParameter))
                ) {
                    startsOnBreak =
                        startsOnBreak ||
                        BSplineKnotAlgorithms.isSameParameter(isPeriodic, period, breakParameter, firstParameter);
                    continue;
                }
                if (
                    breakParameter >= lastParameter ||
                    BSplineKnotAlgorithms.isSameParameter(isPeriodic, period, breakParameter, lastParameter)
                ) {
                    endsOnBreak = BSplineKnotAlgorithms.isSameParameter(
                        isPeriodic,
                        period,
                        breakParameter,
                        lastParameter,
                    );
                    break;
                }
                if (isFirstBreak) {
                    isFirstBreak = false;
                    if (breakParameter - firstParameter < tolerance) {
                        continue;
                    }
                }
                BSplineKnotAlgorithms.appendBoundary(intervals, count++, breakParameter);
                previousParameter = breakParameter;
            }
        }
        if (
            firstParameter === lastParameter &&
            (startsOnBreak || firstParameter === knots.at(firstKnot) || firstParameter === knots.at(lastKnot))
        ) {
            return 0;
        }
        if (!endsOnBreak && count > 1 && lastParameter - previousParameter < tolerance) {
            --count;
        }
        BSplineKnotAlgorithms.appendBoundary(intervals, count++, lastParameter);
        return count - 1;
    }

    /** Adding the period to the first knot can round away from the last knot. */
    private static getShifted(
        knots: RangedArrayOfDoubles,
        isPeriodic: boolean,
        period: number,
        knot: number,
        shift: number,
    ): number {
        return isPeriodic && shift === period && knot === knots.getFirst() ? knots.getLast() : knot + shift;
    }

    private static getTurn(
        knots: RangedArrayOfDoubles,
        isPeriodic: boolean,
        period: number,
        parameter: number,
    ): number {
        if (!isPeriodic || (parameter >= knots.getFirst() && parameter < knots.getLast())) {
            return 0.0;
        }
        const turnNumber = Math.floor((parameter - knots.getFirst()) / period);
        if (!Number.isFinite(turnNumber) || turnNumber + 1 === turnNumber) {
            throw new IndexOutOfBoundsException("BSplineKnotAlgorithms.getIntervals: invalid period index");
        }
        // Compare in the output parameter space at rounded seams.
        if (
            BSplineKnotAlgorithms.getShifted(knots, isPeriodic, period, knots.getFirst(), turnNumber * period) >
            parameter
        ) {
            return turnNumber - 1;
        }
        return BSplineKnotAlgorithms.getShifted(
            knots,
            isPeriodic,
            period,
            knots.getFirst(),
            (turnNumber + 1) * period,
        ) <= parameter
            ? turnNumber + 1
            : turnNumber;
    }

    private static appendBoundary(intervals: RangedArrayOfDoubles | null, count: number, parameter: number): void {
        if (intervals !== null) {
            if (!(count < intervals.size())) {
                throw new IllegalArgumentException("BSplineKnotAlgorithms.getIntervals: insufficient output capacity");
            }
            intervals.setAt(count, parameter);
        }
    }

    /**
     * A periodic parameter cannot be told from another one that rounds to the same value
     * after a one-period shift; such a break coincides with the range end.
     */
    private static isSameParameter(
        isPeriodic: boolean,
        period: number,
        parameter: number,
        endParameter: number,
    ): boolean {
        if (parameter === endParameter) {
            return true;
        }
        const sign = endParameter < 0.0 ? -period : period;
        return isPeriodic && parameter + sign === endParameter + sign;
    }

    /**
     * True when the flat-knot span [K(index), K(index + 1)) has equal knots and therefore
     * no polynomial piece.
     */
    private static isEmptyFlatSpan(knots: RangedArrayOfDoubles, index: number): boolean {
        return !(knots.getValue(index) < knots.getValue(index + 1));
    }

    /** Select the nearest nonempty polynomial at a nonperiodic domain end. */
    private static selectNonemptyEndSpan(
        knots: RangedArrayOfDoubles,
        first: number,
        last: number,
        parameter: number,
        knotIndex: number,
    ): number {
        if (knotIndex < first || knotIndex >= last || !BSplineKnotAlgorithms.isEmptyFlatSpan(knots, knotIndex)) {
            return knotIndex;
        }
        let left = knotIndex - 1;
        while (left >= first && BSplineKnotAlgorithms.isEmptyFlatSpan(knots, left)) {
            --left;
        }
        let right = knotIndex + 1;
        while (right < last && BSplineKnotAlgorithms.isEmptyFlatSpan(knots, right)) {
            ++right;
        }
        const hasLeft = left >= first;
        const hasRight = right < last;
        if (hasLeft && (parameter >= knots.getValue(knotIndex) || !hasRight)) {
            knotIndex = left;
        } else if (hasRight) {
            knotIndex = right;
        }
        return knotIndex;
    }

    /** Corrects tolerance-based location to the actual flat-knot span. */
    private static locateFlatSpan(
        knots: RangedArrayOfDoubles,
        first: number,
        parameter: number,
        knotIndex: number,
    ): number {
        while (knotIndex > first && parameter < knots.getValue(knotIndex)) {
            --knotIndex;
        }
        return knotIndex;
    }
}
