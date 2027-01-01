package vsdk.toolkit.environment.geometry.curve.nurbs;

import java.io.Serial;
import java.util.ArrayList;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.environment.geometry.curve.Curve;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineCurveAlgorithms;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineKnotDistribution;
import vsdk.toolkit.mathCore.numerics.ContinuityOrder;
import vsdk.toolkit.media.calligraphic.Calligraphic3DBuffer;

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
public class NurbsCurve extends Curve implements BoundedCurve
{
    /** Largest angle that the tangent turns between two exported points, in radians: 10 degrees. */
    public static final double EXPORT_ANGULAR_DEFLECTION = 0.17453292519943295;
    /** Largest distance from the curve to the exported segments, as a fraction of the diagonal of its box. */
    public static final double EXPORT_RELATIVE_DEFLECTION = 0.002;

    @SuppressWarnings("FieldNameHidesFieldInSuperclass")
    @Serial private static final long serialVersionUID = 20270101L;

    private _NurbsCurveData data;
    private transient AlternateCurveEvaluation alternateEvaluationRef = null; // not owned, and not serialized
    private double resolution = 0.0; // see _NurbsCurveEvaluation.computeResolution
    private boolean resolutionKnown = false;

    /**
     * Creates a non-rational B_spline curve on the
     * basis <knots, multiplicities> of degree <degree>.
     */
    public NurbsCurve(RangedArray<Vector3Dd> poles, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        int degree, boolean periodic)
    {
        data = new _NurbsCurveData(poles, knots, multiplicities, degree, periodic);
    }

    public NurbsCurve(RangedArray<Vector3Dd> poles, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        int degree)
    {
        this(poles, knots, multiplicities, degree, false);
    }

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
    public NurbsCurve(RangedArray<Vector3Dd> poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, int degree, boolean periodic, boolean checkRational)
    {
        data = new _NurbsCurveData(poles, weights, knots, multiplicities, degree, periodic, checkRational);
    }

    public NurbsCurve(RangedArray<Vector3Dd> poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, int degree, boolean periodic)
    {
        this(poles, weights, knots, multiplicities, degree, periodic, true);
    }

    public NurbsCurve(RangedArray<Vector3Dd> poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, int degree)
    {
        this(poles, weights, knots, multiplicities, degree, false, true);
    }

    /** With data that are already valid. */
    public NurbsCurve(_NurbsCurveData data)
    {
        this.data = data;
    }

    /** Returns true if an evaluation representation is attached. */
    public boolean hasAlternateEvaluation()
    {
        return alternateEvaluationRef != null;
    }

    /** Returns the current evaluation representation descriptor (may be null). */
    public AlternateCurveEvaluation getAlternateEvaluation()
    {
        return alternateEvaluationRef;
    }

    /**
     * Sets a new evaluation representation.
     * Validates descriptor data and ensures no circular references.
     */
    public void setAlternateEvaluation(AlternateCurveEvaluation value)
    {
        if (value != null) {
            value.validate(this);
        }
        alternateEvaluationRef = value;
    }

