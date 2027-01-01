import { IllegalArgumentException } from "../../../../../../java/lang/IllegalArgumentException.js";
import { IndexOutOfBoundsException } from "../../../../../../java/lang/IndexOutOfBoundsException.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import { NoSuchElementException } from "../../../../../../java/util/NoSuchElementException.js";
import type { RangedArray } from "../../../../common/dataStructures/RangedArray.js";
import { RangedArrayOfDoubles } from "../../../../common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "../../../../common/dataStructures/RangedArrayOfInts.js";
import type { Matrix4x4d } from "../../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { BSplineCurveAlgorithms } from "../../../../mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.js";
import type { BSplineKnotDistribution } from "../../../../mathCore/numericalAnalysis/bspline/BSplineKnotDistribution.js";
import type { ContinuityOrder } from "../../../../mathCore/numerics/ContinuityOrder.js";
import { Calligraphic3DBuffer } from "../../../../media/calligraphic/Calligraphic3DBuffer.js";
import type { Geometry } from "../../Geometry.js";
import type { GeometryBounds } from "../../element/GeometryBounds.js";
import { Curve } from "../Curve.js";
import type { AlternateCurveEvaluation } from "./AlternateCurveEvaluation.js";
import type { BoundedCurve } from "./BoundedCurve.js";
import { CurveSampler } from "./CurveSampler.js";
import { DifferentiableCurve } from "./DifferentiableCurve.js";
import { NurbsTolerances } from "./NurbsTolerances.js";
import { _NurbsCurveData } from "./_NurbsCurveData.js";
import { _NurbsCurveEvaluation } from "./_NurbsCurveEvaluation.js";
import { _NurbsCurveModification } from "./_NurbsCurveModification.js";

/**
 * Definition of the B_spline curve.
 * A B-spline curve can be
 * Uniform  or non-uniform
 * Rational or non-rational
 * Periodic or non-periodic
 *
 * a b-spline curve is defined by :
 * its degree; the degree for a
 * NurbsCurve is limited to a value (25)
 * which is defined and controlled by the system.
 * This value is returned by the function getMaximumDegree;
 * - its periodic or non-periodic nature;
 * - a table of poles (also called control points), with
 * their associated weights if the BSpline curve is
 * rational. The poles of the curve are "control
 * points" used to deform the curve. If the curve is
 * non-periodic, the first pole is the start point of
 * the curve, and the last pole is the end point of
 * the curve. The segment which joins the first pole
 * to the second pole is the tangent to the curve at
 * its start point, and the segment which joins the
 * last pole to the second-from-last pole is the
 * tangent to the curve at its end point. If the curve
 * is periodic, these geometric properties are not
 * verified. It is more difficult to give a geometric
 * signification to the weights but are useful for
 * providing exact representations of the arcs of a
 * circle or ellipse. Moreover, if the weights of all the
 * poles are equal, the curve has a polynomial
 * equation; it is therefore a non-rational curve.
 * - a table of knots with their multiplicities. For a
 * NurbsCurve, the table of knots is an
 * increasing sequence of reals without repetition;
 * the multiplicities define the repetition of the knots.
 * A BSpline curve is a piecewise polynomial or
 * rational curve. The knots are the parameters of
 * junction points between two pieces. The
 * multiplicity Mult(i) of the knot getKnot(i) of
 * the BSpline curve is related to the degree of
 * continuity of the curve at the knot getKnot(i),
 * which is equal to Degree - Mult(i)
 * where Degree is the degree of the BSpline curve.
 * If the knots are regularly spaced (i.e. the difference
 * between two consecutive knots is a constant), three
 * specific and frequently used cases of knot
 * distribution can be identified:
 * - "uniform" if all multiplicities are equal to 1,
 * - "quasi-uniform" if all multiplicities are equal to 1,
 * except the first and the last knot which have a
 * multiplicity of Degree + 1, where Degree is
 * the degree of the BSpline curve,
 * - "Piecewise Bezier" if all multiplicities are equal to
 * Degree except the first and last knot which
 * have a multiplicity of Degree + 1, where
 * Degree is the degree of the BSpline curve. A
 * curve of this type is a concatenation of arcs of Bezier curves.
 * If the BSpline curve is not periodic:
 * - the bounds of the Poles and Weights tables are 1
 * and getNumberOfPoles, where getNumberOfPoles is the number
 * of poles of the BSpline curve,
 * - the bounds of the Knots and Multiplicities tables
 * are 1 and getNumberOfKnots, where getNumberOfKnots is the
 * number of knots of the BSpline curve.
 * If the BSpline curve is periodic, and if there are k
 * periodic knots and p periodic poles, the period is:
 * period = getKnot(k + 1) - getKnot(1)
 * and the poles and knots tables can be considered
 * as infinite tables, verifying:
 * - getKnot(i+k) = getKnot(i) + period
 * - getPole(i+p) = getPole(i)
 * Note: data structures of a periodic BSpline curve
 * are more complex than those of a non-periodic one.
 * Warning
 * In this class, weight value is considered to be zero if
 * the weight is less than or equal to NurbsTolerances.RESOLUTION.
 *
 * References:
 * - [BOHM1984] Bohm, W., Farin, G., Kahmann, J. "A survey of curve and surface
 *   methods in CAGD". Computer Aided Geometric Design 1(1), 1984, pp. 1-60.
 * - [BOEH1988] Boehm, W. "On de Boor-like algorithms and blossoming". Computer
 *   Aided Geometric Design 5(1), 1988, pp. 71-79.
 * - [GOLD1990] Goldman, R. "Blossoming and knot insertion algorithms for B-spline
 *   curves". Computer Aided Geometric Design 7(1-4), 1990, pp. 69-81.
 * - [GIAUnd] Giaume, H. "Modelisation des surfaces en CAO". Peugeot SA, no date.
 * - [FARInd] Farin, G. "Curves and Surfaces for Computer Aided Geometric Design: A
 *   Practical Guide". Academic Press (the original comment gives no edition).
 */
export class NurbsCurve extends Curve implements BoundedCurve {
    /** Largest angle that the tangent turns between two exported points, in radians: 10 degrees */
    public static readonly EXPORT_ANGULAR_DEFLECTION = 0.17453292519943295;
    /** Largest distance from the curve to the exported segments, as a fraction of the diagonal of its box */
    public static readonly EXPORT_RELATIVE_DEFLECTION = 0.002;

