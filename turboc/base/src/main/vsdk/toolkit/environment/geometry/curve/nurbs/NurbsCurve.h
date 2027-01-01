// Created on: 1993-03-09
// Created by: JCV

#ifndef __NURBS_CURVE__
#define __NURBS_CURVE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/environment/geometry/curve/Curve.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/AlternateCurveEvaluation.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/BoundedCurve.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsTolerances.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveData.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotDistribution.h"
#include "vsdk/toolkit/mathCore/numerics/ContinuityOrder.h"

class Calligraphic3DBuffer;
class GeometryBounds;
class Ray;
class RayHit;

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
 * the weight is less than or equal to NurbsTolerances::RESOLUTION.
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
class NurbsCurve : public BoundedCurve, public Curve {

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class* getClass() const;

    /**
     * Creates a non-rational B_spline curve on the
     * basis <knots, multiplicities> of degree <degree>.
     */
    NurbsCurve(const RangedArray<Vector3Dd>& poles, const RangedArray<double>& knots,
        const RangedArray<int>& multiplicities, const int degree, const BOOLEAN periodic = FALSE);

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
    NurbsCurve(const RangedArray<Vector3Dd>& poles, const RangedArray<double>& weights,
        const RangedArray<double>& knots, const RangedArray<int>& multiplicities, const int degree,
        const BOOLEAN periodic = FALSE, const BOOLEAN checkRational = TRUE);

    /** With data that are already valid. */
    NurbsCurve(const _NurbsCurveData& data);

    /** Returns true if an evaluation representation is attached. */
    BOOLEAN hasAlternateEvaluation() const { return alternateEvaluationRef != NULL; }

    /** Returns the current evaluation representation descriptor (may be null). */
    AlternateCurveEvaluation* getAlternateEvaluation() const { return alternateEvaluationRef; }

    /**
     * Sets a new evaluation representation.
     * Validates descriptor data and ensures no circular references.
     */
    void setAlternateEvaluation(AlternateCurveEvaluation* value);

    /** Removes the evaluation representation. */
    void clearAlternateEvaluation() { alternateEvaluationRef = NULL; }

    /**
     * Increases the degree of this BSpline curve to
     * degree. As a result, the poles, weights and
     * multiplicities tables are modified; the knots table is
     * not changed. Nothing is done if degree is equal to the
     * current degree.
     * Exceptions
     * InvalidBSplineException if degree is less than the
     * current degree, or greater than
     * NurbsCurve::getMaximumDegree().
     */
    void increaseDegree(const int degree);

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
    void increaseMultiplicity(const int index, const int multiplicity);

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
    void increaseMultiplicity(const int firstKnotIndex, const int lastKnotIndex, const int multiplicity);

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
    void incrementMultiplicity(const int firstKnotIndex, const int lastKnotIndex, const int step);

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
    void insertKnot(const double parameter, const int multiplicity = 1, const double parametricTolerance = 0.0,
        const BOOLEAN addMultiplicities = TRUE);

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
    void insertKnots(const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
        const double parametricTolerance = 0.0, const BOOLEAN addMultiplicities = FALSE);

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
    BOOLEAN removeKnot(const int index, const int multiplicity, const double tolerance);

    /**
     * Changes the direction of parametrization of <me>. The Knot
     * sequence is modified, the getFirstParameter and the
     * getLastParameter are not modified. The StartPoint of the
     * initial curve becomes the getEndPoint of the reversed curve
     * and the getEndPoint of the initial curve becomes the StartPoint
     * of the reversed curve.
     */
    void reverse();

    /**
     * Returns the parameter on the reversed curve for
     * the point of parameter U on <me>.
     *
     * returns UFirst + ULast - U
     */
    double getReversedParameter(const double parameter) const;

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
     * i.e. ((U2 - U1) - period) > NurbsTolerances::PARAMETRIC_CONFUSION.
     */
    void segment(const double firstParameter, const double lastParameter,
        const double tolerance = NurbsTolerances::PARAMETRIC_CONFUSION);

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
    void setKnot(const int index, const double knot);

    /**
     * Modifies this BSpline curve by assigning the array
     * K to its knots table. The multiplicity of the knots is not modified.
     * Exceptions
     * InvalidBSplineException if the values in the
     * array K are not in ascending order.
     * IndexOutOfBoundsException if the bounds of the array
     * K are not respectively 1 and the number of knots of this BSpline curve.
     */
    void setKnots(const RangedArray<double>& value);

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
    void setKnot(const int index, const double knot, const int multiplicity);

