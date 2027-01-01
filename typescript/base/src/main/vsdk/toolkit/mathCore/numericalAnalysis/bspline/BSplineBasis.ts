import { Double } from "../../../../../java/lang/Double.js";
import { IllegalArgumentException } from "../../../../../java/lang/IllegalArgumentException.js";
import { IndexOutOfBoundsException } from "../../../../../java/lang/IndexOutOfBoundsException.js";
import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { NoSuchElementException } from "../../../../../java/util/NoSuchElementException.js";
import { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "../../../common/dataStructures/RangedArrayOfInts.js";
import { ContinuityOrder } from "../../numerics/ContinuityOrder.js";
import { PolynomialAlgorithms } from "../polynomial/PolynomialAlgorithms.js";
import { BSplineKnotAlgorithms } from "./BSplineKnotAlgorithms.js";
import { BSplineKnotDistribution } from "./BSplineKnotDistribution.js";
import { InvalidBSplineException } from "./InvalidBSplineException.js";

/**
 * The B-spline functions Ni of one parameter, without any geometry: the degree and the knots define them.
 *
 * Each Ni is a polynomial by pieces, that changes of piece at the knots, and is not zero only in degree + 1 intervals between
 * knots. At each parameter all of them add 1. A curve is the sum of its poles, each one multiplied by its function; a surface
 * has one basis for each parameter.
 *
 * The data are the degree, the different knots with their multiplicities, and if the functions are periodic. The other
 * attributes are computed from them: the flat knots (each knot repeated as many times as its multiplicity), their
 * distribution, and the continuity at the knots. All the arrays start at 1, except the flat knots when they are the knots.
 */
export class BSplineBasis {
    private knots: RangedArrayOfDoubles = new RangedArrayOfDoubles();
    private multiplicities: RangedArrayOfInts = new RangedArrayOfInts();
    private flatKnots: RangedArrayOfDoubles = new RangedArrayOfDoubles();
    private degree = 0;
    private periodic = false;
    private knotDistribution: BSplineKnotDistribution = BSplineKnotDistribution.KNOT_DISTRIBUTION_NON_UNIFORM;
    private continuity: ContinuityOrder = ContinuityOrder.CONTINUITY_C0;
    private update(): void {
        const maximumMultiplicity = Int32Array.of(0);
        const distribution: BSplineKnotDistribution[] = new Array<BSplineKnotDistribution>(1);
        BSplineKnotAlgorithms.analyzeKnots(
            this.degree,
            this.periodic,
            this.knots,
            this.multiplicities,
            distribution,
            maximumMultiplicity,
        );
        this.knotDistribution = distribution[0]!;

        if (this.knotDistribution === BSplineKnotDistribution.KNOT_DISTRIBUTION_UNIFORM && !this.periodic) {
            this.flatKnots.resize(this.knots.getLower(), this.knots.getUpper(), false);
            this.flatKnots.assign(this.knots);
        } else {
            this.flatKnots.resize(
                1,
                BSplineKnotAlgorithms.getKnotSequenceLength(this.multiplicities, this.degree, this.periodic),
                false,
            );
            BSplineKnotAlgorithms.computeKnotSequence(
                this.knots,
                this.multiplicities,
                this.degree,
                this.periodic,
                this.flatKnots,
            );
        }

        if (maximumMultiplicity[0]! === 0) {
            this.continuity = ContinuityOrder.CONTINUITY_CN;
            return;
        }
        switch (this.degree - maximumMultiplicity[0]!) {
            case 0:
                this.continuity = ContinuityOrder.CONTINUITY_C0;
                break;
            case 1:
                this.continuity = ContinuityOrder.CONTINUITY_C1;
                break;
            case 2:
                this.continuity = ContinuityOrder.CONTINUITY_C2;
                break;
            default:
                this.continuity = ContinuityOrder.CONTINUITY_C3;
                break;
        }
    }

    public constructor();

    /** Copies the arrays. Throws InvalidBSplineException if they do not define a basis. */
    public constructor(
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        degree: number,
        periodic: boolean,
    );
    public constructor(other: BSplineBasis);
    public constructor(...args: unknown[]) {
        if (args.length === 0) {
            return;
        }

        if (args.length !== 1) {
            const [knots, multiplicities, degree, periodic] = args as [
                knots: RangedArrayOfDoubles,
                multiplicities: RangedArrayOfInts,
                degree: number,
                periodic: boolean,
            ];
            this.degree = degree;
            this.periodic = periodic;
            BSplineBasis.validate(knots, multiplicities, degree);
            if (BSplineKnotAlgorithms.getNumberOfPoles(degree, periodic, multiplicities) === 0) {
                throw new InvalidBSplineException("BSplineBasis: the multiplicities do not define functions");
            }

            this.knots.resize(1, knots.getLength(), false);
            this.knots.copyValues(knots);

            this.multiplicities.resize(1, multiplicities.getLength(), false);
            this.multiplicities.copyValues(multiplicities);

            this.update();
        } else {
            const [other] = args as [other: BSplineBasis];
            this.knots = new RangedArrayOfDoubles(other.knots);
            this.multiplicities = new RangedArrayOfInts(other.multiplicities);
            this.flatKnots = new RangedArrayOfDoubles(other.flatKnots);
            this.degree = other.degree;
            this.periodic = other.periodic;
            this.knotDistribution = other.knotDistribution;
            this.continuity = other.continuity;
        }
    }

    /** Throws InvalidBSplineException if the arrays do not define a basis. */
    public static validate(knots: RangedArrayOfDoubles, multiplicities: RangedArrayOfInts, degree: number): void {
        if (degree < 1 || degree > PolynomialAlgorithms.MAXIMUM_DEGREE) {
            throw new InvalidBSplineException("BSplineBasis: invalid degree");
        }
        if (knots.getLength() !== multiplicities.getLength()) {
            throw new InvalidBSplineException("BSplineBasis: Knot and Mult array size mismatch");
        }
        for (let knotIndex = knots.getLower(); knotIndex < knots.getUpper(); knotIndex++) {
            if (
                knots.getValue(knotIndex + 1) - knots.getValue(knotIndex) <=
                JavaMath.ulp(Math.abs(knots.getValue(knotIndex)))
            ) {
                throw new InvalidBSplineException("BSplineBasis: Knots interval values too close");
            }
        }
    }

    /** Takes the arrays, that start at 1, without validation. */
    public assign(
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        degree: number,
        periodic: boolean,
    ): void {
        this.knots.move(knots);
        this.multiplicities.move(multiplicities);
        this.degree = degree;
        this.periodic = periodic;
        this.update();
    }

    public getDegree(): number {
        return this.degree;
    }

    public isPeriodic(): boolean {
        return this.periodic;
    }

    public getKnots(): RangedArrayOfDoubles {
        return this.knots;
    }

    public getMultiplicities(): RangedArrayOfInts {
        return this.multiplicities;
    }

    public getFlatKnots(): RangedArrayOfDoubles {
        return this.flatKnots;
    }

    public getKnotDistribution(): BSplineKnotDistribution {
        return this.knotDistribution;
    }

    public getContinuity(): ContinuityOrder {
        return this.continuity;
    }

    public getFirstParameter(): number {
        return this.flatKnots.getValue(this.degree + 1);
    }

    public getLastParameter(): number {
        return this.flatKnots.getValue(this.flatKnots.getUpper() - this.degree);
    }

    /** Number of functions, that is the number of poles that a curve with this basis has. */
    public getNumberOfFunctions(): number {
        return BSplineKnotAlgorithms.getNumberOfPoles(this.degree, this.periodic, this.multiplicities);
    }

    /** Index of the knot where the domain starts. */
    public getFirstKnotIndex(): number {
        return this.periodic ? 1 : BSplineKnotAlgorithms.getFirstUKnotIndex(this.degree, this.multiplicities);
    }

    /** Index of the knot where the domain ends. */
    public getLastKnotIndex(): number {
        return this.periodic
            ? this.knots.getLength()
            : BSplineKnotAlgorithms.getLastUKnotIndex(this.degree, this.multiplicities);
    }

    /** Tells if all the functions have a continuous derivative of order n. */
    public hasContinuityOrder(order: number): boolean {
        if (order < 0) {
            throw new IllegalArgumentException("BSplineBasis.hasContinuityOrder");
        }

        switch (this.continuity) {
            case ContinuityOrder.CONTINUITY_CN:
                return true;
            case ContinuityOrder.CONTINUITY_C0:
            case ContinuityOrder.CONTINUITY_G1:
                return order <= 0;
            case ContinuityOrder.CONTINUITY_C1:
            case ContinuityOrder.CONTINUITY_G2:
                return order <= 1;
            case ContinuityOrder.CONTINUITY_C2:
                return order <= 2;
            case ContinuityOrder.CONTINUITY_C3:
                return (
                    order <= 3 ||
                    order <=
                        this.degree -
                            BSplineKnotAlgorithms.getMaximumKnotMultiplicity(
                                this.multiplicities,
                                this.multiplicities.getLower() + 1,
                                this.multiplicities.getUpper() - 1,
                            )
                );
            default:
                return false;
        }
    }

    /** Adds to the parameter the periods that take it inside of the domain; nothing if the functions are not periodic. */
    public normalizeParameter(parameter: number): number {
        if (!this.periodic) {
            return parameter;
        }

        const firstParameter = this.getFirstParameter();
        const lastParameter = this.getLastParameter();

        // If the parameter is already within the valid range, no adjustment is needed.
        // Note: Strictly speaking, the parameter should be within [first, last), since for
        // periodic curves first and last parameters represent the same point.
        // However, we allow the case parameter == last to be valid as well just because
        // there is already a lot of code that relies on this particular behavior.
        if (parameter >= firstParameter && parameter <= lastParameter) {
            return parameter;
        }

        const period = lastParameter - firstParameter;

        // Shift by the exact number of full periods in one step - O(1) regardless of distance.
        const numberOfPeriods = Math.floor((parameter - firstParameter) / period);
        if (numberOfPeriods !== 0.0) {
            parameter -= numberOfPeriods * period;
        }

        // One-step correction for floating-point residual overshoot after the bulk shift.
        if (parameter > lastParameter) {
            const shiftedParameter = parameter - period;
            parameter =
                shiftedParameter === parameter
                    ? JavaMath.nextAfter(shiftedParameter, firstParameter)
                    : shiftedParameter;
        } else if (parameter < firstParameter) {
            const shiftedParameter = parameter + period;
            parameter =
                shiftedParameter === parameter ? JavaMath.nextAfter(shiftedParameter, lastParameter) : shiftedParameter;
        }
        return parameter;
    }

    /**
     * Finds the knots around a parameter, that is already inside of the domain: knots(first) <= u <= knots(last). They are the
     * same one when u is that knot, within the tolerance. Outside of the knots, first is 0 or last is their number plus 1.
     * @param withRepetition the indices are the ones of the flat knots
     */
    public locate(
        parameter: number,
        tolerance: number,
        firstIndex: Int32Array,
        lastIndex: Int32Array,
        withRepetition: boolean,
    ): void {
        const locatedKnots = withRepetition ? this.flatKnots : this.knots;
        const firstValue = locatedKnots.getValue(1);
        const lastValue = locatedKnots.getValue(locatedKnots.getLength());
        const positiveTolerance = Math.abs(tolerance);

        if (Math.abs(parameter - firstValue) <= positiveTolerance) {
            firstIndex[0] = lastIndex[0] = 1;
        } else if (Math.abs(parameter - lastValue) <= positiveTolerance) {
            firstIndex[0] = lastIndex[0] = locatedKnots.getLength();
        } else if (parameter < firstValue) {
            lastIndex[0] = 1;
            firstIndex[0] = 0;
        } else if (parameter > lastValue) {
            firstIndex[0] = locatedKnots.getLength();
            lastIndex[0] = firstIndex[0]! + 1;
        } else {
            firstIndex[0] = 1;
            firstIndex[0] = BSplineKnotAlgorithms.findPosition(locatedKnots, parameter, firstIndex[0]!);
            firstIndex[0] = Math.max(Math.min(firstIndex[0]!, locatedKnots.getUpper()), locatedKnots.getLower());
            while (
                firstIndex[0]! + 1 <= locatedKnots.getUpper() &&
                Math.abs(locatedKnots.getValue(firstIndex[0]! + 1) - parameter) <= positiveTolerance
            ) {
                firstIndex[0]!++;
            }
            lastIndex[0] =
                Math.abs(locatedKnots.getValue(firstIndex[0]!) - parameter) <= positiveTolerance
                    ? firstIndex[0]!
                    : firstIndex[0]! + 1;
        }
    }

    /**
     * Changes the value of a knot, that has to stay between its neighbours; otherwise throws InvalidBSplineException.
     * @return false if it had that value already
     */
    public setKnot(index: number, value: number): boolean {
        const numberOfKnots = this.knots.getLength();
        if (index < 1 || index > numberOfKnots) {
            throw new IndexOutOfBoundsException("BSplineBasis.setKnot: Index and #knots mismatch");
        }
        const epsilon = Math.abs(JavaMath.ulp(value));
        if (
            (index > 1 && value <= this.knots.getValue(index - 1) + epsilon) ||
            (index < numberOfKnots && value >= this.knots.getValue(index + 1) - epsilon)
        ) {
            throw new InvalidBSplineException("BSplineBasis.setKnot: K out of range");
        }
        if (value === this.knots.getValue(index)) {
            return false;
        }
        this.knots.setValue(index, value);
        this.update();
        return true;
    }

    /** Changes the values of all the knots. Throws InvalidBSplineException if they are too close. */
    public setKnots(value: RangedArrayOfDoubles): void {
        BSplineBasis.validate(value, this.multiplicities, this.degree);
        this.knots.copyValues(value);
        this.update();
    }

    /** Changes the values of the knots that are in the range of the array. Throws InvalidBSplineException if they do not increase. */
    public setKnotRange(value: RangedArrayOfDoubles): void {
        const lower = value.getLower();
        const upper = value.getUpper();
        if (lower < 1 || lower > this.knots.getLength() || upper < 1 || upper > this.knots.getLength()) {
            throw new IndexOutOfBoundsException("BSplineBasis.setKnotRange: invalid array dimension");
        }
        if (lower > 1 && value.getValue(lower) - this.knots.getValue(lower - 1) <= Double.MIN_NORMAL) {
            throw new InvalidBSplineException("BSplineBasis.setKnotRange: invalid knot value");
        }
        if (
            upper < this.knots.getLength() &&
            this.knots.getValue(upper + 1) - value.getValue(upper) <= Double.MIN_NORMAL
        ) {
            throw new InvalidBSplineException("BSplineBasis.setKnotRange: invalid knot value");
        }
        for (let knotIndex = lower + 1; knotIndex <= upper; knotIndex++) {
            if (value.getValue(knotIndex) - value.getValue(knotIndex - 1) <= Double.MIN_NORMAL) {
                throw new InvalidBSplineException("BSplineBasis.setKnotRange: invalid knot value");
            }
        }
        for (let knotIndex = lower; knotIndex <= upper; knotIndex++) {
            this.knots.setValue(knotIndex, value.getValue(knotIndex));
        }
        this.update();
    }

    /** Throws IndexOutOfBoundsException if one of the indices is not between getFirstKnotIndex and getLastKnotIndex. */
    public checkKnotIndices(firstIndex: number, lastIndex: number): void {
        const lower = this.getFirstKnotIndex();
        const upper = this.getLastKnotIndex();
        if (firstIndex < lower || firstIndex > upper || lastIndex < lower || lastIndex > upper) {
            throw new IndexOutOfBoundsException("BSplineBasis: index of knot out of the domain");
        }
    }

    /** Adds a value to all the knots. */
    public translate(delta: number): void {
        for (let knotIndex = this.knots.getLower(); knotIndex <= this.knots.getUpper(); knotIndex++) {
            this.knots.setValue(knotIndex, this.knots.getValue(knotIndex) + delta);
        }
        this.update();
    }

    /** The function Ni takes the values of the last one minus i, from the end to the start of the domain. */
    public reverse(): void {
        BSplineKnotAlgorithms.reverse(this.knots);
        BSplineKnotAlgorithms.reverse(this.multiplicities);
        this.update();
    }

    /** Makes the functions periodic; the period is the domain. The number of functions can change. */
    public makePeriodic(): void {
        const firstKnotIndex = this.getFirstKnotIndex();
        const lastKnotIndex = this.getLastKnotIndex();
        const numberOfKnots = lastKnotIndex - firstKnotIndex + 1;

        const newKnots = new RangedArrayOfDoubles(1, numberOfKnots);
        const newMultiplicities = new RangedArrayOfInts(1, numberOfKnots);
        for (let knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
            newKnots.setValue(knotIndex - firstKnotIndex + 1, this.knots.getValue(knotIndex));
            newMultiplicities.setValue(knotIndex - firstKnotIndex + 1, this.multiplicities.getValue(knotIndex));
        }
        const endMultiplicity = Math.min(
            this.degree,
            Math.max(newMultiplicities.getValue(1), newMultiplicities.getValue(numberOfKnots)),
        );
        newMultiplicities.setValue(1, endMultiplicity);
        newMultiplicities.setValue(numberOfKnots, endMultiplicity);
        if (BSplineKnotAlgorithms.getNumberOfPoles(this.degree, true, newMultiplicities) === 0) {
            throw new InvalidBSplineException("BSplineBasis.makePeriodic: too few knots for the degree");
        }
        this.assign(newKnots, newMultiplicities, this.degree, true);
    }

    /**
     * Makes a periodic basis start at another one of its knots.
     * @return index of the function that is now the first one
     */
    public moveOrigin(knotIndex: number): number {
        if (!this.periodic) {
            throw new NoSuchElementException("BSplineBasis.moveOrigin: it is not periodic");
        }

        const firstKnotIndex = this.getFirstKnotIndex();
        const lastKnotIndex = this.getLastKnotIndex();
        if (knotIndex < firstKnotIndex || knotIndex > lastKnotIndex) {
            throw new IndexOutOfBoundsException("BSplineBasis.moveOrigin: Index out of range");
        }

        const newKnots = new RangedArrayOfDoubles(1, this.knots.getLength());
        const newMultiplicities = new RangedArrayOfInts(1, this.knots.getLength());
        const period = this.knots.getValue(lastKnotIndex) - this.knots.getValue(firstKnotIndex);
        let newKnotIndex = 1;
        for (let oldKnotIndex = knotIndex; oldKnotIndex <= lastKnotIndex; oldKnotIndex++) {
            newKnots.setValue(newKnotIndex, this.knots.getValue(oldKnotIndex));
            newMultiplicities.setValue(newKnotIndex, this.multiplicities.getValue(oldKnotIndex));
            newKnotIndex++;
        }
        let functionIndex = 1;
        for (let oldKnotIndex = firstKnotIndex + 1; oldKnotIndex <= knotIndex; oldKnotIndex++) {
            newKnots.setValue(newKnotIndex, this.knots.getValue(oldKnotIndex) + period);
            newMultiplicities.setValue(newKnotIndex, this.multiplicities.getValue(oldKnotIndex));
            functionIndex += this.multiplicities.getValue(oldKnotIndex);
            newKnotIndex++;
        }
        this.assign(newKnots, newMultiplicities, this.degree, this.periodic);
        return functionIndex;
    }
}