    private data: _NurbsCurveData;
    private alternateEvaluationRef: AlternateCurveEvaluation | null = null; // not owned
    private resolution = 0.0; // see _NurbsCurveEvaluation.computeResolution
    private resolutionKnown = false;

    /**
     * Creates a non-rational B_spline curve on the
     * basis <knots, multiplicities> of degree <degree>.
     */
    public constructor(
        poles: RangedArray<Vector3Dd>,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        degree: number,
        periodic?: boolean,
    );

    /**
     * Creates a rational B_spline curve on the basis
     * <knots, multiplicities> of degree <degree>.
     * Raises ConstructionError subject to the following conditions
     * 0 < degree <= getMaximumDegree.
     *
     * weights.getLength() == poles.getLength()
     *
     * knots.getLength() == multiplicities.getLength() >= 2
     *
     * knots(i) < knots(i+1) (knots are increasing)
     *
     * 1 <= multiplicities(i) <= degree
     *
     * On a non periodic curve the first and last multiplicities
     * may be degree+1 (this is even recommended if you want the
     * curve to start and finish on the first and last pole).
     *
     * On a periodic curve the first and the last multicities
     * must be the same.
     *
     * on non-periodic curves
     *
     * poles.getLength() == Sum(multiplicities(i)) - degree - 1 >= 2
     *
     * on periodic curves
     *
     * poles.getLength() == Sum(multiplicities(i)) except the first or last
     */
    public constructor(
        poles: RangedArray<Vector3Dd>,
        weights: RangedArrayOfDoubles,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        degree: number,
        periodic?: boolean,
        checkRational?: boolean,
    );

    /** With data that are already valid. */
    public constructor(data: _NurbsCurveData);

    /** Without validation; for copy(). */
    public constructor(other: NurbsCurve);
    public constructor(...args: unknown[]) {
        super();
        if (args[2] instanceof RangedArrayOfInts) {
            const [poles, knots, multiplicities, degree, periodic = false] = args as [
                poles: RangedArray<Vector3Dd>,
                knots: RangedArrayOfDoubles,
                multiplicities: RangedArrayOfInts,
                degree: number,
                periodic?: boolean,
            ];
            this.data = new _NurbsCurveData(poles, knots, multiplicities, degree, periodic);
        } else if (args[2] instanceof RangedArrayOfDoubles) {
            const [poles, weights, knots, multiplicities, degree, periodic = false, checkRational = true] = args as [
                poles: RangedArray<Vector3Dd>,
                weights: RangedArrayOfDoubles,
                knots: RangedArrayOfDoubles,
                multiplicities: RangedArrayOfInts,
                degree: number,
                periodic?: boolean,
                checkRational?: boolean,
            ];
            this.data = new _NurbsCurveData(poles, weights, knots, multiplicities, degree, periodic, checkRational);
        } else if (args[0] instanceof _NurbsCurveData) {
            const [data] = args as [data: _NurbsCurveData];
            this.data = data;
        } else {
            const [other] = args as [other: NurbsCurve];
            this.data = new _NurbsCurveData(other.data);
            this.alternateEvaluationRef = other.alternateEvaluationRef;
        }
    }

    /** Returns true if an evaluation representation is attached. */
    public hasAlternateEvaluation(): boolean {
        return this.alternateEvaluationRef !== null;
    }

    /** Returns the current evaluation representation descriptor (may be null). */
    public getAlternateEvaluation(): AlternateCurveEvaluation | null {
        return this.alternateEvaluationRef;
    }

    /**
     * Sets a new evaluation representation.
     * Validates descriptor data and ensures no circular references.
     */
    public setAlternateEvaluation(value: AlternateCurveEvaluation | null): void {
        if (value !== null) {
            value.validate(this);
        }
        this.alternateEvaluationRef = value;
    }

    /** Removes the evaluation representation. */
    public clearAlternateEvaluation(): void {
        this.alternateEvaluationRef = null;
    }

    /**
     * Increases the degree of this BSpline curve to
     * degree. As a result, the poles, weights and
     * multiplicities tables are modified; the knots table is
     * not changed. Nothing is done if degree is equal to the
     * current degree.
     * Exceptions
     * InvalidBSplineException if degree is less than the
     * current degree, or greater than
     * NurbsCurve.getMaximumDegree().
     */
    public increaseDegree(degree: number): void {
        if (_NurbsCurveModification.increaseDegree(this.data, degree)) {
            this.dataChanged();
        }
    }

    /**
     * Increases the multiplicity of the knot <index> to
     * <M>.
     *
     * If <M> is lower or equal to the current multiplicity
     * nothing is done. If <M> is higher than the degree,
     * the degree is used.
     * Throws IndexOutOfBoundsException if <index> is not in
     * [getFirstUKnotIndex, getLastUKnotIndex]
     */
    public increaseMultiplicity(index: number, multiplicity: number): void;

    /**
     * Increases the multiplicities of the knots in
     * [I1,I2] to <M>.
     *
     * For each knot if <M> is lower or equal to the
     * current multiplicity nothing is done. If <M> is
     * higher than the degree the degree is used.
     * Throws IndexOutOfBoundsException if <I1,I2> are not in
     * [getFirstUKnotIndex, getLastUKnotIndex]
     */
    public increaseMultiplicity(firstKnotIndex: number, lastKnotIndex: number, multiplicity: number): void;
    public increaseMultiplicity(...args: unknown[]): void {
        if (args.length === 2) {
            this.increaseMultiplicityOfKnot(...(args as [index: number, multiplicity: number]));
            return;
        }
        this.increaseMultiplicityOfKnots(
            ...(args as [firstKnotIndex: number, lastKnotIndex: number, multiplicity: number]),
        );
    }

    private increaseMultiplicityOfKnot(index: number, multiplicity: number): void {
        this.increaseMultiplicity(index, index, multiplicity);
    }

    private increaseMultiplicityOfKnots(firstKnotIndex: number, lastKnotIndex: number, multiplicity: number): void {
        this.data.getBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
        const knots = new RangedArrayOfDoubles(firstKnotIndex, lastKnotIndex);
        const missingMultiplicities = new RangedArrayOfInts(firstKnotIndex, lastKnotIndex);
        for (let knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
            knots.setValue(knotIndex, this.getKnots().getValue(knotIndex));
            missingMultiplicities.setValue(knotIndex, multiplicity - this.getMultiplicities().getValue(knotIndex));
        }
        this.insertKnots(knots, missingMultiplicities, JavaMath.ulp(1), true);
    }