    /**
     * returns the parameter normalized within
     * the period if the curve is periodic : otherwise
     * does not do anything
     */
    void normalizeParameter(double& parameter) const;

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
    void setPeriodic();

    /**
     * Assigns the knot of index value in the knots table as
     * the origin of this periodic BSpline curve. As a
     * consequence, the knots and poles tables are modified.
     * Exceptions
     * NoSuchElementException if this curve is not periodic.
     * IndexOutOfBoundsException if value is outside the bounds of the knots table.
     */
    void setOrigin(const int value);

    /**
     * Set the origin of a periodic curve at Knot U. If U
     * is not a knot of the BSpline a new knot is
     * inserted. KnotVector and poles are modified.
     * Raised if the curve is not periodic
     */
    void setOrigin(const double parameter, const double tolerance);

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
    void setNotPeriodic();

    /**
     * Modifies this BSpline curve by assigning P to the pole
     * of index index in the poles table.
     * Exceptions
     * IndexOutOfBoundsException if index is outside the
     * bounds of the poles table.
     * InvalidBSplineException if Weight is negative or null.
     */
    void setPole(const int index, const Vector3Dd& point);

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
    void setPole(const int index, const Vector3Dd& point, const double weight);

    /**
     * Changes the weight for the pole of range index.
     * If the curve was non rational it can become rational.
     * If the curve was rational it can become non rational.
     *
     * Raised if index < 1 || index > getNumberOfPoles
     * Raised if weight <= 0.0
     */
    void setWeight(const int index, const double weight);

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
    void movePoint(const double parameter, const Vector3Dd& point, const int firstPole, const int lastPole,
        int& firstModifiedPole, int& lastModifiedPole);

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
    void movePointAndTangent(const double parameter, const Vector3Dd& point, const Vector3Dd& tangent,
        const double tolerance, const int startingCondition, const int endingCondition, int& errorStatus);

    /**
     * Returns the continuity of the curve, the curve is at least C0.
     * Raised if N < 0.
     */
    BOOLEAN hasContinuityOrder(const int order) const;

    /**
     * Check G1 continuity at the knots in a closed native parameter interval.
     * Periodic intervals may be translated by any period or cover several periods.
     * At the periodic seam, the first and last span derivatives are compared.
     * @param[in] firstParameter finite interval start
     * @param[in] lastParameter finite interval end, not less than firstParameter
     * @param[in] angularTolerance nonnegative allowed tangent angle in radians
     * @return true for a C1 curve or when all checked one-sided tangents are
     * nonzero and their angles do not exceed angularTolerance; false otherwise
     */
    BOOLEAN isTangentContinuous(
        const double firstParameter, const double lastParameter, const double angularTolerance) const;

    /**
     * Returns true if the distance between the first point and the
     * last point of the curve is lower or equal to Resolution
     * from the linear algebra package.
     * Warnings :
     * The first and the last point can be different from the first
     * pole and the last pole of the curve.
     */
    BOOLEAN isClosed() const;

    /** Returns True if the curve is periodic. */
    BOOLEAN isPeriodic() const;

    /**
     * Returns True if the weights are not identical.
     * The tolerance criterion is Epsilon of the class Real.
     */
    BOOLEAN isRational() const;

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
    ContinuityOrder getContinuity() const;

    /**
     * Returns the degree of this BSpline curve.
     * The degree of a NurbsCurve curve cannot
     * be greater than NurbsCurve::getMaximumDegree().
     * Computation of value and derivatives
     */
    int getDegree() const;

    /** Returns the point of parameter U. */
    Vector3Dd evaluatePoint(const double parameter) const;

    /** Raised if the continuity of the curve is not C1. */
    DifferentiableCurve::ValuesUpToFirstDerivative evaluateUpToFirstDerivative(const double parameter) const;

    /** Raised if the continuity of the curve is not C2. */
    DifferentiableCurve::ValuesUpToSecondDerivative evaluateUpToSecondDerivative(const double parameter) const;

    /** Raised if the continuity of the curve is not C3. */
    DifferentiableCurve::ValuesUpToThirdDerivative evaluateUpToThirdDerivative(const double parameter) const;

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
    Vector3Dd evaluateDerivative(const double parameter, const int derivativeOrder) const;