    /** Removes the evaluation representation. */
    public void clearAlternateEvaluation()
    {
        alternateEvaluationRef = null;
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
    public void increaseDegree(int degree)
    {
        if (_NurbsCurveModification.increaseDegree(data, degree)) {
            dataChanged();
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
    public void increaseMultiplicity(int index, int multiplicity)
    {
        increaseMultiplicity(index, index, multiplicity);
    }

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
    public void increaseMultiplicity(int firstKnotIndex, int lastKnotIndex, int multiplicity)
    {
        data.getBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(firstKnotIndex, lastKnotIndex);
        RangedArrayOfInts missingMultiplicities = new RangedArrayOfInts(firstKnotIndex, lastKnotIndex);
        for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
            knots.setValue(knotIndex, getKnots().getValue(knotIndex));
            missingMultiplicities.setValue(knotIndex, multiplicity - getMultiplicities().getValue(knotIndex));
        }
        insertKnots(knots, missingMultiplicities, Math.ulp(1.), true);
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
    public void incrementMultiplicity(int firstKnotIndex, int lastKnotIndex, int step)
    {
        data.getBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(firstKnotIndex, lastKnotIndex);
        for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
            knots.setValue(knotIndex, getKnots().getValue(knotIndex));
        }
        insertKnots(knots, RangedArrayOfInts.filled(firstKnotIndex, lastKnotIndex, step), Math.ulp(1.), true);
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
    public void insertKnot(double parameter, int multiplicity, double parametricTolerance, boolean addMultiplicities)
    {
        insertKnots(RangedArrayOfDoubles.filled(1, 1, parameter), RangedArrayOfInts.filled(1, 1, multiplicity),
            parametricTolerance, addMultiplicities);
    }

    public void insertKnot(double parameter, int multiplicity, double parametricTolerance)
    {
        insertKnot(parameter, multiplicity, parametricTolerance, true);
    }

    public void insertKnot(double parameter, int multiplicity)
    {
        insertKnot(parameter, multiplicity, 0.0, true);
    }

    public void insertKnot(double parameter)
    {
        insertKnot(parameter, 1, 0.0, true);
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
    public void insertKnots(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, double parametricTolerance,
        boolean addMultiplicities)
    {
        if (_NurbsCurveModification.insertKnots(data, knots, multiplicities, parametricTolerance, addMultiplicities)) {
            dataChanged();
        }
    }

    public void insertKnots(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, double parametricTolerance)
    {
        insertKnots(knots, multiplicities, parametricTolerance, false);
    }

    public void insertKnots(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities)
    {
        insertKnots(knots, multiplicities, 0.0, false);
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
    public boolean removeKnot(int index, int multiplicity, double tolerance)
    {
        boolean[] changed = new boolean[1];
        boolean possible = _NurbsCurveModification.removeKnot(data, index, multiplicity, tolerance, changed);
        if (changed[0]) {
            dataChanged();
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
    @Override
    public void reverse()
    {
        dataChanged();
        _NurbsCurveModification.reverse(data);
    }

    /**
     * Returns the parameter on the reversed curve for
     * the point of parameter U on <me>.
     *
     * returns UFirst + ULast - U
     */
    @Override
    public double getReversedParameter(double parameter)
    {
        return getFirstParameter() + getLastParameter() - parameter;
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
    public void segment(double firstParameter, double lastParameter, double tolerance)
    {
        dataChanged();
        _NurbsCurveModification.segment(data, firstParameter, lastParameter, tolerance);
    }

    public void segment(double firstParameter, double lastParameter)
    {
        segment(firstParameter, lastParameter, NurbsTolerances.PARAMETRIC_CONFUSION);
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
    public void setKnot(int index, double knot)
    {
        if (data.getBasis().setKnot(index, knot)) {
            dataChanged();
        }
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
    public void setKnots(RangedArrayOfDoubles value)
    {
        data.getBasis().setKnots(value);
        dataChanged();
    }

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
    public void setKnot(int index, double knot, int multiplicity)
    {
        increaseMultiplicity(index, multiplicity);
        setKnot(index, knot);
    }

    /**
     * returns the parameter normalized within
     * the period if the curve is periodic : otherwise
     * does not do anything
     */
    public double normalizeParameter(double parameter)
    {
        parameter = data.getBasis().normalizeParameter(parameter);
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
    public void setPeriodic()
    {
        dataChanged();
        _NurbsCurveModification.setPeriodic(data);
    }

    /**
     * Assigns the knot of index value in the knots table as
     * the origin of this periodic BSpline curve. As a
     * consequence, the knots and poles tables are modified.
     * Exceptions
     * NoSuchElementException if this curve is not periodic.
     * IndexOutOfBoundsException if value is outside the bounds of the knots table.
     */
    public void setOrigin(int value)
    {
        _NurbsCurveModification.setOrigin(data, value);
        dataChanged();
    }

    /**
     * Set the origin of a periodic curve at Knot U. If U
     * is not a knot of the BSpline a new knot is
     * inserted. KnotVector and poles are modified.
     * Raised if the curve is not periodic
     */
    public void setOrigin(double parameter, double tolerance)
    {
        if (_NurbsCurveModification.setOrigin(data, parameter, tolerance)) {
            dataChanged();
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
    public void setNotPeriodic()
    {
        if (_NurbsCurveModification.setNotPeriodic(data)) {
            dataChanged();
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
    public void setPole(int index, Vector3Dd point)
    {
        data.setPole(index, point);
        dataChanged();
    }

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
    public void setPole(int index, Vector3Dd point, double weight)
    {
        setPole(index, point);
        setWeight(index, weight);
    }

    /**
     * Changes the weight for the pole of range index.
     * If the curve was non rational it can become rational.
     * If the curve was rational it can become non rational.
     *
     * Raised if index < 1 || index > getNumberOfPoles
     * Raised if weight <= 0.0
     */
    public void setWeight(int index, double weight)
    {
        data.setWeight(index, weight);
        dataChanged();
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
    public void movePoint(double parameter, Vector3Dd point, int firstPole, int lastPole, int[] firstModifiedPole,
        int[] lastModifiedPole)
    {
        Vector3Dd displacement = point.subtract(evaluatePoint(parameter));
        if (_NurbsCurveModification.movePoint(data, parameter, displacement, firstPole, lastPole, firstModifiedPole,
            lastModifiedPole)) {
            dataChanged();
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
    public int movePointAndTangent(double parameter, Vector3Dd point, Vector3Dd tangent, double tolerance,
        int startingCondition, int endingCondition)
    {
        int[] errorStatus = new int[1];
        // for the time being do not deal with periodic curves
        setNotPeriodic();
        DifferentiableCurve.ValuesUpToFirstDerivative current = evaluateUpToFirstDerivative(parameter);
        if (_NurbsCurveModification.movePointAndTangent(data, parameter, point.subtract(current.getPoint()),
            tangent.subtract(current.getFirstDerivative()), tolerance, startingCondition, endingCondition,
            errorStatus)) {
            dataChanged();
        }
        return errorStatus[0];
    }

    /**
     * Returns the continuity of the curve, the curve is at least C0.
     * Raised if N < 0.
     */
    @Override
    public boolean hasContinuityOrder(int order)
    {
        return data.getBasis().hasContinuityOrder(order);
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
    public boolean isTangentContinuous(double firstParameter, double lastParameter, double angularTolerance)
    {
        return _NurbsCurveEvaluation.isTangentContinuous(data, firstParameter, lastParameter, angularTolerance);
    }

    /**
     * Returns true if the distance between the first point and the
     * last point of the curve is lower or equal to Resolution
     * from the linear algebra package.
     * Warnings :
     * The first and the last point can be different from the first
     * pole and the last pole of the curve.
     */
    @Override
    public boolean isClosed()
    {
        return getStartPoint().distanceSquared(getEndPoint()) <= NurbsTolerances.COMPUTATIONAL;
    }

    /** Returns True if the curve is periodic. */
    @Override
    public boolean isPeriodic()
    {
        return data.getBasis().isPeriodic();
    }

    /**
     * Returns True if the weights are not identical.
     * The tolerance criterion is Epsilon of the class Real.
     */
    public boolean isRational()
    {
        return data.isRational();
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
    @Override
    public ContinuityOrder getContinuity()
    {
        return data.getBasis().getContinuity();
    }

    /**
     * Returns the degree of this BSpline curve.
     * The degree of a NurbsCurve curve cannot
     * be greater than NurbsCurve.getMaximumDegree().
     * Computation of value and derivatives
     */
    public int getDegree()
    {
        return data.getBasis().getDegree();
    }

    /** Returns the point of parameter U. */
    @Override
    public Vector3Dd evaluatePoint(double parameter)
    {
        Vector3Dd[] result = {new Vector3Dd()};
        if (alternateEvaluationRef != null && alternateEvaluationRef.tryEvaluatePoint(parameter, result)) {
            return result[0];
        }
        return _NurbsCurveEvaluation.evaluatePoint(data, parameter);
    }

    /** Raised if the continuity of the curve is not C1. */
    @Override
    public DifferentiableCurve.ValuesUpToFirstDerivative evaluateUpToFirstDerivative(double parameter)
    {
        DifferentiableCurve.ValuesUpToFirstDerivative result = new DifferentiableCurve.ValuesUpToFirstDerivative();
        if (alternateEvaluationRef != null && alternateEvaluationRef.tryEvaluateUpToFirstDerivative(parameter,
            result)) {
            return result;
        }
        return _NurbsCurveEvaluation.evaluateUpToFirstDerivative(data, parameter);
    }

    /** Raised if the continuity of the curve is not C2. */
    @Override
    public DifferentiableCurve.ValuesUpToSecondDerivative evaluateUpToSecondDerivative(double parameter)
    {
        DifferentiableCurve.ValuesUpToSecondDerivative result = new DifferentiableCurve.ValuesUpToSecondDerivative();
        if (alternateEvaluationRef != null && alternateEvaluationRef.tryEvaluateUpToSecondDerivative(parameter,
            result)) {
            return result;
        }
        return _NurbsCurveEvaluation.evaluateUpToSecondDerivative(data, parameter);
    }

    /** Raised if the continuity of the curve is not C3. */
    @Override
    public DifferentiableCurve.ValuesUpToThirdDerivative evaluateUpToThirdDerivative(double parameter)
    {
        DifferentiableCurve.ValuesUpToThirdDerivative result = new DifferentiableCurve.ValuesUpToThirdDerivative();
        if (alternateEvaluationRef != null && alternateEvaluationRef.tryEvaluateUpToThirdDerivative(parameter,
            result)) {
            return result;
        }
        return _NurbsCurveEvaluation.evaluateUpToThirdDerivative(data, parameter);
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
    @Override
    public Vector3Dd evaluateDerivative(double parameter, int derivativeOrder)
    {
        if (derivativeOrder < 1) {
            throw new IllegalArgumentException("The order of the derivative is not positive");
        }
        Vector3Dd[] result = {new Vector3Dd()};
        if (alternateEvaluationRef != null && alternateEvaluationRef.tryEvaluateDerivative(parameter, derivativeOrder,
            result)) {
            return result[0];
        }
        return _NurbsCurveEvaluation.evaluateDerivative(data, parameter, derivativeOrder);
    }

    /** Raised if firstKnotIndex = lastKnotIndex. */
    public Vector3Dd evaluateLocalPoint(double parameter, int firstKnotIndex, int lastKnotIndex)
    {
        return _NurbsCurveEvaluation.evaluateLocalPoint(data, parameter, firstKnotIndex, lastKnotIndex);
    }

    /** Raised if firstKnotIndex = lastKnotIndex. */
    public Vector3Dd computeLocalPoint(double parameter, int firstKnotIndex, int lastKnotIndex)
    {
        return _NurbsCurveEvaluation.evaluateLocalPoint(data, parameter, firstKnotIndex, lastKnotIndex);
    }

    /**
     * Raised if the local continuity of the curve is not C1
     * between the knot K1 and the knot K2.
     * Raised if firstKnotIndex = lastKnotIndex.
     */
    public DifferentiableCurve.ValuesUpToFirstDerivative computeLocalUpToFirstDerivative(double parameter,
        int firstKnotIndex, int lastKnotIndex)
    {
        return _NurbsCurveEvaluation.evaluateLocalUpToFirstDerivative(data, parameter, firstKnotIndex, lastKnotIndex);
    }

    /**
     * Raised if the local continuity of the curve is not C2
     * between the knot K1 and the knot K2.
     * Raised if firstKnotIndex = lastKnotIndex.
     */
    public DifferentiableCurve.ValuesUpToSecondDerivative computeLocalUpToSecondDerivative(double parameter,
        int firstKnotIndex, int lastKnotIndex)
    {
        return _NurbsCurveEvaluation.evaluateLocalUpToSecondDerivative(data, parameter, firstKnotIndex, lastKnotIndex);
    }

    /**
     * Raised if the local continuity of the curve is not C3
     * between the knot K1 and the knot K2.
     * Raised if firstKnotIndex = lastKnotIndex.
     */
    public DifferentiableCurve.ValuesUpToThirdDerivative computeLocalUpToThirdDerivative(double parameter,
        int firstKnotIndex, int lastKnotIndex)
    {
        return _NurbsCurveEvaluation.evaluateLocalUpToThirdDerivative(data, parameter, firstKnotIndex, lastKnotIndex);
    }

    /**
     * Raised if the local continuity of the curve is not CN
     * between the knot K1 and the knot K2.
     * Raised if firstKnotIndex = lastKnotIndex.
     * Raised if N < 1.
     */
    public Vector3Dd evaluateLocalDerivative(double parameter, int firstKnotIndex, int lastKnotIndex,
        int derivativeOrder)
    {
        return _NurbsCurveEvaluation.evaluateLocalDerivative(data, parameter, firstKnotIndex, lastKnotIndex,
            derivativeOrder);
    }

    /**
     * Returns the last point of the curve.
     * Warnings :
     * The last point of the curve is different from the last
     * pole of the curve if the multiplicity of the last knot
     * is lower than Degree.
     */
    @Override
    public Vector3Dd getEndPoint()
    {
        if (getMultiplicities().getValue(getNumberOfKnots()) == getDegree() + 1) {
            return getPoles().getValue(getNumberOfPoles());
        }
        return getValue(getLastParameter());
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
    public int getFirstUKnotIndex()
    {
        return data.getBasis().getFirstKnotIndex();
    }

    /**
     * Returns the value of the first parameter of this
     * BSpline curve. This is a knot value.
     * The first parameter is the one of the start point of the BSpline curve.
     */
    @Override
    public double getFirstParameter()
    {
        return data.getBasis().getFirstParameter();
    }

    /**
     * Returns the knot of range index. When there is a knot
     * with a multiplicity greater than 1 the knot is not repeated.
     * The method Multiplicity can be used to get the multiplicity
     * of the Knot.
     * Raised if index < 1 or index > getNumberOfKnots
     */
    public double getKnot(int index)
    {
        if (index < 1 || index > getNumberOfKnots()) {
            throw new IndexOutOfBoundsException("NurbsCurve::getKnot");
        }
        return getKnots().getValue(index);
    }

    /**
     * returns the knot values of the B-spline curve;
     * Warning
     * A knot with a multiplicity greater than 1 is not
     * repeated in the knot table. The Multiplicity function
     * can be used to obtain the multiplicity of each knot.
     */
    public RangedArrayOfDoubles getKnots()
    {
        return data.getBasis().getKnots();
    }

    /**
     * returns the knots of the B-spline curve.
     * Knots with multiplicit greater than 1 are repeated
     */
    public RangedArrayOfDoubles getKnotSequence()
    {
        return data.getBasis().getFlatKnots();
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
    public BSplineKnotDistribution getKnotDistribution()
    {
        return data.getBasis().getKnotDistribution();
    }

    /**
     * For a BSpline curve the last parameter (which gives the
     * end point of the curve) is a knot value but if the
     * multiplicity of the last knot index is lower than
     * Degree + 1 it is not the last knot of the curve. This
     * method computes the index of the knot corresponding to
     * the last parameter.
     */
    public int getLastUKnotIndex()
    {
        return data.getBasis().getLastKnotIndex();
    }

    /**
     * Computes the parametric value of the end point of the curve.
     * It is a knot value.
     */
    @Override
    public double getLastParameter()
    {
        return data.getBasis().getLastParameter();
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
    public void locateUParameter(double parameter, double parametricTolerance, int[] firstKnotIndex,
        int[] lastKnotIndex, boolean withKnotRepetition)
    {
        double newParameter = parameter;
        newParameter = data.getBasis().normalizeParameter(newParameter);
        data.getBasis().locate(newParameter, parametricTolerance, firstKnotIndex, lastKnotIndex, withKnotRepetition);
    }

    public void locateUParameter(double parameter, double parametricTolerance, int[] firstKnotIndex,
        int[] lastKnotIndex)
    {
        locateUParameter(parameter, parametricTolerance, firstKnotIndex, lastKnotIndex, false);
    }

    /**
     * Returns the multiplicity of the knots of range index.
     * Raised if index < 1 or index > getNumberOfKnots
     */
    public int getMultiplicity(int index)
    {
        if (index < 1 || index > getNumberOfKnots()) {
            throw new IndexOutOfBoundsException("NurbsCurve::getMultiplicity");
        }
        return getMultiplicities().getValue(index);
    }

    /** returns the multiplicity of the knots of the curve. */
    public RangedArrayOfInts getMultiplicities()
    {
        return data.getBasis().getMultiplicities();
    }

    /**
     * Returns the number of knots. This method returns the number of
     * knot without repetition of multiple knots.
     */
    public int getNumberOfKnots()
    {
        return data.getBasis().getKnots().getLength();
    }

    /** Returns the number of poles */
    public int getNumberOfPoles()
    {
        return data.getNumberOfPoles();
    }

    /**
     * Returns the pole of range index.
     * Raised if index < 1 or index > getNumberOfPoles.
     */
    public Vector3Dd getPole(int index)
    {
        if (index < 1 || index > getNumberOfPoles()) {
            throw new IndexOutOfBoundsException("NurbsCurve::getPole");
        }
        return getPoles().getValue(index);
    }

    /** Returns the poles of the B-spline curve; */
    public RangedArray<Vector3Dd> getPoles()
    {
        return data.getPoles();
    }

    /**
     * Returns the start point of the curve.
     * Warnings :
     * This point is different from the first pole of the curve if the
     * multiplicity of the first knot is lower than Degree.
     */
    @Override
    public Vector3Dd getStartPoint()
    {
        if (getMultiplicities().getValue(1) == getDegree() + 1) {
            return getPoles().getValue(1);
        }
        return getValue(getFirstParameter());
    }

    /**
     * Returns the weight of the pole of range index .
     * Raised if index < 1 or index > getNumberOfPoles.
     */
    public double getWeight(int index)
    {
        if (index < 1 || index > getNumberOfPoles()) {
            throw new IndexOutOfBoundsException("NurbsCurve::getWeight");
        }
        return isRational() ? getWeightsArray().getValue(index) : 1.;
    }

    /** Returns the weights of the B-spline curve; */
    public RangedArrayOfDoubles getWeights()
    {
        return data.getWeights();
    }

    /**
     * Returns the weights array.
     * For rational curves: the internal owning weights array.
     * For non-rational curves: a non-owning view of unit weights from BSplineCurveAlgorithms.
     * The array is always sized to match getNumberOfPoles().
     * @warning Do NOT modify elements through the returned reference.
     */
    public RangedArrayOfDoubles getWeightsArray()
    {
        return data.getWeightsArray();
    }

    /** Multiplies each pole by an affine matrix, with its translation in the last column. */
    public void transform(Matrix4x4d matrix)
    {
        dataChanged();
        data.transform(matrix);
    }

    /**
     * Returns the value of the maximum degree of the normalized
     * B-spline basis functions in this package.
     */
    public static int getMaximumDegree()
    {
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
    public double computeParametricTolerance(double tolerance3D)
    {
        if (!resolutionKnown) {
            resolution = _NurbsCurveEvaluation.computeResolution(data);
            resolutionKnown = true;
        }
        return tolerance3D * resolution;
    }

    /** Creates a new object which is a copy of this BSpline curve. */
    /// OWN (return): new object; the caller deletes it. It has the same alternate evaluation, which it does not own.
    public NurbsCurve copy()
    {
        return new NurbsCurve(this);
    }

    /** The same as copy. */
    /// OWN (return): new object; the caller deletes it.
    @Override
    public Geometry copyGeometry()
    {
        return copy();
    }

    /**
     * The box of the poles. It contains the curve in the interval of its parameter, because the weights are
     * positive; it is not the smallest one. It does not consider the alternate evaluation.
     */
    @Override
    public void getBounds(GeometryBounds result)
    {
        double[] minMax = getMinMax();
        result.setFinite(new Vector3Dd(minMax[0], minMax[1], minMax[2]),
            new Vector3Dd(minMax[3], minMax[4], minMax[5]));
    }

    /** The values of getBounds: the three coordinates of the minimum, and the ones of the maximum. */
    @Override
    public double[] getMinMax()
    {
        RangedArray<Vector3Dd> poles = getPoles();
        Vector3Dd minimum = poles.getValue(poles.getLower());
        Vector3Dd maximum = minimum;
        for (int index = poles.getLower() + 1; index <= poles.getUpper(); index++) {
            Vector3Dd pole = poles.getValue(index);
            minimum = new Vector3Dd(Math.min(minimum.x(), pole.x()), Math.min(minimum.y(), pole.y()),
                Math.min(minimum.z(), pole.z()));
            maximum = new Vector3Dd(Math.max(maximum.x(), pole.x()), Math.max(maximum.y(), pole.y()),
                Math.max(maximum.z(), pole.z()));
        }
        return new double[] {minimum.x(), minimum.y(), minimum.z(), maximum.x(), maximum.y(), maximum.z()};
    }

    /** The curve as segments, longer where it is straighter. See CurveSampler. */
    /// OWN (return): new object; the caller holds it.
    @Override
    public Calligraphic3DBuffer exportToCalligraphic3DBuffer()
    {
        ArrayList<Double> corners = new ArrayList<>();
        for (int index = getKnots().getLower(); index <= getKnots().getUpper(); index++) {
            if (getMultiplicity(index) >= getDegree()) {
                corners.add(getKnot(index));
            }
        }
        double[] minMax = getMinMax();
        double size = new Vector3Dd(minMax[3] - minMax[0], minMax[4] - minMax[1], minMax[5] - minMax[2]).length();

        CurveSampler sampler = new CurveSampler(this, EXPORT_ANGULAR_DEFLECTION, EXPORT_RELATIVE_DEFLECTION * size);
        sampler.divide(getFirstParameter(), getLastParameter(), corners);
        /// OWN: returned to the caller.
        Calligraphic3DBuffer lines = new Calligraphic3DBuffer();
        for (int index = 0; index + 1 < sampler.getPoints().size(); index++) {
            lines.add3DLine(sampler.getPoints().get(index), sampler.getPoints().get(index + 1));
        }
        return lines;
    }

    /** There is no intersection of a ray with a NURBS curve yet: always false. */
    @Override
    public boolean doIntersectionFirstHit(Ray inRay, RayHit outHitRef)
    {
        return false;
    }

    /** Compare two Bspline curve on identity; */
    public boolean isEqual(NurbsCurve other, double tolerance)
    {
        return data.isEqual(other.data, tolerance);
    }

    /** Without validation; for copy(). */
    private NurbsCurve(NurbsCurve other)
    {
        data = new _NurbsCurveData(other.data);
        alternateEvaluationRef = other.alternateEvaluationRef;
    }

    /** Forgets what was known about the curve before a change of its data. */
    private void dataChanged()
    {
        clearAlternateEvaluation();
        resolutionKnown = false;
    }
}