    /**
     * Increment the multiplicities of the knots in
     * [I1,I2] by <M>.
     *
     * If <M> is not positive nothing is done.
     *
     * For each knot the resulting multiplicity is
     * limited to the Degree.
     * Throws IndexOutOfBoundsException if <I1,I2> are not in
     * [getFirstUKnotIndex, getLastUKnotIndex]
     */
    public incrementMultiplicity(firstKnotIndex: number, lastKnotIndex: number, step: number): void {
        this.data.getBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
        const knots = new RangedArrayOfDoubles(firstKnotIndex, lastKnotIndex);
        for (let knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
            knots.setValue(knotIndex, this.getKnots().getValue(knotIndex));
        }
        this.insertKnots(knots, RangedArrayOfInts.filled(firstKnotIndex, lastKnotIndex, step), JavaMath.ulp(1), true);
    }

    /**
     * Inserts a knot value in the sequence of knots.
     * If <U> is an existing knot the multiplicity is
     * increased by <M>.
     *
     * If U is not on the parameter range nothing is
     * done.
     *
     * If the multiplicity is negative or null nothing
     * is done. The new multiplicity is limited to the
     * degree.
     *
     * The tolerance criterion for knots equality is
     * the max of Epsilon(U) and parametricTolerance.
     */
    public insertKnot(parameter: number, multiplicity = 1, parametricTolerance = 0.0, addMultiplicities = true): void {
        this.insertKnots(
            RangedArrayOfDoubles.filled(1, 1, parameter),
            RangedArrayOfInts.filled(1, 1, multiplicity),
            parametricTolerance,
            addMultiplicities,
        );
    }

    /**
     * Inserts a set of knots values in the sequence of
     * knots.
     *
     * For each U = knots(i), M = multiplicities(i)
     *
     * If <U> is an existing knot the multiplicity is
     * increased by <M> if <add> is True, increased to
     * <M> if <add> is False.
     *
     * If U is not on the parameter range nothing is
     * done.
     *
     * If the multiplicity is negative or null nothing
     * is done. The new multiplicity is limited to the
     * degree.
     *
     * The tolerance criterion for knots equality is
     * the max of epsilon(U) and parametricTolerance.
     */
    public insertKnots(
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        parametricTolerance = 0.0,
        addMultiplicities = false,
    ): void {
        if (
            _NurbsCurveModification.insertKnots(
                this.data,
                knots,
                multiplicities,
                parametricTolerance,
                addMultiplicities,
            )
        ) {
            this.dataChanged();
        }
    }

    /**
     * Reduces the multiplicity of the knot of index index
     * to M. If M is equal to 0, the knot is removed.
     * With a modification of this type, the array of poles is also modified.
     * Two different algorithms are systematically used to
     * compute the new poles of the curve. If, for each
     * pole, the distance between the pole calculated
     * using the first algorithm and the same pole
     * calculated using the second algorithm, is less than
     * tolerance, this ensures that the curve is not
     * modified by more than tolerance. Under these
     * conditions, true is returned; otherwise, false is returned.
     * A low tolerance is used to prevent modification of
     * the curve. A high tolerance is used to "smooth" the curve.
     * Exceptions
     * IndexOutOfBoundsException if index is outside the bounds of the
     * knots table.
     * pole insertion and pole removing
     * this operation is limited to the Uniform or QuasiUniform
     * BSplineCurve. The knot values are modified. If the BSpline is
     * NonUniform or Piecewise Bezier an exception Construction error
     * is raised.
     */
    public removeKnot(index: number, multiplicity: number, tolerance: number): boolean {
        const changed: boolean[] = new Array<boolean>(1);
        const possible = _NurbsCurveModification.removeKnot(this.data, index, multiplicity, tolerance, changed);
        if (changed[0]!) {
            this.dataChanged();
        }
        return possible;
    }

    /**
     * Changes the direction of parametrization of <me>. The Knot
     * sequence is modified, the getFirstParameter and the
     * getLastParameter are not modified. The StartPoint of the
     * initial curve becomes the getEndPoint of the reversed curve
     * and the getEndPoint of the initial curve becomes the StartPoint
     * of the reversed curve.
     */
    public reverse(): void {
        this.dataChanged();
        _NurbsCurveModification.reverse(this.data);
    }

    /**
     * Returns the parameter on the reversed curve for
     * the point of parameter U on <me>.
     *
     * returns UFirst + ULast - U
     */
    public getReversedParameter(parameter: number): number {
        return this.getFirstParameter() + this.getLastParameter() - parameter;
    }

    /**
     * Modifies this BSpline curve by segmenting it between
     * U1 and U2. Either of these values can be outside the
     * bounds of the curve, but U2 must be greater than U1.
     * All data structure tables of this BSpline curve are
     * modified, but the knots located between U1 and U2
     * are retained. The degree of the curve is not modified.
     *
     * Parameter tolerance defines the possible proximity of the segment
     * boundaries and B-spline knots to treat them as equal.
     * With zero tolerance, knots within machine precision can still merge.
     *
     * Warnings :
     * Even if <me> is not closed it can become closed after the
     * segmentation for example if U1 or U2 are out of the bounds
     * of the curve <me> or if the curve makes loop.
     * After the segmentation the length of a curve can be null.
     * raises if U2 < U1.
     * InvalidNurbsSegmentException if U2 - U1 exceeds the period for periodic curves.
     * i.e. ((U2 - U1) - period) > NurbsTolerances.PARAMETRIC_CONFUSION.
     */
    public segment(
        firstParameter: number,
        lastParameter: number,
        tolerance = NurbsTolerances.PARAMETRIC_CONFUSION,
    ): void {
        this.dataChanged();
        _NurbsCurveModification.segment(this.data, firstParameter, lastParameter, tolerance);
    }