    /** Raised if firstKnotIndex = lastKnotIndex. */
    Vector3Dd evaluateLocalPoint(const double parameter, const int firstKnotIndex, const int lastKnotIndex) const;

    /** Raised if firstKnotIndex = lastKnotIndex. */
    void computeLocalPoint(
        const double parameter, const int firstKnotIndex, const int lastKnotIndex, Vector3Dd& point) const;

    /**
     * Raised if the local continuity of the curve is not C1
     * between the knot K1 and the knot K2.
     * Raised if firstKnotIndex = lastKnotIndex.
     */
    void computeLocalUpToFirstDerivative(const double parameter, const int firstKnotIndex, const int lastKnotIndex,
        Vector3Dd& point, Vector3Dd& firstDerivative) const;

    /**
     * Raised if the local continuity of the curve is not C2
     * between the knot K1 and the knot K2.
     * Raised if firstKnotIndex = lastKnotIndex.
     */
    void computeLocalUpToSecondDerivative(const double parameter, const int firstKnotIndex, const int lastKnotIndex,
        Vector3Dd& point, Vector3Dd& firstDerivative, Vector3Dd& secondDerivative) const;

    /**
     * Raised if the local continuity of the curve is not C3
     * between the knot K1 and the knot K2.
     * Raised if firstKnotIndex = lastKnotIndex.
     */
    void computeLocalUpToThirdDerivative(const double parameter, const int firstKnotIndex, const int lastKnotIndex,
        Vector3Dd& point, Vector3Dd& firstDerivative, Vector3Dd& secondDerivative, Vector3Dd& thirdDerivative) const;

    /**
     * Raised if the local continuity of the curve is not CN
     * between the knot K1 and the knot K2.
     * Raised if firstKnotIndex = lastKnotIndex.
     * Raised if N < 1.
     */
    Vector3Dd evaluateLocalDerivative(
        const double parameter, const int firstKnotIndex, const int lastKnotIndex, const int derivativeOrder) const;

    /**
     * Returns the last point of the curve.
     * Warnings :
     * The last point of the curve is different from the last
     * pole of the curve if the multiplicity of the last knot
     * is lower than Degree.
     */
    Vector3Dd getEndPoint() const;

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
    int getFirstUKnotIndex() const;

    /**
     * Returns the value of the first parameter of this
     * BSpline curve. This is a knot value.
     * The first parameter is the one of the start point of the BSpline curve.
     */
    double getFirstParameter() const;

    /**
     * Returns the knot of range index. When there is a knot
     * with a multiplicity greater than 1 the knot is not repeated.
     * The method Multiplicity can be used to get the multiplicity
     * of the Knot.
     * Raised if index < 1 or index > getNumberOfKnots
     */
    double getKnot(const int index) const;

    /**
     * returns the knot values of the B-spline curve;
     * Warning
     * A knot with a multiplicity greater than 1 is not
     * repeated in the knot table. The Multiplicity function
     * can be used to obtain the multiplicity of each knot.
     */
    const RangedArray<double>& getKnots() const;

    /**
     * returns the knots of the B-spline curve.
     * Knots with multiplicit greater than 1 are repeated
     */
    const RangedArray<double>& getKnotSequence() const;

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
    BSplineKnotDistribution getKnotDistribution() const;

    /**
     * For a BSpline curve the last parameter (which gives the
     * end point of the curve) is a knot value but if the
     * multiplicity of the last knot index is lower than
     * Degree + 1 it is not the last knot of the curve. This
     * method computes the index of the knot corresponding to
     * the last parameter.
     */
    int getLastUKnotIndex() const;

    /**
     * Computes the parametric value of the end point of the curve.
     * It is a knot value.
     */
    double getLastParameter() const;

    /**
     * Locates the parametric value U in the sequence of knots.
     * If "withKnotRepetition" is True we consider the knot's
     * representation with repetition of multiple knot value,
     * otherwise we consider the knot's representation with
     * no repetition of multiple knot values.
     * Knots (I1) <= U <= Knots (I2)
     * . if I1 = I2 U is a knot value (the tolerance criterion
     * parametricTolerance is used).
     * . if I1 < 1 => U < Knots (1) - fabs(parametricTolerance)
     * . if I2 > getNumberOfKnots => U > Knots (getNumberOfKnots) + fabs(parametricTolerance)
     */
    void locateUParameter(const double parameter, const double parametricTolerance, int& firstKnotIndex,
        int& lastKnotIndex, const BOOLEAN withKnotRepetition = FALSE) const;

