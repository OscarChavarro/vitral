// Created on: 1993-03-09
// Created by: JCV

#ifndef __NURBS_SURFACE__
#define __NURBS_SURFACE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsTolerances.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/AlternateSurfaceEvaluation.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/BoundedSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceData.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotDistribution.h"
#include "vsdk/toolkit/mathCore/numerics/ContinuityOrder.h"

class GeometryBounds;
class NurbsCurve;
class PolyhedralBoundedSolid;
class Ray;
class RayHit;

/**
 * Describes a BSpline surface.
 * In each parametric direction, a BSpline surface can be:
 * - uniform or non-uniform,
 * - rational or non-rational,
 * - periodic or non-periodic.
 * A BSpline surface is defined by:
 * - its degrees, in the u and v parametric directions,
 * - its periodic characteristic, in the u and v parametric directions,
 * - a table of poles, also called control points (together
 * with the associated weights if the surface is rational), and
 * - a table of knots, together with the associated multiplicities.
 * The degree of a NurbsSurface is limited to
 * a value (25) which is defined and controlled by the
 * system. This value is returned by the function getMaximumDegree.
 * Poles and Weights
 * Poles and Weights are manipulated using two associative double arrays:
 * - the poles table, which is a double array of Vector3Dd points, and
 * - the weights table, which is a double array of reals.
 * The bounds of the poles and weights arrays are:
 * - 1 and getNumberOfUPoles for the row bounds (provided
 * that the BSpline surface is not periodic in the u
 * parametric direction), where getNumberOfUPoles is the
 * number of poles of the surface in the u parametric direction, and
 * - 1 and getNumberOfVPoles for the column bounds (provided
 * that the BSpline surface is not periodic in the v
 * parametric direction), where getNumberOfVPoles is the
 * number of poles of the surface in the v parametric direction.
 * The poles of the surface are the points used to shape
 * and reshape the surface. They comprise a rectangular network.
 * If the surface is not periodic:
 * - The points (1, 1), (getNumberOfUPoles, 1), (1,
 * getNumberOfVPoles), and (getNumberOfUPoles, getNumberOfVPoles)
 * are the four parametric "corners" of the surface.
 * - The first column of poles and the last column of
 * poles define two BSpline curves which delimit the
 * surface in the v parametric direction. These are the
 * v isoparametric curves corresponding to the two
 * bounds of the v parameter.
 * - The first row of poles and the last row of poles
 * define two BSpline curves which delimit the surface
 * in the u parametric direction. These are the u
 * isoparametric curves corresponding to the two bounds of the u parameter.
 * If the surface is periodic, these geometric properties are not verified.
 * It is more difficult to define a geometrical significance
 * for the weights. However they are useful for
 * representing a quadric surface precisely. Moreover, if
 * the weights of all the poles are equal, the surface has
 * a polynomial equation, and hence is a "non-rational surface".
 * The non-rational surface is a special, but frequently
 * used, case, where all poles have identical weights.
 * The weights are defined and used only in the case of
 * a rational surface. The rational characteristic is
 * defined in each parametric direction. A surface can be
 * rational in the u parametric direction, and
 * non-rational in the v parametric direction.
 * Knots and Multiplicities
 * For a NurbsSurface the table of knots is
 * made up of two increasing sequences of reals, without
 * repetition, one for each parametric direction. The
 * multiplicities define the repetition of the knots.
 * A BSpline surface comprises multiple contiguous
 * patches, which are themselves polynomial or rational
 * surfaces. The knots are the parameters of the
 * isoparametric curves which limit these contiguous
 * patches. The multiplicity of a knot on a BSpline
 * surface (in a given parametric direction) is related to
 * the degree of continuity of the surface at that knot in
 * that parametric direction:
 * Degree of continuity at knot(i) = Degree - Multi(i) where:
 * - Degree is the degree of the BSpline surface in
 * the given parametric direction, and
 * - Multi(i) is the multiplicity of knot number i in
 * the given parametric direction.
 * There are some special cases, where the knots are
 * regularly spaced in one parametric direction (i.e. the
 * difference between two consecutive knots is a constant).
 * - "Uniform": all the multiplicities are equal to 1.
 * - "Quasi-uniform": all the multiplicities are equal to 1,
 * except for the first and last knots in this parametric
 * direction, and these are equal to Degree + 1.
 * - "Piecewise Bezier": all the multiplicities are equal to
 * Degree except for the first and last knots, which
 * are equal to Degree + 1. This surface is a
 * concatenation of Bezier patches in the given
 * parametric direction.
 * If the BSpline surface is not periodic in a given
 * parametric direction, the bounds of the knots and
 * multiplicities tables are 1 and getNumberOfKnots, where
 * getNumberOfKnots is the number of knots of the BSpline
 * surface in that parametric direction.
 * If the BSpline surface is periodic in a given parametric
 * direction, and there are k periodic knots and p
 * periodic poles in that parametric direction:
 * - the period is such that:
 * period = getKnot(k+1) - getKnot(1), and
 * - the poles and knots tables in that parametric
 * direction can be considered as infinite tables, such that:
 * getKnot(i+k) = getKnot(i) + period, and
 * getPole(i+p) = getPole(i)
 * Note: The data structure tables for a periodic BSpline
 * surface are more complex than those of a non-periodic one.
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
class NurbsSurface : public BoundedSurface, public Surface {

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class* getClass() const;

    /**
     * Creates a non-rational b-spline surface (weights
     * default value is 1.).
     * The following conditions must be verified.
     * 0 < uDegree <= getMaximumDegree.
     * uKnots.getLength() == uMultiplicities.getLength() >= 2
     * getUKnots(i) < getUKnots(i+1) (Knots are increasing)
     * 1 <= uMultiplicities(i) <= uDegree
     * On a non uperiodic surface the first and last
     * umultiplicities may be uDegree+1 (this is even
     * recommended if you want the curve to start and finish on
     * the first and last pole).
     * On a uperiodic surface the first and the last
     * umultiplicities must be the same.
     * on non-uperiodic surfaces
     * poles.getColLength() == Sum(uMultiplicities(i)) - uDegree - 1 >= 2
     * on uperiodic surfaces
     * poles.getColLength() == Sum(uMultiplicities(i)) except the first or last
     * The previous conditions for U holds also for V, with the
     * getRowLength of the poles.
     */
    NurbsSurface(const RangedArray2D<Vector3Dd>& poles, const RangedArray<double>& uKnots,
        const RangedArray<double>& vKnots, const RangedArray<int>& uMultiplicities,
        const RangedArray<int>& vMultiplicities, const int uDegree, const int vDegree, const BOOLEAN uPeriodic = FALSE,
        const BOOLEAN vPeriodic = FALSE);

    /**
     * Creates a non-rational b-spline surface (weights
     * default value is 1.).
     *
     * The following conditions must be verified.
     * 0 < uDegree <= getMaximumDegree.
     *
     * uKnots.getLength() == uMultiplicities.getLength() >= 2
     *
     * getUKnots(i) < getUKnots(i+1) (Knots are increasing)
     * 1 <= uMultiplicities(i) <= uDegree
     *
     * On a non uperiodic surface the first and last
     * umultiplicities may be uDegree+1 (this is even recommended
     * if you want the curve to start and finish on the first
     * and last pole).
     *
     * On a uperiodic surface the first and the last
     * umultiplicities must be the same.
     *
     * on non-uperiodic surfaces
     *
     * poles.getColLength() == Sum(uMultiplicities(i)) - uDegree - 1 >= 2
     *
     * on uperiodic surfaces
     *
     * poles.getColLength() == Sum(uMultiplicities(i)) except the first or
     * last
     *
     * The previous conditions for U holds also for V, with the
     * getRowLength of the poles.
     */
    NurbsSurface(const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>& weights,
        const RangedArray<double>& uKnots, const RangedArray<double>& vKnots, const RangedArray<int>& uMultiplicities,
        const RangedArray<int>& vMultiplicities, const int uDegree, const int vDegree, const BOOLEAN uPeriodic = FALSE,
        const BOOLEAN vPeriodic = FALSE);

    /** Returns true if an evaluation representation is attached. */
    BOOLEAN hasAlternateEvaluation() const { return alternateEvaluationRef != NULL; }

    /** Returns the current evaluation representation descriptor (may be null). */
    AlternateSurfaceEvaluation* getAlternateEvaluation() const { return alternateEvaluationRef; }

    /**
     * Sets a new evaluation representation.
     * Validates descriptor data and ensures no circular references.
     */
    void setAlternateEvaluation(AlternateSurfaceEvaluation* value);

    /** Removes the evaluation representation. */
    void clearAlternateEvaluation() { alternateEvaluationRef = NULL; }

    /**
     * Exchanges the u and v parametric directions on
     * this BSpline surface.
     * As a consequence:
     * - the poles and weights tables are transposed,
     * - the knots and multiplicities tables are exchanged,
     * - degrees of continuity, and rational, periodic and
     * uniform characteristics are exchanged, and
     * - the orientation of the surface is inverted.
     */
    void exchangeUV();

    /**
     * Sets the surface U periodic.
     * Modifies this surface to be periodic in the U
     * parametric direction.
     * To become periodic in a given parametric direction a
     * surface must be closed in that parametric direction,
     * and the knot sequence relative to that direction must be periodic.
     * To generate this periodic sequence of knots, the
     * functions getFirstUKnotIndex and getLastUKnotIndex are used to
     * compute I1 and I2. These are the indexes, in the
     * knot array associated with the given parametric
     * direction, of the knots that correspond to the first and
     * last parameters of this BSpline surface in the given
     * parametric direction. Hence the period is:
     * getKnots(I1) - getKnots(I2)
     * As a result, the knots and poles tables are modified.
     * Exceptions
     * InvalidBSplineException if the surface is not
     * closed in the given parametric direction.
     */
    void setUPeriodic();

    /**
     * Sets the surface V periodic.
     * Modifies this surface to be periodic in the V
     * parametric direction.
     * To become periodic in a given parametric direction a
     * surface must be closed in that parametric direction,
     * and the knot sequence relative to that direction must be periodic.
     * To generate this periodic sequence of knots, the
     * functions getFirstVKnotIndex and getLastVKnotIndex are used to
     * compute I1 and I2. These are the indexes, in the
     * knot array associated with the given parametric
     * direction, of the knots that correspond to the first and
     * last parameters of this BSpline surface in the given
     * parametric direction. Hence the period is:
     * getKnots(I1) - getKnots(I2)
     * As a result, the knots and poles tables are modified.
     * Exceptions
     * InvalidBSplineException if the surface is not
     * closed in the given parametric direction.
     */
    void setVPeriodic();

    /**
     * returns the parameter normalized within
     * the period if the surface is periodic : otherwise
     * does not do anything
     */
    void normalizeParameters(double& uParameter, double& vParameter) const;

    /**
     * Assigns the knot of index value in the knots table in
     * the corresponding parametric direction to be the
     * origin of this periodic BSpline surface. As a
     * consequence, the knots and poles tables are modified.
     * Exceptions
     * NoSuchElementException if this BSpline surface is
     * not periodic in the given parametric direction.
     * IndexOutOfBoundsException if value is outside the
     * bounds of the knots table in the given parametric direction.
     */
    void setUOrigin(const int value);

    /**
     * Assigns the knot of index value in the knots table in
     * the corresponding parametric direction to be the
     * origin of this periodic BSpline surface. As a
     * consequence, the knots and poles tables are modified.
     * Exceptions
     * NoSuchElementException if this BSpline surface is
     * not periodic in the given parametric direction.
     * IndexOutOfBoundsException if value is outside the
     * bounds of the knots table in the given parametric direction.
     */
    void setVOrigin(const int value);

    /**
     * Sets the surface U not periodic.
     * Changes this BSpline surface into a non-periodic
     * surface along U direction.
     * If this surface is already non-periodic, it is not modified.
     * Note: the poles and knots tables are modified.
     */
    void setUNotPeriodic();

    /**
     * Sets the surface V not periodic.
     * Changes this BSpline surface into a non-periodic
     * surface along V direction.
     * If this surface is already non-periodic, it is not modified.
     * Note: the poles and knots tables are modified.
     */
    void setVNotPeriodic();

    /**
     * Changes the orientation of this BSpline surface in the
     * U parametric direction. The bounds of the
     * surface are not changed but the given parametric
     * direction is reversed. Hence the orientation of the
     * surface is reversed.
     * The knots and poles tables are modified.
     */
    void reverseU();

    /**
     * Changes the orientation of this BSpline surface in the
     * V parametric direction. The bounds of the
     * surface are not changed but the given parametric
     * direction is reversed. Hence the orientation of the
     * surface is reversed.
     * The knots and poles tables are modified.
     */
    void reverseV();

    /**
     * Computes the u parameter on the modified
     * surface, produced by reversing its U parametric
     * direction, for the point of u parameter U, on this BSpline surface.
     * For a BSpline surface, these functions return respectively:
     * - UFirst + ULast - U,
     * where UFirst, ULast are
     * the values of the first and last parameters of this
     * BSpline surface, in the u parametric directions.
     */
    double getUReversedParameter(const double uParameter) const;

    /**
     * Computes the v parameter on the modified
     * surface, produced by reversing its V parametric
     * direction, for the point of v parameter V on this BSpline surface.
     * For a BSpline surface, these functions return respectively:
     * - VFirst + VLast - V,
     * VFirst and VLast are
     * the values of the first and last parameters of this
     * BSpline surface, in the v pametric directions.
     */
    double getVReversedParameter(const double vParameter) const;

    /**
     * Increases the degrees of this BSpline surface to
     * uDegree and vDegree in the u and v parametric
     * directions respectively. As a result, the tables of poles,
     * weights and multiplicities are modified. The tables of
     * knots is not changed.
     * Note: Nothing is done in a parametric direction if the
     * given degree is equal to its current degree.
     * Exceptions
     * InvalidBSplineException if uDegree or
     * vDegree is less than the current degree, or greater than
     * NurbsSurface::getMaximumDegree().
     */
    void increaseDegree(const int uDegree, const int vDegree);

    /**
     * Inserts into the knots table for the U
     * parametric direction of this BSpline surface:
     * - the values of the array knots, with their respective
     * multiplicities, multiplicities.
     * If the knot value to insert already exists in the table, its multiplicity is:
     * - increased by M, if add is true (the default), or
     * - increased to M, if add is false.
     * The tolerance criterion used to check the equality of
     * the knots is the larger of the values parametricTolerance and
     * double::Epsilon(val), where val is the knot value to be inserted.
     * Warning
     * - If a given multiplicity coefficient is null, or negative, nothing is done.
     * - The new multiplicity of a knot is limited to the degree of this BSpline surface in the
     * corresponding parametric direction.
     * Exceptions
     * InvalidBSplineException if a knot value to
     * insert is outside the bounds of this BSpline surface in
     * the specified parametric direction. The comparison
     * uses the precision criterion parametricTolerance.
     */
    void insertUKnots(const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
        const double parametricTolerance = 0.0, const BOOLEAN addMultiplicities = TRUE);

    /**
     * Inserts into the knots table for the V
     * parametric direction of this BSpline surface:
     * - the values of the array knots, with their respective
     * multiplicities, multiplicities.
     * If the knot value to insert already exists in the table, its multiplicity is:
     * - increased by M, if add is true (the default), or
     * - increased to M, if add is false.
     * The tolerance criterion used to check the equality of
     * the knots is the larger of the values parametricTolerance and
     * double::Epsilon(val), where val is the knot value to be inserted.
     * Warning
     * - If a given multiplicity coefficient is null, or negative, nothing is done.
     * - The new multiplicity of a knot is limited to the degree of this BSpline surface in the
     * corresponding parametric direction.
     * Exceptions
     * InvalidBSplineException if a knot value to
     * insert is outside the bounds of this BSpline surface in
     * the specified parametric direction. The comparison
     * uses the precision criterion parametricTolerance.
     */
    void insertVKnots(const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
        const double parametricTolerance = 0.0, const BOOLEAN addMultiplicities = TRUE);

    /**
     * Reduces to M the multiplicity of the knot of index
     * index in the U parametric direction. If M is 0, the knot is removed.
     * With a modification of this type, the table of poles is also modified.
     * Two different algorithms are used systematically to
     * compute the new poles of the surface. For each
     * pole, the distance between the pole calculated
     * using the first algorithm and the same pole
     * calculated using the second algorithm, is checked. If
     * this distance is less than tolerance it ensures that
     * the surface is not modified by more than tolerance.
     * Under these conditions, the function returns true;
     * otherwise, it returns false.
     * A low tolerance prevents modification of the
     * surface. A high tolerance "smoothes" the surface.
     * Exceptions
     * IndexOutOfBoundsException if index is outside the
     * bounds of the knots table of this BSpline surface.
     */
    BOOLEAN removeUKnot(const int index, const int multiplicity, const double tolerance);

    /**
     * Reduces to M the multiplicity of the knot of index
     * index in the V parametric direction. If M is 0, the knot is removed.
     * With a modification of this type, the table of poles is also modified.
     * Two different algorithms are used systematically to
     * compute the new poles of the surface. For each
     * pole, the distance between the pole calculated
     * using the first algorithm and the same pole
     * calculated using the second algorithm, is checked. If
     * this distance is less than tolerance it ensures that
     * the surface is not modified by more than tolerance.
     * Under these conditions, the function returns true;
     * otherwise, it returns false.
     * A low tolerance prevents modification of the
     * surface. A high tolerance "smoothes" the surface.
     * Exceptions
     * IndexOutOfBoundsException if index is outside the
     * bounds of the knots table of this BSpline surface.
     */
    BOOLEAN removeVKnot(const int index, const int multiplicity, const double tolerance);

    /**
     * Increases the multiplicity of the knot of range uIndex
     * in the UKnots sequence.
     * M is the new multiplicity. M must be greater than the
     * previous multiplicity and lower or equal to the degree
     * of the surface in the U parametric direction.
     * Raised if M is not in the range [1, UDegree]
     *
     * Raised if uIndex is not in the range [getFirstUKnotIndex,
     * getLastUKnotIndex] given by the methods with the same name.
     */
    void increaseUMultiplicity(const int uIndex, const int multiplicity);

    /**
     * Increases until order M the multiplicity of the set of knots
     * firstKnotIndex,...., lastKnotIndex in the U direction. This method can be used
     * to make a B_spline surface into a PiecewiseBezier B_spline
     * surface.
     * If <me> was uniform, it can become non uniform.
     *
     * Raised if firstKnotIndex or lastKnotIndex is out of the range [getFirstUKnotIndex,
     * getLastUKnotIndex].
     *
     * M should be greater than the previous multiplicity of the
     * all the knots firstKnotIndex,..., lastKnotIndex and lower or equal to the
     * Degree of the surface in the U parametric direction.
     */
    void increaseUMultiplicity(const int firstKnotIndex, const int lastKnotIndex, const int multiplicity);

    /**
     * Increments the multiplicity of the consecutives uknots firstKnotIndex..lastKnotIndex
     * by step. The multiplicity of each knot firstKnotIndex,.....,lastKnotIndex must be
     * lower or equal to the UDegree of the B_spline.
     *
     * Raised if firstKnotIndex or lastKnotIndex is not in the range
     * [getFirstUKnotIndex, getLastUKnotIndex]
     *
     * Raised if one knot has a multiplicity greater than UDegree.
     */
    void incrementUMultiplicity(const int firstKnotIndex, const int lastKnotIndex, const int step);

    /**
     * Increases the multiplicity of a knot in the V direction.
     * M is the new multiplicity.
     *
     * M should be greater than the previous multiplicity and lower
     * than the degree of the surface in the V parametric direction.
     *
     * Raised if vIndex is not in the range [getFirstVKnotIndex,
     * getLastVKnotIndex] given by the methods with the same name.
     */
    void increaseVMultiplicity(const int vIndex, const int multiplicity);

    /**
     * Increases until order M the multiplicity of the set of knots
     * firstKnotIndex,...., lastKnotIndex in the V direction. This method can be used to
     * make a BSplineSurface into a PiecewiseBezier B_spline
     * surface. If <me> was uniform, it can become non-uniform.
     *
     * Raised if firstKnotIndex or lastKnotIndex is out of the range [getFirstVKnotIndex,
     * getLastVKnotIndex] given by the methods with the same name.
     *
     * M should be greater than the previous multiplicity of the
     * all the knots firstKnotIndex,..., lastKnotIndex and lower or equal to the
     * Degree of the surface in the V parametric direction.
     */
    void increaseVMultiplicity(const int firstKnotIndex, const int lastKnotIndex, const int multiplicity);

    /**
     * Increments the multiplicity of the consecutives vknots firstKnotIndex..lastKnotIndex
     * by step. The multiplicity of each knot firstKnotIndex,.....,lastKnotIndex must be
     * lower or equal to the VDegree of the B_spline.
     *
     * Raised if firstKnotIndex or lastKnotIndex is not in the range
     * [getFirstVKnotIndex, getLastVKnotIndex]
     *
     * Raised if one knot has a multiplicity greater than VDegree.
     */
    void incrementVMultiplicity(const int firstKnotIndex, const int lastKnotIndex, const int step);

    /**
     * Inserts a knot value in the sequence of UKnots. If U is a knot
     * value this method increases the multiplicity of the knot if the
     * previous multiplicity was lower than M else it does nothing. The
     * tolerance criterion is parametricTolerance. parametricTolerance
     * should be greater or equal than Resolution from the linear algebra package.
     *
     * Raised if U is out of the bounds [U1, U2] given by the methods
     * Bounds, the criterion parametricTolerance is used.
     * Raised if M is not in the range [1, UDegree].
     */
    void insertUKnot(const double uParameter, const int multiplicity, const double parametricTolerance,
        const BOOLEAN addMultiplicities = TRUE);

    /**
     * Inserts a knot value in the sequence of VKnots. If V is a knot
     * value this method increases the multiplicity of the knot if the
     * previous multiplicity was lower than M otherwise it does nothing.
     * The tolerance criterion is parametricTolerance.
     * parametricTolerance should be greater or equal than Resolution
     * from the linear algebra package.
     *
     * raises if V is out of the Bounds [V1, V2] given by the methods
     * Bounds, the criterion parametricTolerance is used.
     * raises if M is not in the range [1, VDegree].
     */
    void insertVKnot(const double vParameter, const int multiplicity, const double parametricTolerance,
        const BOOLEAN addMultiplicities = TRUE);

    /**
     * Segments the surface between U1 and U2 in the U-Direction.
     * between V1 and V2 in the V-Direction.
     * The control points are modified, the first and the last point
     * are not the same.
     *
     * Parameters uTolerance, vTolerance define the possible proximity along the corresponding
     * direction of the segment boundaries and B-spline knots to treat them as equal.
     * A zero tolerance still merges knots within machine precision in that direction.
     *
     * Warnings :
     * Even if <me> is not closed it can become closed after the
     * segmentation for example if U1 or U2 are out of the bounds
     * of the surface <me> or if the surface makes loop.
     * raises if U2 < U1 or V2 < V1.
     * InvalidNurbsSegmentException if U2 - U1 exceeds the uperiod for uperiodic surfaces.
     * i.e. ((U2 - U1) - UPeriod) > NurbsTolerances::PARAMETRIC_CONFUSION.
     * InvalidNurbsSegmentException if V2 - V1 exceeds the vperiod for vperiodic surfaces.
     * i.e. ((V2 - V1) - VPeriod) > NurbsTolerances::PARAMETRIC_CONFUSION).
     * The knots of a periodic direction are in the period of U1 or V1.
     */
    void segment(const double uFirstParameter, const double uLastParameter, const double vFirstParameter,
        const double vLastParameter, const double uTolerance = NurbsTolerances::PARAMETRIC_CONFUSION,
        const double vTolerance = NurbsTolerances::PARAMETRIC_CONFUSION);

    /**
     * Segments the surface between U1 and U2 in the U-Direction.
     * between V1 and V2 in the V-Direction.
     *
     * same as Segment but do nothing if U1 and U2 (resp. V1 and V2) are
     * equal to the bounds in U (resp. in V) of <me>.
     * For example, if <me> is periodic in V, it will be always periodic
     * in V after the segmentation if the bounds in V are unchanged
     *
     * Parameters uTolerance, vTolerance define the possible proximity along the corresponding
     * direction of the segment boundaries and B-spline knots to treat them as equal.
     * A zero tolerance still merges knots within machine precision in that direction.
     *
     * Warnings :
     * Even if <me> is not closed it can become closed after the
     * segmentation for example if U1 or U2 are out of the bounds
     * of the surface <me> or if the surface makes loop.
     * raises if U2 < U1 or V2 < V1.
     * InvalidNurbsSegmentException if U2 - U1 exceeds the uperiod for uperiodic surfaces.
     * i.e. ((U2 - U1) - UPeriod) > NurbsTolerances::PARAMETRIC_CONFUSION.
     * InvalidNurbsSegmentException if V2 - V1 exceeds the vperiod for vperiodic surfaces.
     * i.e. ((V2 - V1) - VPeriod) > NurbsTolerances::PARAMETRIC_CONFUSION).
     */
    void checkAndSegment(const double uFirstParameter, const double uLastParameter, const double vFirstParameter,
        const double vLastParameter, const double uTolerance = NurbsTolerances::PARAMETRIC_CONFUSION,
        const double vTolerance = NurbsTolerances::PARAMETRIC_CONFUSION);

    /**
     * Substitutes the UKnots of range uIndex with K.
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUKnots
     *
     * Raised if K >= getUKnots(uIndex+1) or K <= getUKnots(uIndex-1)
     */
    void setUKnot(const int uIndex, const double knot);

    /**
     * Changes all the U-knots of the surface.
     * The multiplicity of the knots are not modified.
     *
     * Raised if there is an index such that UK (Index+1) <= UK (Index).
     *
     * Raised if UK.lower() < 1 or UK.upper() > getNumberOfUKnots
     */
    void setUKnots(const RangedArray<double>& value);

    /**
     * Changes the value of the UKnots of range uIndex and
     * increases its multiplicity.
     *
     * Raised if uIndex is not in the range [getFirstUKnotIndex,
     * getLastUKnotIndex] given by the methods with the same name.
     *
     * Raised if K >= getUKnots(uIndex+1) or K <= getUKnots(uIndex-1)
     * M must be lower than UDegree and greater than the previous
     * multiplicity of the knot of range uIndex.
     */
    void setUKnot(const int uIndex, const double knot, const int multiplicity);

    /**
     * Substitutes the VKnots of range vIndex with K.
     *
     * Raised if vIndex < 1 or vIndex > getNumberOfVKnots
     *
     * Raised if K >= getVKnots(vIndex+1) or K <= getVKnots(vIndex-1)
     */
    void setVKnot(const int vIndex, const double knot);

    /**
     * Changes all the V-knots of the surface.
     * The multiplicity of the knots are not modified.
     *
     * Raised if there is an index such that VK (Index+1) <= VK (Index).
     *
     * Raised if VK.lower() < 1 or VK.upper() > getNumberOfVKnots
     */
    void setVKnots(const RangedArray<double>& value);

    /**
     * Changes the value of the VKnots of range vIndex and increases
     * its multiplicity.
     *
     * Raised if vIndex is not in the range [getFirstVKnotIndex,
     * getLastVKnotIndex] given by the methods with the same name.
     *
     * Raised if K >= getVKnots(vIndex+1) or K <= getVKnots(vIndex-1)
     * M must be lower than VDegree and greater than the previous
     * multiplicity of the knot of range vIndex.
     */
    void setVKnot(const int vIndex, const double knot, const int multiplicity);

    /**
     * Locates the parametric value U in the sequence of UKnots.
     * If "withKnotRepetition" is True we consider the knot's
     * representation with repetition of multiple knot value,
     * otherwise we consider the knot's representation with
     * no repetition of multiple knot values.
     * UKnots (I1) <= U <= UKnots (I2)
     * . if I1 = I2 U is a knot value (the tolerance criterion
     * parametricTolerance is used).
     * . if I1 < 1 => U < getUKnots(1) - fabs(parametricTolerance)
     * . if I2 > getNumberOfUKnots => U > getUKnots(getNumberOfUKnots)+fabs(parametricTolerance)
     */
    void locateUParameter(const double uParameter, const double parametricTolerance, int& firstKnotIndex,
        int& lastKnotIndex, const BOOLEAN withKnotRepetition = FALSE) const;

    /**
     * Locates the parametric value V in the sequence of knots.
     * If "withKnotRepetition" is True we consider the knot's
     * representation with repetition of multiple knot value,
     * otherwise we consider the knot's representation with
     * no repetition of multiple knot values.
     * VKnots (I1) <= V <= VKnots (I2)
     * . if I1 = I2 V is a knot value (the tolerance criterion
     * parametricTolerance is used).
     * . if I1 < 1 => V < getVKnots(1) - fabs(parametricTolerance)
     * . if I2 > getNumberOfVKnots => V > getVKnots(getNumberOfVKnots)+fabs(parametricTolerance)
     * poles insertion and removing
     * The following methods are available only if the surface
     * is Uniform or QuasiUniform in the considered direction
     * The knot repartition is modified.
     */
    void locateVParameter(const double vParameter, const double parametricTolerance, int& firstKnotIndex,
        int& lastKnotIndex, const BOOLEAN withKnotRepetition = FALSE) const;

    /**
     * Substitutes the pole of range (uIndex, vIndex) with P.
     * If the surface is rational the weight of range (uIndex, vIndex)
     * is not modified.
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUPoles or vIndex < 1 or
     * vIndex > getNumberOfVPoles.
     */
    void setPole(const int uIndex, const int vIndex, const Vector3Dd& point);

    /**
     * Substitutes the pole and the weight of range (uIndex, vIndex)
     * with P and W.
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUPoles or vIndex < 1 or
     * vIndex > getNumberOfVPoles.
     * Raised if weight <= Resolution from the linear algebra package.
     */
    void setPole(const int uIndex, const int vIndex, const Vector3Dd& point, const double weight);

    /**
     * Changes a column of poles or a part of this column.
     * Raised if Vindex < 1 or vIndex > getNumberOfVPoles.
     *
     * Raised if linePoles.getLower() < 1 or linePoles.getUpper() > getNumberOfUPoles.
     */
    void setPoleColumn(const int vIndex, const RangedArray<Vector3Dd>& linePoles);

    /**
     * Changes a column of poles or a part of this column with the
     * corresponding weights. If the surface was rational it can
     * become non rational. If the surface was non rational it can
     * become rational.
     * Raised if Vindex < 1 or vIndex > getNumberOfVPoles.
     *
     * Raised if linePoles.getLower() < 1 or linePoles.getUpper() > getNumberOfUPoles
     * Raised if the bounds of lineWeights are not the same as the
     * bounds of linePoles.
     * Raised if one of the weight value of lineWeights is lower or
     * equal to Resolution from the linear algebra package.
     */
    void setPoleColumn(
        const int vIndex, const RangedArray<Vector3Dd>& linePoles, const RangedArray<double>& lineWeights);

    /**
     * Changes a row of poles or a part of this row with the
     * corresponding weights. If the surface was rational it can
     * become non rational. If the surface was non rational it can
     * become rational.
     * Raised if Uindex < 1 or uIndex > getNumberOfUPoles.
     *
     * Raised if linePoles.getLower() < 1 or linePoles.getUpper() > getNumberOfVPoles
     * raises if the bounds of lineWeights are not the same as the
     * bounds of linePoles.
     * Raised if one of the weight value of lineWeights is lower or
     * equal to Resolution from the linear algebra package.
     */
    void setPoleRow(const int uIndex, const RangedArray<Vector3Dd>& linePoles, const RangedArray<double>& lineWeights);

    /**
     * Changes a row of poles or a part of this row.
     * Raised if Uindex < 1 or uIndex > getNumberOfUPoles.
     *
     * Raised if linePoles.getLower() < 1 or linePoles.getUpper() > getNumberOfVPoles.
     */
    void setPoleRow(const int uIndex, const RangedArray<Vector3Dd>& linePoles);

    /**
     * Changes the weight of the pole of range uIndex, vIndex.
     * If the surface was non rational it can become rational.
     * If the surface was rational it can become non rational.
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUPoles or vIndex < 1 or
     * vIndex > getNumberOfVPoles
     *
     * Raised if weight is lower or equal to Resolution from
     * the linear algebra package
     */
    void setWeight(const int uIndex, const int vIndex, const double weight);

    /**
     * Changes a column of weights of a part of this column.
     *
     * Raised if vIndex < 1 or vIndex > getNumberOfVPoles
     *
     * Raised if lineWeights.getLower() < 1 or
     * lineWeights.getUpper() > getNumberOfUPoles.
     * Raised if a weight value is lower or equal to Resolution
     * from the linear algebra package.
     */
    void setWeightColumn(const int vIndex, const RangedArray<double>& lineWeights);

    /**
     * Changes a row of weights or a part of this row.
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUPoles
     *
     * Raised if lineWeights.getLower() < 1 or
     * lineWeights.getUpper() > getNumberOfVPoles.
     * Raised if a weight value is lower or equal to Resolution
     * from the linear algebra package.
     */
    void setWeightRow(const int uIndex, const RangedArray<double>& lineWeights);

    /**
     * Move a point with parameter U and V to P.
     * given u,v as parameters) to reach a new position
     * uFirstPole, uLastPole, vFirstPole, vLastPole:
     * indicates the poles which can be moved
     * if Problem in BSplineBasis calculation, no change
     * for the curve and
     * uFirstModifiedPole, vLastModifiedPole = 0
     * vFirstModifiedPole, vLastModifiedPole = 0
     *
     * Raised if uFirstPole < uLastPole or vFirstPole < vLastPole or
     * uFirstPole < 1 || uFirstPole > getNumberOfUPoles or
     * uLastPole < 1 || uLastPole > getNumberOfUPoles
     * vFirstPole < 1 || vFirstPole > getNumberOfVPoles or
     * vLastPole < 1 || vLastPole > getNumberOfVPoles
     * characteristics of the surface
     */
    void movePoint(const double uParameter, const double vParameter, const Vector3Dd& point, const int uFirstPole,
        const int uLastPole, const int vFirstPole, const int vLastPole, int& uFirstModifiedPole, int& uLastModifiedPole,
        int& vFirstModifiedPole, int& vLastModifiedPole);

    /**
     * Returns true if the first control points row and the last
     * control points row are identical. The tolerance criterion
     * is Resolution from the linear algebra package.
     */
    BOOLEAN isUClosed() const;

    /**
     * Returns true if the first control points column and the
     * last last control points column are identical.
     * The tolerance criterion is Resolution from the linear algebra package.
     */
    BOOLEAN isVClosed() const;

    /**
     * Returns True if the order of continuity of the surface in the
     * U direction is N.
     * Raised if N < 0.
     */
    BOOLEAN hasUContinuityOrder(const int order) const;

    /**
     * Returns True if the order of continuity of the surface
     * in the V direction is N.
     * Raised if N < 0.
     */
    BOOLEAN hasVContinuityOrder(const int order) const;

    /**
     * Returns True if the surface is closed in the U direction
     * and if the B-spline has been turned into a periodic surface
     * using the function setUPeriodic.
     */
    BOOLEAN isUPeriodic() const;

    /**
     * Returns False if for each row of weights all the weights
     * are identical.
     * The tolerance criterion is resolution from the linear algebra package.
     * Example :
     * |1.0, 1.0, 1.0|
     * if Weights =  |0.5, 0.5, 0.5|   returns False
     * |2.0, 2.0, 2.0|
     */
    BOOLEAN isURational() const;

    /**
     * Returns True if the surface is closed in the V direction
     * and if the B-spline has been turned into a periodic
     * surface using the function setVPeriodic.
     */
    BOOLEAN isVPeriodic() const;

    /**
     * Returns False if for each column of weights all the weights
     * are identical.
     * The tolerance criterion is resolution from the linear algebra package.
     * Examples :
     * |1.0, 2.0, 0.5|
     * if Weights =  |1.0, 2.0, 0.5|   returns False
     * |1.0, 2.0, 0.5|
     */
    BOOLEAN isVRational() const;

    /**
     * Returns the parametric bounds of the surface.
     * Warnings :
     * These parametric values are the bounds of the array of
     * knots UKnots and VKnots only if the first knots and the
     * last knots have a multiplicity equal to UDegree + 1 or
     * VDegree + 1
     */
    void computeBounds(
        double& uFirstParameter, double& uLastParameter, double& vFirstParameter, double& vLastParameter) const;

    /**
     * Returns the continuity of the surface :
     * C0 : only geometric continuity,
     * C1 : continuity of the first derivative all along the Surface,
     * C2 : continuity of the second derivative all along the Surface,
     * C3 : continuity of the third derivative all along the Surface,
     * CN : the order of continuity is infinite.
     * A B-spline surface is infinitely continuously differentiable
     * for the couple of parameters U, V such that U != getUKnots(i)
     * and V != getVKnots(i). The continuity of the surface at a knot
     * value depends on the multiplicity of this knot.
     * Example :
     * If the surface is C1 in the V direction and C2 in the U
     * direction this function returns Shape = C1.
     */
    ContinuityOrder getContinuity() const;

    /**
     * Computes the Index of the UKnots which gives the first
     * parametric value of the surface in the U direction.
     * The UIso curve corresponding to this value is a
     * boundary curve of the surface.
     */
    int getFirstUKnotIndex() const;

    /**
     * Computes the Index of the VKnots which gives the
     * first parametric value of the surface in the V direction.
     * The VIso curve corresponding to this knot is a boundary
     * curve of the surface.
     */
    int getFirstVKnotIndex() const;

    /**
     * Computes the Index of the UKnots which gives the
     * last parametric value of the surface in the U direction.
     * The UIso curve corresponding to this knot is a boundary
     * curve of the surface.
     */
    int getLastUKnotIndex() const;

    /**
     * Computes the Index of the VKnots which gives the
     * last parametric value of the surface in the V direction.
     * The VIso curve corresponding to this knot is a
     * boundary curve of the surface.
     */
    int getLastVKnotIndex() const;

    /** Returns the number of knots in the U direction. */
    int getNumberOfUKnots() const;

    /** Returns number of poles in the U direction. */
    int getNumberOfUPoles() const;

    /** Returns the number of knots in the V direction. */
    int getNumberOfVKnots() const;

    /** Returns the number of poles in the V direction. */
    int getNumberOfVPoles() const;

    /**
     * Returns the pole of range (uIndex, vIndex).
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUPoles or vIndex < 1 or
     * vIndex > getNumberOfVPoles.
     */
    const Vector3Dd& getPole(const int uIndex, const int vIndex) const;

    /** Returns the poles of the B-spline surface. */
    const RangedArray2D<Vector3Dd>& getPoles() const;

    /**
     * Returns the degree of the normalized B-splines Ni,n in the U
     * direction.
     */
    int getUDegree() const;

    /**
     * Returns the Knot value of range uIndex.
     * Raised if uIndex < 1 or uIndex > getNumberOfUKnots
     */
    double getUKnot(const int uIndex) const;

    /**
     * Returns NonUniform or Uniform or QuasiUniform or
     * PiecewiseBezier. If all the knots differ by a
     * positive constant from the preceding knot in the U
     * direction the B-spline surface can be :
     * - Uniform if all the knots are of multiplicity 1,
     * - QuasiUniform if all the knots are of multiplicity 1
     * except for the first and last knot which are of
     * multiplicity Degree + 1,
     * - PiecewiseBezier if the first and last knots have
     * multiplicity Degree + 1 and if interior knots have
     * multiplicity Degree
     * otherwise the surface is non uniform in the U direction
     * The tolerance criterion is Resolution from the linear algebra package.
     */
    BSplineKnotDistribution getUKnotDistribution() const;

    /** Returns the knots in the U direction. */
    const RangedArray<double>& getUKnots() const;

    /**
     * Returns the uknots sequence.
     * In this sequence the knots with a multiplicity greater than 1
     * are repeated.
     * Example :
     * Ku = {k1, k1, k1, k2, k3, k3, k4, k4, k4}
     */
    const RangedArray<double>& getUKnotSequence() const;

    /**
     * Returns the multiplicity value of knot of range uIndex in
     * the u direction.
     * Raised if uIndex < 1 or uIndex > getNumberOfUKnots.
     */
    int getUMultiplicity(const int uIndex) const;

    /** Returns the multiplicities of the knots in the U direction. */
    const RangedArray<int>& getUMultiplicities() const;

    /**
     * Returns the degree of the normalized B-splines Ni,d in the
     * V direction.
     */
    int getVDegree() const;

    /**
     * Returns the Knot value of range vIndex.
     * Raised if vIndex < 1 or vIndex > getNumberOfVKnots
     */
    double getVKnot(const int vIndex) const;

    /**
     * Returns NonUniform or Uniform or QuasiUniform or
     * PiecewiseBezier. If all the knots differ by a positive
     * constant from the preceding knot in the V direction the
     * B-spline surface can be :
     * - Uniform if all the knots are of multiplicity 1,
     * - QuasiUniform if all the knots are of multiplicity 1
     * except for the first and last knot which are of
     * multiplicity Degree + 1,
     * - PiecewiseBezier if the first and last knots have
     * multiplicity Degree + 1 and if interior knots have
     * multiplicity Degree
     * otherwise the surface is non uniform in the V direction.
     * The tolerance criterion is Resolution from the linear algebra package.
     */
    BSplineKnotDistribution getVKnotDistribution() const;

    /** Returns the knots in the V direction. */
    const RangedArray<double>& getVKnots() const;

    /**
     * Returns the vknots sequence.
     * In this sequence the knots with a multiplicity greater than 1
     * are repeated.
     * Example :
     * Ku = {k1, k1, k1, k2, k3, k3, k4, k4, k4}
     */
    const RangedArray<double>& getVKnotSequence() const;

    /**
     * Returns the multiplicity value of knot of range vIndex in
     * the v direction.
     * Raised if vIndex < 1 or vIndex > getNumberOfVKnots
     */
    int getVMultiplicity(const int vIndex) const;

    /** Returns the multiplicities of the knots in the V direction. */
    const RangedArray<int>& getVMultiplicities() const;

    /**
     * Returns the weight value of range uIndex, vIndex.
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUPoles or vIndex < 1
     * or vIndex > getNumberOfVPoles.
     */
    double getWeight(const int uIndex, const int vIndex) const;

    /**
     * Returns a const reference to the weights array.
     * For rational surfaces: the internal owning weights array.
     * For non-rational surfaces: a non-owning view of unit weights from BSplineSurfaceAlgorithms.
     * The array is always sized to match getNumberOfUPoles() x getNumberOfVPoles().
     * @warning Do NOT modify elements through the returned reference.
     */
    const RangedArray2D<double>& getWeightsArray() const { return data.getWeightsArray(); }

    /**
     * Returns the weights of the B-spline surface.
     * value and derivatives computation
     */
    const RangedArray2D<double>* getWeights() const;

    /**
     * Computes the point of parameter (U, V) on the surface.
     * Raises an exception on failure.
     */
    Vector3Dd evaluatePoint(const double uParameter, const double vParameter) const;

    /**
     * Computes the point and first partial derivatives at (U, V).
     * Raises an exception if the surface continuity is not C1.
     */
    DifferentiableSurface::ValuesUpToFirstDerivative evaluateUpToFirstDerivative(
        const double uParameter, const double vParameter) const;

    /**
     * Computes the point and partial derivatives up to 2nd order at (U, V).
     * Raises an exception if the surface continuity is not C2.
     */
    DifferentiableSurface::ValuesUpToSecondDerivative evaluateUpToSecondDerivative(
        const double uParameter, const double vParameter) const;

    /**
     * Computes the point and partial derivatives up to 3rd order at (U, V).
     * Raises an exception if the surface continuity is not C3.
     */
    DifferentiableSurface::ValuesUpToThirdDerivative evaluateUpToThirdDerivative(
        const double uParameter, const double vParameter) const;

    /**
     * Computes the derivative of order Nu in U and Nv in V at (U, V).
     * Raises an exception on failure.
     *
     * Raised if the continuity of the surface is not CNu in the U
     * direction and CNv in the V direction.
     *
     * Raised if Nu + Nv < 1 or Nu < 0 or Nv < 0.
     *
     * The following functions computes the point for the
     * parametric values (U, V) and the derivatives at
     * this point on the B-spline surface patch delimited
     * with the knots firstUKnotIndex, firstVKnotIndex and the knots lastUKnotIndex,
     * lastVKnotIndex. (U, V) can be out of these parametric bounds
     * but for the computation we only use the definition
     * of the surface between these knots. This method is
     * useful to compute local derivative, if the order of
     * continuity of the whole surface is not greater enough.
     * Inside the parametric knot's domain previously defined
     * the evaluations are the same as if we consider the whole
     * definition of the surface. Of course the evaluations are
     * different outside this parametric domain.
     */
    Vector3Dd evaluateDerivative(const double uParameter, const double vParameter, const int uDerivativeOrder,
        const int vDerivativeOrder) const;

    /** Raised if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex. */
    void computeLocalPoint(const double uParameter, const double vParameter, const int firstUKnotIndex,
        const int lastUKnotIndex, const int firstVKnotIndex, const int lastVKnotIndex, Vector3Dd& point) const;

    /**
     * Raised if the local continuity of the surface is not C1
     * between the knots firstUKnotIndex, lastUKnotIndex and firstVKnotIndex, lastVKnotIndex.
     * Raised if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex.
     */
    void computeLocalUpToFirstDerivative(const double uParameter, const double vParameter, const int firstUKnotIndex,
        const int lastUKnotIndex, const int firstVKnotIndex, const int lastVKnotIndex, Vector3Dd& point,
        Vector3Dd& firstDerivativeU, Vector3Dd& firstDerivativeV) const;

    /**
     * Raised if the local continuity of the surface is not C2
     * between the knots firstUKnotIndex, lastUKnotIndex and firstVKnotIndex, lastVKnotIndex.
     * Raised if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex.
     */
    void computeLocalUpToSecondDerivative(const double uParameter, const double vParameter, const int firstUKnotIndex,
        const int lastUKnotIndex, const int firstVKnotIndex, const int lastVKnotIndex, Vector3Dd& point,
        Vector3Dd& firstDerivativeU, Vector3Dd& firstDerivativeV, Vector3Dd& secondDerivativeU,
        Vector3Dd& secondDerivativeV, Vector3Dd& mixedDerivativeUV) const;

    /**
     * Raised if the local continuity of the surface is not C3
     * between the knots firstUKnotIndex, lastUKnotIndex and firstVKnotIndex, lastVKnotIndex.
     * Raised if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex.
     */
    void computeLocalUpToThirdDerivative(const double uParameter, const double vParameter, const int firstUKnotIndex,
        const int lastUKnotIndex, const int firstVKnotIndex, const int lastVKnotIndex, Vector3Dd& point,
        Vector3Dd& firstDerivativeU, Vector3Dd& firstDerivativeV, Vector3Dd& secondDerivativeU,
        Vector3Dd& secondDerivativeV, Vector3Dd& mixedDerivativeUV, Vector3Dd& thirdDerivativeU,
        Vector3Dd& thirdDerivativeV, Vector3Dd& thirdDerivativeUUV, Vector3Dd& thirdDerivativeUVV) const;

    /**
     * Raised if the local continuity of the surface is not CNu
     * between the knots firstUKnotIndex, lastUKnotIndex and CNv between the knots
     * firstVKnotIndex, lastVKnotIndex.
     * Raised if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex.
     */
    Vector3Dd evaluateLocalDerivative(const double uParameter, const double vParameter, const int firstUKnotIndex,
        const int lastUKnotIndex, const int firstVKnotIndex, const int lastVKnotIndex, const int uDerivativeOrder,
        const int vDerivativeOrder) const;

    /**
     * Computes the point of parameter U, V on the BSpline surface patch
     * defines between the knots UK1 UK2, VK1, VK2. U can be out of the
     * bounds [Knot UK1, Knot UK2] and V can be outof the bounds
     * [Knot VK1, Knot VK2] but for the computation we only use the
     * definition of the surface between these knot values.
     * Raises if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex.
     */
    Vector3Dd evaluateLocalPoint(const double uParameter, const double vParameter, const int firstUKnotIndex,
        const int lastUKnotIndex, const int firstVKnotIndex, const int lastVKnotIndex) const;

    /**
     * Computes the U isoparametric curve.
     * If checkRational=False, no try to make it non-rational.
     */
    /// OWN (return): new curve; the caller deletes it.
    NurbsCurve* getUIsoparametricCurve(const double uParameter, const BOOLEAN checkRational = TRUE) const;

    /**
     * Computes the V isoparametric curve.
     * If checkRational=False, no try to make it non-rational.
     */
    /// OWN (return): new curve; the caller deletes it.
    NurbsCurve* getVIsoparametricCurve(const double vParameter, const BOOLEAN checkRational = TRUE) const;

    /** Multiplies each pole by an affine matrix, with its translation in the last column. */
    void transform(const Matrix4x4d& matrix);

    /**
     * Returns the value of the maximum degree of the normalized
     * B-spline basis functions in the u and v directions.
     */
    static int getMaximumDegree();

    /**
     * Computes two tolerance values for this BSpline
     * surface, based on the given tolerance in 3D space
     * tolerance3D. The tolerances computed are:
     * - uTolerance in the u parametric direction, and
     * - vTolerance in the v parametric direction.
     * If f(u,v) is the equation of this BSpline surface,
     * uTolerance and vTolerance guarantee that :
     * | u1 - u0 | < uTolerance and
     * | v1 - v0 | < vTolerance
     * ====> |f (u1,v1) - f (u0,v0)| < tolerance3D
     */
    void computeParametricTolerance(const double tolerance3D, double& uTolerance, double& vTolerance);

    /** Creates a new object which is a copy of this BSpline surface. */
    /// OWN (return): new object; the caller deletes it. It has the same alternate evaluation, which it does not own.
    NurbsSurface* copy() const;

    /** The same as copy. */
    /// OWN (return): new object; the caller deletes it.
    virtual Geometry* copyGeometry() const;

    /**
     * The box of the poles. It contains the surface in the intervals of its parameters, because the weights are
     * positive; it is not the smallest one. It does not consider the alternate evaluation.
     */
    virtual void getBounds(GeometryBounds& result) const;

    /** The values of getBounds: the three coordinates of the minimum, and the ones of the maximum. */
    /// OWN (return): new array; the caller deletes it.
    virtual double* getMinMax() const;

    /**
     * The boundary representation of the surface, with the deflections of NurbsSurfaceGrid: a solid if the surface has
     * no border, and otherwise a lamina of two sheets. See NurbsSurfaceGrid::createPolyhedralBoundedSolid.
     */
    /// OWN (return): new solid, null when it can not be built; the caller deletes it.
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() const;

    /**
     * The same, with the largest angle that the normal turns between two lines, in radians, and the largest distance to
     * the surface, as a fraction of the diagonal of its box.
     */
    /// OWN (return): new solid, null when it can not be built; the caller deletes it.
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid(
        const double angularDeflection, const double relativeDeflection) const;

    /** There is no intersection of a ray with a NURBS surface yet: always false. */
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const;

private:
    _NurbsSurfaceData data;
    /// BORROW: the caller deletes it, after this object.
    AlternateSurfaceEvaluation* alternateEvaluationRef;
    double uResolution; // see _NurbsSurfaceEvaluation::computeResolution
    double vResolution;
    BOOLEAN resolutionKnown;

    // Not implemented
    NurbsSurface& operator=(const NurbsSurface& other);

    /** Without validation; for copy(). */
    NurbsSurface(const NurbsSurface& other);

    /** Forgets what was known about the surface when its data change. */
    void dataChanged();
};

#endif