    /**
     * Modifies this BSpline curve by assigning the value K
     * to the knot of index index in the knots table. This is a
     * relatively local modification because K must be such that:
     * getKnots(index - 1) < K < getKnots(index + 1)
     * The second syntax allows you also to increase the
     * multiplicity of the knot to M (but it is not possible to
     * decrease the multiplicity of the knot with this function).
     * InvalidBSplineException if:
     * - K is not such that:
     * getKnots(index - 1) < K < getKnots(index + 1)
     * - M is greater than the degree of this BSpline curve
     * or lower than the previous multiplicity of knot of
     * index index in the knots table.
     * IndexOutOfBoundsException if index is outside the bounds of the knots table.
     */
    public setKnot(index: number, knot: number): void;

    /**
     * Changes the knot of range index with its multiplicity.
     * You can increase the multiplicity of a knot but it is
     * not allowed to decrease the multiplicity of an existing knot.
     *
     * Raised if K >= getKnots(index+1) or K <= getKnots(index-1).
     * Raised if M is greater than Degree or lower than the previous
     * multiplicity of knot of range index.
     * Raised if index < 1 || index > getNumberOfKnots
     */
    public setKnot(index: number, knot: number, multiplicity: number): void;
    public setKnot(...args: unknown[]): void {
        if (args.length === 2) {
            this.setKnotValue(...(args as [index: number, knot: number]));
            return;
        }
        this.setKnotValueAndMultiplicity(...(args as [index: number, knot: number, multiplicity: number]));
    }

    private setKnotValue(index: number, knot: number): void {
        if (this.data.getBasis().setKnot(index, knot)) {
            this.dataChanged();
        }
    }

    private setKnotValueAndMultiplicity(index: number, knot: number, multiplicity: number): void {
        this.increaseMultiplicity(index, multiplicity);
        this.setKnot(index, knot);
    }

    /**
     * Modifies this BSpline curve by assigning the array
     * K to its knots table. The multiplicity of the knots is not modified.
     * Exceptions
     * InvalidBSplineException if the values in the
     * array K are not in ascending order.
     * IndexOutOfBoundsException if the bounds of the array
     * K are not respectively 1 and the number of knots of this BSpline curve.
     */
    public setKnots(value: RangedArrayOfDoubles): void {
        this.data.getBasis().setKnots(value);
        this.dataChanged();
    }

    /**
     * returns the parameter normalized within
     * the period if the curve is periodic : otherwise
     * does not do anything
     */
    public normalizeParameter(parameter: number): number {
        parameter = this.data.getBasis().normalizeParameter(parameter);
        return parameter;
    }

    /**
     * Changes this BSpline curve into a periodic curve.
     * To become periodic, the curve must first be closed.
     * Next, the knot sequence must be periodic. For this,
     * getFirstUKnotIndex and getLastUKnotIndex are used
     * to compute I1 and I2, the indexes in the knots
     * array of the knots corresponding to the first and
     * last parameters of this BSpline curve.
     * The period is therefore: getKnots(I2) - getKnots(I1).
     * Consequently, the knots and poles tables are modified.
     * Exceptions
     * InvalidBSplineException if this BSpline curve is not closed.
     */
    public setPeriodic(): void {
        this.dataChanged();
        _NurbsCurveModification.setPeriodic(this.data);
    }

    /**
     * Assigns the knot of index value in the knots table as
     * the origin of this periodic BSpline curve. As a
     * consequence, the knots and poles tables are modified.
     * Exceptions
     * NoSuchElementException if this curve is not periodic.
     * IndexOutOfBoundsException if value is outside the bounds of the knots table.
     */
    public setOrigin(value: number): void;

    /**
     * Set the origin of a periodic curve at Knot U. If U
     * is not a knot of the BSpline a new knot is
     * inserted. KnotVector and poles are modified.
     * Raised if the curve is not periodic
     */
    public setOrigin(parameter: number, tolerance: number): void;
    public setOrigin(...args: unknown[]): void {
        if (args.length === 1) {
            this.setOriginOfKnot(...(args as [value: number]));
            return;
        }
        this.setOriginOfParameter(...(args as [parameter: number, tolerance: number]));
    }

    private setOriginOfKnot(value: number): void {
        _NurbsCurveModification.setOrigin(this.data, value);
        this.dataChanged();
    }

    private setOriginOfParameter(parameter: number, tolerance: number): void {
        if (_NurbsCurveModification.setOrigin(this.data, parameter, tolerance)) {
            this.dataChanged();
        }
    }

    /**
     * Changes this BSpline curve into a non-periodic
     * curve. If this curve is already non-periodic, it is not modified.
     * Note: the poles and knots tables are modified.
     * Warning
     * If this curve is periodic, as the multiplicity of the first
     * and last knots is not modified, and is not equal to
     * Degree + 1, where Degree is the degree of
     * this BSpline curve, the start and end points of the
     * curve are not its first and last poles.
     */
    public setNotPeriodic(): void {
        if (_NurbsCurveModification.setNotPeriodic(this.data)) {
            this.dataChanged();
        }
    }

    /**
     * Modifies this BSpline curve by assigning P to the pole
     * of index index in the poles table.
     * Exceptions
     * IndexOutOfBoundsException if index is outside the
     * bounds of the poles table.
     * InvalidBSplineException if Weight is negative or null.
     */
    public setPole(index: number, point: Vector3Dd): void;

    /**
     * Modifies this BSpline curve by assigning P to the pole
     * of index index in the poles table.
     * This syntax also allows you to modify the
     * weight of the modified pole, which becomes weight.
     * In this case, if this BSpline curve is non-rational, it
     * can become rational and vice versa.
     * Exceptions
     * IndexOutOfBoundsException if index is outside the
     * bounds of the poles table.
     * InvalidBSplineException if weight is negative or null.
     */
    public setPole(index: number, point: Vector3Dd, weight: number): void;
    public setPole(...args: unknown[]): void {
        if (args.length === 2) {
            this.setPolePoint(...(args as [index: number, point: Vector3Dd]));
            return;
        }
        this.setPolePointAndWeight(...(args as [index: number, point: Vector3Dd, weight: number]));
    }

    private setPolePoint(index: number, point: Vector3Dd): void {
        this.data.setPole(index, point);
        this.dataChanged();
    }

    private setPolePointAndWeight(index: number, point: Vector3Dd, weight: number): void {
        this.setPole(index, point);
        this.setWeight(index, weight);
    }

    /**
     * Changes the weight for the pole of range index.
     * If the curve was non rational it can become rational.
     * If the curve was rational it can become non rational.
     *
     * Raised if index < 1 || index > getNumberOfPoles
     * Raised if weight <= 0.0
     */
    public setWeight(index: number, weight: number): void {
        this.data.setWeight(index, weight);
        this.dataChanged();
    }