    /**
     * Returns the multiplicity of the knots of range index.
     * Raised if index < 1 or index > getNumberOfKnots
     */
    int getMultiplicity(const int index) const;

    /** returns the multiplicity of the knots of the curve. */
    const RangedArray<int>& getMultiplicities() const;

    /**
     * Returns the number of knots. This method returns the number of
     * knot without repetition of multiple knots.
     */
    int getNumberOfKnots() const;

    /** Returns the number of poles */
    int getNumberOfPoles() const;

    /**
     * Returns the pole of range index.
     * Raised if index < 1 or index > getNumberOfPoles.
     */
    const Vector3Dd& getPole(const int index) const;

    /** Returns the poles of the B-spline curve; */
    const RangedArray<Vector3Dd>& getPoles() const;

    /**
     * Returns the start point of the curve.
     * Warnings :
     * This point is different from the first pole of the curve if the
     * multiplicity of the first knot is lower than Degree.
     */
    Vector3Dd getStartPoint() const;

    /**
     * Returns the weight of the pole of range index .
     * Raised if index < 1 or index > getNumberOfPoles.
     */
    double getWeight(const int index) const;

    /** Returns the weights of the B-spline curve; */
    const RangedArray<double>* getWeights() const;

    /**
     * Returns a const reference to the weights array.
     * For rational curves: the internal owning weights array.
     * For non-rational curves: a non-owning view of unit weights from BSplineCurveAlgorithms.
     * The array is always sized to match getNumberOfPoles().
     * @warning Do NOT modify elements through the returned reference.
     */
    const RangedArray<double>& getWeightsArray() const { return data.getWeightsArray(); }

    /** Multiplies each pole by an affine matrix, with its translation in the last column. */
    void transform(const Matrix4x4d& matrix);

    /**
     * Returns the value of the maximum degree of the normalized
     * B-spline basis functions in this package.
     */
    static int getMaximumDegree();

    /**
     * Computes for this BSpline curve the parametric
     * tolerance uTolerance for a given 3D tolerance tolerance3D.
     * If f(t) is the equation of this BSpline curve,
     * uTolerance ensures that:
     * | t1 - t0| < Utolerance ===>
     * |f(t1) - f(t0)| < tolerance3D
     */
    void computeParametricTolerance(const double tolerance3D, double& uTolerance);

    /** Creates a new object which is a copy of this BSpline curve. */
    /// OWN (return): new object; the caller deletes it. It has the same alternate evaluation, which it does not own.
    NurbsCurve* copy() const;

    /** The same as copy. */
    /// OWN (return): new object; the caller deletes it.
    virtual Geometry* copyGeometry() const;

    /**
     * The box of the poles. It contains the curve in the interval of its parameter, because the weights are
     * positive; it is not the smallest one. It does not consider the alternate evaluation.
     */
    virtual void getBounds(GeometryBounds& result) const;

    /** The values of getBounds: the three coordinates of the minimum, and the ones of the maximum. */
    /// OWN (return): new array; the caller deletes it.
    virtual double* getMinMax() const;

    /// Largest angle that the tangent turns between two exported points, in radians: 10 degrees
    static const double EXPORT_ANGULAR_DEFLECTION;
    /// Largest distance from the curve to the exported segments, as a fraction of the diagonal of its box
    static const double EXPORT_RELATIVE_DEFLECTION;

    /**
     * The curve as segments, longer where it is straighter. See CurveSampler.
     */
    /// OWN (return): new object; the caller deletes it.
    virtual Calligraphic3DBuffer* exportToCalligraphic3DBuffer();

    /** There is no intersection of a ray with a NURBS curve yet: always false. */
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const;

    /** Compare two Bspline curve on identity; */
    BOOLEAN isEqual(NurbsCurve* other, const double tolerance) const;

private:
    _NurbsCurveData data;
    /// BORROW: the caller deletes it, after this object.
    AlternateCurveEvaluation* alternateEvaluationRef;
    double resolution; // see _NurbsCurveEvaluation::computeResolution
    BOOLEAN resolutionKnown;

    // Not implemented
    NurbsCurve& operator=(const NurbsCurve& other);

    /** Without validation; for copy(). */
    NurbsCurve(const NurbsCurve& other);

    /** Forgets what was known about the curve before a change of its data. */
    void dataChanged();
};

#endif