    /**
     * Moves the point of parameter U of this BSpline curve
     * to P. firstPole and lastPole are the indexes in the table
     * of poles of this BSpline curve of the first and last
     * poles designated to be moved.
     * firstModifiedPole and lastModifiedPole are the
     * indexes of the first and last poles which are effectively modified.
     * In the event of incompatibility between firstPole, lastPole and the value U:
     * - no change is made to this BSpline curve, and
     * - the firstModifiedPole and lastModifiedPole are returned null.
     * Exceptions
     * IndexOutOfBoundsException if:
     * - firstPole is greater than or equal to lastPole, or
     * - firstPole or lastPole is less than 1 or greater than the
     * number of poles of this BSpline curve.
     */
    public movePoint(
        parameter: number,
        point: Vector3Dd,
        firstPole: number,
        lastPole: number,
        firstModifiedPole: Int32Array,
        lastModifiedPole: Int32Array,
    ): void {
        const displacement = point.subtract(this.evaluatePoint(parameter));
        if (
            _NurbsCurveModification.movePoint(
                this.data,
                parameter,
                displacement,
                firstPole,
                lastPole,
                firstModifiedPole,
                lastModifiedPole,
            )
        ) {
            this.dataChanged();
        }
    }

    /**
     * Move a point with parameter U to P.
     * and makes it tangent at U be tangent.
     * startingCondition = -1 means first can move
     * endingCondition   = -1 means last point can move
     * startingCondition = 0 means the first point cannot move
     * endingCondition   = 0 means the last point cannot move
     * startingCondition = 1 means the first point and tangent cannot move
     * endingCondition   = 1 means the last point and tangent cannot move
     * and so forth
     * errorStatus != 0 means that there are not enough degree of freedom
     * with the constrain to deform the curve accordingly
     */
    public movePointAndTangent(
        parameter: number,
        point: Vector3Dd,
        tangent: Vector3Dd,
        tolerance: number,
        startingCondition: number,
        endingCondition: number,
    ): number {
        const errorStatus = new Int32Array(1);
        // for the time being do not deal with periodic curves
        this.setNotPeriodic();
        const current = this.evaluateUpToFirstDerivative(parameter);
        if (
            _NurbsCurveModification.movePointAndTangent(
                this.data,
                parameter,
                point.subtract(current.getPoint()),
                tangent.subtract(current.getFirstDerivative()),
                tolerance,
                startingCondition,
                endingCondition,
                errorStatus,
            )
        ) {
            this.dataChanged();
        }
        return errorStatus[0]!;
    }

    /**
     * Returns the continuity of the curve, the curve is at least C0.
     * Raised if N < 0.
     */
    public hasContinuityOrder(order: number): boolean {
        return this.data.getBasis().hasContinuityOrder(order);
    }

    /**
     * Check G1 continuity at the knots in a closed native parameter interval.
     * Periodic intervals may be translated by any period or cover several periods.
     * At the periodic seam, the first and last span derivatives are compared.
     * @param firstParameter finite interval start
     * @param lastParameter finite interval end, not less than firstParameter
     * @param angularTolerance nonnegative allowed tangent angle in radians
     * @return true for a C1 curve or when all checked one-sided tangents are
     * nonzero and their angles do not exceed angularTolerance; false otherwise
     */
    public isTangentContinuous(firstParameter: number, lastParameter: number, angularTolerance: number): boolean {
        return _NurbsCurveEvaluation.isTangentContinuous(this.data, firstParameter, lastParameter, angularTolerance);
    }

    /**
     * Returns true if the distance between the first point and the
     * last point of the curve is lower or equal to Resolution
     * from the linear algebra package.
     * Warnings :
     * The first and the last point can be different from the first
     * pole and the last pole of the curve.
     */
    public isClosed(): boolean {
        return this.getStartPoint().distanceSquared(this.getEndPoint()) <= NurbsTolerances.COMPUTATIONAL;
    }

    /** Returns True if the curve is periodic. */
    public isPeriodic(): boolean {
        return this.data.getBasis().isPeriodic();
    }

    /**
     * Returns True if the weights are not identical.
     * The tolerance criterion is Epsilon of the class Real.
     */
    public isRational(): boolean {
        return this.data.isRational();
    }

    /**
     * Returns the global continuity of the curve :
     * C0 : only geometric continuity,
     * C1 : continuity of the first derivative all along the Curve,
     * C2 : continuity of the second derivative all along the Curve,
     * C3 : continuity of the third derivative all along the Curve,
     * CN : the order of continuity is infinite.
     * For a B-spline curve of degree d if a knot Ui has a
     * multiplicity p the B-spline curve is only Cd-p continuous
     * at Ui. So the global continuity of the curve can't be greater
     * than Cd-p where p is the maximum multiplicity of the interior
     * Knots. In the interior of a knot span the curve is infinitely
     * continuously differentiable.
     */
    public getContinuity(): ContinuityOrder {
        return this.data.getBasis().getContinuity();
    }

    /**
     * Returns the degree of this BSpline curve.
     * The degree of a NurbsCurve curve cannot
     * be greater than NurbsCurve.getMaximumDegree().
     * Computation of value and derivatives
     */
    public getDegree(): number {
        return this.data.getBasis().getDegree();
    }

    /** Returns the point of parameter U. */
    public evaluatePoint(parameter: number): Vector3Dd {
        const result: Vector3Dd[] = [new Vector3Dd()];
        if (this.alternateEvaluationRef !== null && this.alternateEvaluationRef.tryEvaluatePoint(parameter, result)) {
            return result[0]!;
        }
        return _NurbsCurveEvaluation.evaluatePoint(this.data, parameter);
    }

    /** Raised if the continuity of the curve is not C1. */
    public evaluateUpToFirstDerivative(parameter: number): DifferentiableCurve.ValuesUpToFirstDerivative {
        const result = new DifferentiableCurve.ValuesUpToFirstDerivative();
        if (
            this.alternateEvaluationRef !== null &&
            this.alternateEvaluationRef.tryEvaluateUpToFirstDerivative(parameter, result)
        ) {
            return result;
        }
        return _NurbsCurveEvaluation.evaluateUpToFirstDerivative(this.data, parameter);
    }

    /** Raised if the continuity of the curve is not C2. */
    public evaluateUpToSecondDerivative(parameter: number): DifferentiableCurve.ValuesUpToSecondDerivative {
        const result = new DifferentiableCurve.ValuesUpToSecondDerivative();
        if (
            this.alternateEvaluationRef !== null &&
            this.alternateEvaluationRef.tryEvaluateUpToSecondDerivative(parameter, result)
        ) {
            return result;
        }
        return _NurbsCurveEvaluation.evaluateUpToSecondDerivative(this.data, parameter);
    }

    /** Raised if the continuity of the curve is not C3. */
    public evaluateUpToThirdDerivative(parameter: number): DifferentiableCurve.ValuesUpToThirdDerivative {
        const result = new DifferentiableCurve.ValuesUpToThirdDerivative();
        if (
            this.alternateEvaluationRef !== null &&
            this.alternateEvaluationRef.tryEvaluateUpToThirdDerivative(parameter, result)
        ) {
            return result;
        }
        return _NurbsCurveEvaluation.evaluateUpToThirdDerivative(this.data, parameter);
    }

    /**
     * For the point of parameter U of this BSpline curve,
     * computes the vector corresponding to the Nth derivative.
     * Warning
     * On a point where the continuity of the curve is not the
     * one requested, this function impacts the part defined
     * by the parameter with a value greater than U, i.e. the
     * part of the curve to the "right" of the singularity.
     * Exceptions
     * IllegalArgumentException if N is less than 1.
     *
     * The following functions compute the point of parameter U
     * and the derivatives at this point on the B-spline curve
     * arc defined between the knot firstKnotIndex and the knot lastKnotIndex.
     * U can be out of bounds [Knot (firstKnotIndex), Knot (lastKnotIndex)] but
     * for the computation we only use the definition of the curve
     * between these two knots. This method is useful to compute
     * local derivative, if the order of continuity of the whole
     * curve is not greater enough. Inside the parametric
     * domain Knot (firstKnotIndex), Knot (lastKnotIndex) the evaluations are
     * the same as if we consider the whole definition of the
     * curve. Of course the evaluations are different outside
     * this parametric domain.
     */
    public evaluateDerivative(parameter: number, derivativeOrder: number): Vector3Dd {
        if (derivativeOrder < 1) {
            throw new IllegalArgumentException("The order of the derivative is not positive");
        }
        const result: Vector3Dd[] = [new Vector3Dd()];
        if (
            this.alternateEvaluationRef !== null &&
            this.alternateEvaluationRef.tryEvaluateDerivative(parameter, derivativeOrder, result)
        ) {
            return result[0]!;
        }
        return _NurbsCurveEvaluation.evaluateDerivative(this.data, parameter, derivativeOrder);
    }

    /** Raised if firstKnotIndex = lastKnotIndex. */
    public evaluateLocalPoint(parameter: number, firstKnotIndex: number, lastKnotIndex: number): Vector3Dd {
        return _NurbsCurveEvaluation.evaluateLocalPoint(this.data, parameter, firstKnotIndex, lastKnotIndex);
    }

    /** Raised if firstKnotIndex = lastKnotIndex. */
    public computeLocalPoint(parameter: number, firstKnotIndex: number, lastKnotIndex: number): Vector3Dd {
        return _NurbsCurveEvaluation.evaluateLocalPoint(this.data, parameter, firstKnotIndex, lastKnotIndex);
    }

    /**
     * Raised if the local continuity of the curve is not C1
     * between the knot K1 and the knot K2.
     * Raised if firstKnotIndex = lastKnotIndex.
     */
    public computeLocalUpToFirstDerivative(
        parameter: number,
        firstKnotIndex: number,
        lastKnotIndex: number,
    ): DifferentiableCurve.ValuesUpToFirstDerivative {
        return _NurbsCurveEvaluation.evaluateLocalUpToFirstDerivative(
            this.data,
            parameter,
            firstKnotIndex,
            lastKnotIndex,
        );
    }

    /**
     * Raised if the local continuity of the curve is not C2
     * between the knot K1 and the knot K2.
     * Raised if firstKnotIndex = lastKnotIndex.
     */
    public computeLocalUpToSecondDerivative(
        parameter: number,
        firstKnotIndex: number,
        lastKnotIndex: number,
    ): DifferentiableCurve.ValuesUpToSecondDerivative {
        return _NurbsCurveEvaluation.evaluateLocalUpToSecondDerivative(
            this.data,
            parameter,
            firstKnotIndex,
            lastKnotIndex,
        );
    }

    /**
     * Raised if the local continuity of the curve is not C3
     * between the knot K1 and the knot K2.
     * Raised if firstKnotIndex = lastKnotIndex.
     */
    public computeLocalUpToThirdDerivative(
        parameter: number,
        firstKnotIndex: number,
        lastKnotIndex: number,
    ): DifferentiableCurve.ValuesUpToThirdDerivative {
        return _NurbsCurveEvaluation.evaluateLocalUpToThirdDerivative(
            this.data,
            parameter,
            firstKnotIndex,
            lastKnotIndex,
        );
    }

    /**
     * Raised if the local continuity of the curve is not CN
     * between the knot K1 and the knot K2.
     * Raised if firstKnotIndex = lastKnotIndex.
     * Raised if N < 1.
     */
    public evaluateLocalDerivative(
        parameter: number,
        firstKnotIndex: number,
        lastKnotIndex: number,
        derivativeOrder: number,
    ): Vector3Dd {
        return _NurbsCurveEvaluation.evaluateLocalDerivative(
            this.data,
            parameter,
            firstKnotIndex,
            lastKnotIndex,
            derivativeOrder,
        );
    }

    /**
     * Returns the last point of the curve.
     * Warnings :
     * The last point of the curve is different from the last
     * pole of the curve if the multiplicity of the last knot
     * is lower than Degree.
     */
    public getEndPoint(): Vector3Dd {
        if (this.getMultiplicities().getValue(this.getNumberOfKnots()) === this.getDegree() + 1) {
            return this.getPoles().getValue(this.getNumberOfPoles());
        }
        return this.getValue(this.getLastParameter());
    }

    /**
     * Returns the index in the knot array of the knot
     * corresponding to the first or last parameter of this BSpline curve.
     * For a BSpline curve, the first (or last) parameter
     * (which gives the start (or end) point of the curve) is a
     * knot value. However, if the multiplicity of the first (or
     * last) knot is less than Degree + 1, where
     * Degree is the degree of the curve, it is not the first
     * (or last) knot of the curve.
     */
    public getFirstUKnotIndex(): number {
        return this.data.getBasis().getFirstKnotIndex();
    }

    /**
     * Returns the value of the first parameter of this
     * BSpline curve. This is a knot value.
     * The first parameter is the one of the start point of the BSpline curve.
     */
    public getFirstParameter(): number {
        return this.data.getBasis().getFirstParameter();
    }

    /**
     * Returns the knot of range index. When there is a knot
     * with a multiplicity greater than 1 the knot is not repeated.
     * The method Multiplicity can be used to get the multiplicity
     * of the Knot.
     * Raised if index < 1 or index > getNumberOfKnots
     */
    public getKnot(index: number): number {
        if (index < 1 || index > this.getNumberOfKnots()) {
            throw new IndexOutOfBoundsException("NurbsCurve.getKnot");
        }
        return this.getKnots().getValue(index);
    }

    /**
     * returns the knot values of the B-spline curve;
     * Warning
     * A knot with a multiplicity greater than 1 is not
     * repeated in the knot table. The Multiplicity function
     * can be used to obtain the multiplicity of each knot.
     */
    public getKnots(): RangedArrayOfDoubles {
        return this.data.getBasis().getKnots();
    }

    /**
     * returns the knots of the B-spline curve.
     * Knots with multiplicit greater than 1 are repeated
     */
    public getKnotSequence(): RangedArrayOfDoubles {
        return this.data.getBasis().getFlatKnots();
    }

    /**
     * Returns NonUniform or Uniform or QuasiUniform or PiecewiseBezier.
     * If all the knots differ by a positive constant from the
     * preceding knot the BSpline Curve can be :
     * - Uniform if all the knots are of multiplicity 1,
     * - QuasiUniform if all the knots are of multiplicity 1 except for
     * the first and last knot which are of multiplicity Degree + 1,
     * - PiecewiseBezier if the first and last knots have multiplicity
     * Degree + 1 and if interior knots have multiplicity Degree
     * A piecewise Bezier with only two knots is a BezierCurve.
     * else the curve is non uniform.
     * The tolerance criterion is Epsilon from class Real.
     */
    public getKnotDistribution(): BSplineKnotDistribution {
        return this.data.getBasis().getKnotDistribution();
    }

    /**
     * For a BSpline curve the last parameter (which gives the
     * end point of the curve) is a knot value but if the
     * multiplicity of the last knot index is lower than
     * Degree + 1 it is not the last knot of the curve. This
     * method computes the index of the knot corresponding to
     * the last parameter.
     */
    public getLastUKnotIndex(): number {
        return this.data.getBasis().getLastKnotIndex();
    }

    /**
     * Computes the parametric value of the end point of the curve.
     * It is a knot value.
     */
    public getLastParameter(): number {
        return this.data.getBasis().getLastParameter();
    }

    /**
     * Locates the parametric value U in the sequence of knots.
     * If "withKnotRepetition" is True we consider the knot's
     * representation with repetition of multiple knot value,
     * otherwise we consider the knot's representation with
     * no repetition of multiple knot values.
     * Knots (I1) <= U <= Knots (I2)
     * . if I1 = I2 U is a knot value (the tolerance criterion
     * parametricTolerance is used).
     * . if I1 < 1 => U < Knots (1) - std.abs(parametricTolerance)
     * . if I2 > getNumberOfKnots => U > Knots (getNumberOfKnots) + std.abs(parametricTolerance)
     */
    public locateUParameter(
        parameter: number,
        parametricTolerance: number,
        firstKnotIndex: Int32Array,
        lastKnotIndex: Int32Array,
        withKnotRepetition = false,
    ): void {
        let newParameter = parameter;
        newParameter = this.data.getBasis().normalizeParameter(newParameter);
        this.data
            .getBasis()
            .locate(newParameter, parametricTolerance, firstKnotIndex, lastKnotIndex, withKnotRepetition);
    }

    /**
     * Returns the multiplicity of the knots of range index.
     * Raised if index < 1 or index > getNumberOfKnots
     */
    public getMultiplicity(index: number): number {
        if (index < 1 || index > this.getNumberOfKnots()) {
            throw new IndexOutOfBoundsException("NurbsCurve.getMultiplicity");
        }
        return this.getMultiplicities().getValue(index);
    }

    /** returns the multiplicity of the knots of the curve. */
    public getMultiplicities(): RangedArrayOfInts {
        return this.data.getBasis().getMultiplicities();
    }

    /**
     * Returns the number of knots. This method returns the number of
     * knot without repetition of multiple knots.
     */
    public getNumberOfKnots(): number {
        return this.data.getBasis().getKnots().getLength();
    }

    /** Returns the number of poles */
    public getNumberOfPoles(): number {
        return this.data.getNumberOfPoles();
    }

    /**
     * Returns the pole of range index.
     * Raised if index < 1 or index > getNumberOfPoles.
     */
    public getPole(index: number): Vector3Dd {
        if (index < 1 || index > this.getNumberOfPoles()) {
            throw new IndexOutOfBoundsException("NurbsCurve.getPole");
        }
        return this.getPoles().getValue(index);
    }

    /** Returns the poles of the B-spline curve; */
    public getPoles(): RangedArray<Vector3Dd> {
        return this.data.getPoles();
    }

    /**
     * Returns the start point of the curve.
     * Warnings :
     * This point is different from the first pole of the curve if the
     * multiplicity of the first knot is lower than Degree.
     */
    public getStartPoint(): Vector3Dd {
        if (this.getMultiplicities().getValue(1) === this.getDegree() + 1) {
            return this.getPoles().getValue(1);
        }
        return this.getValue(this.getFirstParameter());
    }

    /**
     * Returns the weight of the pole of range index .
     * Raised if index < 1 or index > getNumberOfPoles.
     */
    public getWeight(index: number): number {
        if (index < 1 || index > this.getNumberOfPoles()) {
            throw new IndexOutOfBoundsException("NurbsCurve.getWeight");
        }
        return this.isRational() ? this.getWeightsArray().getValue(index) : 1;
    }

    /** Returns the weights of the B-spline curve; */
    public getWeights(): RangedArrayOfDoubles | null {
        return this.data.getWeights();
    }

    /**
     * Returns a const reference to the weights array.
     * For rational curves: the internal owning weights array.
     * For non-rational curves: a non-owning view of unit weights from BSplineCurveAlgorithms.
     * The array is always sized to match getNumberOfPoles().
     * @warning Do NOT modify elements through the returned reference.
     */
    public getWeightsArray(): RangedArrayOfDoubles {
        return this.data.getWeightsArray();
    }

    /** Multiplies each pole by an affine matrix, with its translation in the last column. */
    public transform(matrix: Matrix4x4d): void {
        this.dataChanged();
        this.data.transform(matrix);
    }

    /**
     * Returns the value of the maximum degree of the normalized
     * B-spline basis functions in this package.
     */
    public static getMaximumDegree(): number {
        return BSplineCurveAlgorithms.getMaximumDegree();
    }

    /**
     * Computes for this BSpline curve the parametric
     * tolerance uTolerance for a given 3D tolerance tolerance3D.
     * If f(t) is the equation of this BSpline curve,
     * uTolerance ensures that:
     * | t1 - t0| < Utolerance ===>
     * |f(t1) - f(t0)| < tolerance3D
     */
    public computeParametricTolerance(tolerance3D: number): number {
        if (!this.resolutionKnown) {
            this.resolution = _NurbsCurveEvaluation.computeResolution(this.data);
            this.resolutionKnown = true;
        }
        return tolerance3D * this.resolution;
    }

    /** Creates a new object which is a copy of this BSpline curve. */
    /// OWN (return): new object; the caller deletes it. It has the same alternate evaluation, which it does not own.
    public copy(): NurbsCurve {
        return new NurbsCurve(this);
    }

    /** The same as copy. */
    /// OWN (return): new object; the caller deletes it.
    public override copyGeometry(): Geometry {
        return this.copy();
    }

    /**
     * The box of the poles. It contains the curve in the interval of its parameter, because the weights are
     * positive; it is not the smallest one. It does not consider the alternate evaluation.
     */
    public override getBounds(result: GeometryBounds): void {
        const minMax = this.getMinMax();
        result.setFinite(
            new Vector3Dd(minMax[0]!, minMax[1]!, minMax[2]!),
            new Vector3Dd(minMax[3]!, minMax[4]!, minMax[5]!),
        );
    }

    /** The values of getBounds: the three coordinates of the minimum, and the ones of the maximum. */
    public override getMinMax(): number[] {
        const poles = this.getPoles();
        let minimum = poles.getValue(poles.getLower());
        let maximum = minimum;
        for (let index = poles.getLower() + 1; index <= poles.getUpper(); index++) {
            const pole = poles.getValue(index);
            minimum = new Vector3Dd(
                Math.min(minimum.x(), pole.x()),
                Math.min(minimum.y(), pole.y()),
                Math.min(minimum.z(), pole.z()),
            );
            maximum = new Vector3Dd(
                Math.max(maximum.x(), pole.x()),
                Math.max(maximum.y(), pole.y()),
                Math.max(maximum.z(), pole.z()),
            );
        }
        return [minimum.x(), minimum.y(), minimum.z(), maximum.x(), maximum.y(), maximum.z()];
    }

    /**
     * The curve as segments, longer where it is straighter. See CurveSampler.
     */
    public override exportToCalligraphic3DBuffer(): Calligraphic3DBuffer {
        const corners = new ArrayList<number>();
        const knots = this.getKnots();
        for (let index = knots.getLower(); index <= knots.getUpper(); index++) {
            if (this.getMultiplicity(index) >= this.getDegree()) {
                corners.add(this.getKnot(index));
            }
        }
        const minMax = this.getMinMax();
        const size = new Vector3Dd(minMax[3]! - minMax[0]!, minMax[4]! - minMax[1]!, minMax[5]! - minMax[2]!).length();

        const sampler = new CurveSampler(
            this,
            NurbsCurve.EXPORT_ANGULAR_DEFLECTION,
            NurbsCurve.EXPORT_RELATIVE_DEFLECTION * size,
        );
        sampler.divide(this.getFirstParameter(), this.getLastParameter(), corners);
        const points = sampler.getPoints();
        const lines = new Calligraphic3DBuffer();
        for (let index = 0; index + 1 < points.size(); index++) {
            lines.add3DLine(points.get(index), points.get(index + 1));
        }
        return lines;
    }

    /**
     * Returns the period of this curve.
     * Exceptions NoSuchElementException if this curve is not periodic.
     */
    public getPeriod(): number {
        if (!this.isPeriodic()) {
            throw new NoSuchElementException("DifferentiableCurve.getPeriod");
        }

        return this.getLastParameter() - this.getFirstParameter();
    }

    /** Returns in P the point of parameter U. */
    public computePoint(parameter: number): Vector3Dd {
        return this.evaluatePoint(parameter);
    }

    /** Returns the point P of parameter U and the first derivative V1. */
    public computeUpToFirstDerivative(parameter: number): DifferentiableCurve.ValuesUpToFirstDerivative {
        return this.evaluateUpToFirstDerivative(parameter);
    }

    /** Returns the point P of parameter U, the first and second derivatives V1 and V2. */
    public computeUpToSecondDerivative(parameter: number): DifferentiableCurve.ValuesUpToSecondDerivative {
        return this.evaluateUpToSecondDerivative(parameter);
    }

    /** Returns the point P of parameter U, the first, the second and the third derivative. */
    public computeUpToThirdDerivative(parameter: number): DifferentiableCurve.ValuesUpToThirdDerivative {
        return this.evaluateUpToThirdDerivative(parameter);
    }

    /** The returned vector gives the value of the derivative for the order of derivation N. */
    public computeDerivative(parameter: number, derivativeOrder: number): Vector3Dd {
        return this.evaluateDerivative(parameter, derivativeOrder);
    }

    /** Computes the point of parameter U on <me>. */
    public getValue(parameter: number): Vector3Dd {
        return this.evaluatePoint(parameter);
    }

    /** Compare two Bspline curve on identity; */
    public isEqual(other: NurbsCurve, tolerance: number): boolean {
        return this.data.isEqual(other.data, tolerance);
    }

    /** Forgets what was known about the curve before a change of its data. */
    private dataChanged(): void {
        this.clearAlternateEvaluation();
        this.resolutionKnown = false;
    }
}
