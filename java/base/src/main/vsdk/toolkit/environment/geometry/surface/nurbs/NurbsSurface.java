package vsdk.toolkit.environment.geometry.surface.nurbs;

import java.io.Serial;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArray2D;
import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.environment.geometry.curve.nurbs.InvalidNurbsSegmentException;
import vsdk.toolkit.environment.geometry.curve.nurbs.NurbsCurve;
import vsdk.toolkit.environment.geometry.curve.nurbs.NurbsTolerances;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.surface.Surface;
import vsdk.toolkit.environment.geometry.surface.nurbs._NurbsSurfaceEvaluation.KnotRectangle;
import vsdk.toolkit.environment.geometry.surface.nurbs._NurbsSurfaceModification.Interval;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineBasis;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineCurveAlgorithms;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineKnotDistribution;
import vsdk.toolkit.mathCore.numerics.ContinuityOrder;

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
public class NurbsSurface extends Surface implements BoundedSurface
{
    @SuppressWarnings("FieldNameHidesFieldInSuperclass")
    @Serial private static final long serialVersionUID = 20270101L;

    private _NurbsSurfaceData data;
    private transient AlternateSurfaceEvaluation alternateEvaluationRef = null; // not owned, and not serialized
    private double uResolution = 0.0; // see _NurbsSurfaceEvaluation.computeResolution
    private double vResolution = 0.0;
    private boolean resolutionKnown = false;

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
    public NurbsSurface(RangedArray2D<Vector3Dd> poles, RangedArrayOfDoubles uKnots, RangedArrayOfDoubles vKnots,
        RangedArrayOfInts uMultiplicities, RangedArrayOfInts vMultiplicities, int uDegree, int vDegree,
        boolean uPeriodic, boolean vPeriodic)
    {
        data = new _NurbsSurfaceData(poles, uKnots, vKnots, uMultiplicities, vMultiplicities, uDegree, vDegree,
            uPeriodic, vPeriodic);
    }

    public NurbsSurface(RangedArray2D<Vector3Dd> poles, RangedArrayOfDoubles uKnots, RangedArrayOfDoubles vKnots,
        RangedArrayOfInts uMultiplicities, RangedArrayOfInts vMultiplicities, int uDegree, int vDegree,
        boolean uPeriodic)
    {
        this(poles, uKnots, vKnots, uMultiplicities, vMultiplicities, uDegree, vDegree, uPeriodic, false);
    }

    public NurbsSurface(RangedArray2D<Vector3Dd> poles, RangedArrayOfDoubles uKnots, RangedArrayOfDoubles vKnots,
        RangedArrayOfInts uMultiplicities, RangedArrayOfInts vMultiplicities, int uDegree, int vDegree)
    {
        this(poles, uKnots, vKnots, uMultiplicities, vMultiplicities, uDegree, vDegree, false, false);
    }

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
    public NurbsSurface(RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights, RangedArrayOfDoubles uKnots,
        RangedArrayOfDoubles vKnots, RangedArrayOfInts uMultiplicities, RangedArrayOfInts vMultiplicities, int uDegree,
        int vDegree, boolean uPeriodic, boolean vPeriodic)
    {
        data = new _NurbsSurfaceData(poles, weights, uKnots, vKnots, uMultiplicities, vMultiplicities, uDegree, vDegree,
            uPeriodic, vPeriodic);
    }

    public NurbsSurface(RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights, RangedArrayOfDoubles uKnots,
        RangedArrayOfDoubles vKnots, RangedArrayOfInts uMultiplicities, RangedArrayOfInts vMultiplicities, int uDegree,
        int vDegree, boolean uPeriodic)
    {
        this(poles, weights, uKnots, vKnots, uMultiplicities, vMultiplicities, uDegree, vDegree, uPeriodic, false);
    }

    public NurbsSurface(RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights, RangedArrayOfDoubles uKnots,
        RangedArrayOfDoubles vKnots, RangedArrayOfInts uMultiplicities, RangedArrayOfInts vMultiplicities, int uDegree,
        int vDegree)
    {
        this(poles, weights, uKnots, vKnots, uMultiplicities, vMultiplicities, uDegree, vDegree, false, false);
    }

    /** Returns true if an evaluation representation is attached. */
    public boolean hasAlternateEvaluation()
    {
        return alternateEvaluationRef != null;
    }

    /** Returns the current evaluation representation descriptor (may be null). */
    public AlternateSurfaceEvaluation getAlternateEvaluation()
    {
        return alternateEvaluationRef;
    }

    /**
     * Sets a new evaluation representation.
     * Validates descriptor data and ensures no circular references.
     */
    public void setAlternateEvaluation(AlternateSurfaceEvaluation value)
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
     * Exchanges the u and v parametric directions on
     * this BSpline surface.
     * As a consequence:
     * - the poles and weights tables are transposed,
     * - the knots and multiplicities tables are exchanged,
     * - degrees of continuity, and rational, periodic and
     * uniform characteristics are exchanged, and
     * - the orientation of the surface is inverted.
     */
    public void exchangeUV()
    {
        dataChanged();
        data.exchangeUV();
    }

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
    public void setUPeriodic()
    {
        dataChanged();
        _NurbsSurfaceModification.setPeriodic(data, true);
    }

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
    public void setVPeriodic()
    {
        dataChanged();
        _NurbsSurfaceModification.setPeriodic(data, false);
    }

    /**
     * returns the parameter normalized within
     * the period if the surface is periodic : otherwise
     * does not do anything
     */
    public void normalizeParameters(double[] uParameter, double[] vParameter)
    {
        uParameter[0] = _NurbsSurfaceEvaluation.normalizeParameter(data.getUBasis(), uParameter[0]);
        vParameter[0] = _NurbsSurfaceEvaluation.normalizeParameter(data.getVBasis(), vParameter[0]);
    }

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
    public void setUOrigin(int value)
    {
        _NurbsSurfaceModification.setOrigin(data, true, value);
        dataChanged();
    }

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
    public void setVOrigin(int value)
    {
        _NurbsSurfaceModification.setOrigin(data, false, value);
        dataChanged();
    }

    /**
     * Sets the surface U not periodic.
     * Changes this BSpline surface into a non-periodic
     * surface along U direction.
     * If this surface is already non-periodic, it is not modified.
     * Note: the poles and knots tables are modified.
     */
    public void setUNotPeriodic()
    {
        if (_NurbsSurfaceModification.setNotPeriodic(data, true)) {
            dataChanged();
        }
    }

    /**
     * Sets the surface V not periodic.
     * Changes this BSpline surface into a non-periodic
     * surface along V direction.
     * If this surface is already non-periodic, it is not modified.
     * Note: the poles and knots tables are modified.
     */
    public void setVNotPeriodic()
    {
        if (_NurbsSurfaceModification.setNotPeriodic(data, false)) {
            dataChanged();
        }
    }

    /**
     * Changes the orientation of this BSpline surface in the
     * U parametric direction. The bounds of the
     * surface are not changed but the given parametric
     * direction is reversed. Hence the orientation of the
     * surface is reversed.
     * The knots and poles tables are modified.
     */
    @Override
    public void reverseU()
    {
        dataChanged();
        _NurbsSurfaceModification.reverse(data, true);
    }

    /**
     * Changes the orientation of this BSpline surface in the
     * V parametric direction. The bounds of the
     * surface are not changed but the given parametric
     * direction is reversed. Hence the orientation of the
     * surface is reversed.
     * The knots and poles tables are modified.
     */
    @Override
    public void reverseV()
    {
        dataChanged();
        _NurbsSurfaceModification.reverse(data, false);
    }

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
    @Override
    public double getUReversedParameter(double uParameter)
    {
        return data.getUBasis().getKnots().getFirst() + data.getUBasis().getKnots().getLast() - uParameter;
    }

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
    @Override
    public double getVReversedParameter(double vParameter)
    {
        return data.getVBasis().getKnots().getFirst() + data.getVBasis().getKnots().getLast() - vParameter;
    }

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
     * NurbsSurface.getMaximumDegree().
     */
    public void increaseDegree(int uDegree, int vDegree)
    {
        if (_NurbsSurfaceModification.increaseDegree(data, true, uDegree)) {
            dataChanged();
        }
        if (_NurbsSurfaceModification.increaseDegree(data, false, vDegree)) {
            dataChanged();
        }
    }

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
     * double.Epsilon(val), where val is the knot value to be inserted.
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
    public void insertUKnots(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, double parametricTolerance,
        boolean addMultiplicities)
    {
        if (_NurbsSurfaceModification.insertKnots(data, true, knots, multiplicities, parametricTolerance,
            addMultiplicities)) {
            dataChanged();
        }
    }

    public void insertUKnots(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, double parametricTolerance)
    {
        insertUKnots(knots, multiplicities, parametricTolerance, true);
    }

    public void insertUKnots(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities)
    {
        insertUKnots(knots, multiplicities, 0.0, true);
    }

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
     * double.Epsilon(val), where val is the knot value to be inserted.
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
    public void insertVKnots(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, double parametricTolerance,
        boolean addMultiplicities)
    {
        if (_NurbsSurfaceModification.insertKnots(data, false, knots, multiplicities, parametricTolerance,
            addMultiplicities)) {
            dataChanged();
        }
    }

    public void insertVKnots(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, double parametricTolerance)
    {
        insertVKnots(knots, multiplicities, parametricTolerance, true);
    }

    public void insertVKnots(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities)
    {
        insertVKnots(knots, multiplicities, 0.0, true);
    }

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
    public boolean removeUKnot(int index, int multiplicity, double tolerance)
    {
        boolean[] changed = new boolean[1];
        boolean possible = _NurbsSurfaceModification.removeKnot(data, true, index, multiplicity, tolerance, changed);
        if (changed[0]) {
            dataChanged();
        }
        return possible;
    }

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
    public boolean removeVKnot(int index, int multiplicity, double tolerance)
    {
        boolean[] changed = new boolean[1];
        boolean possible = _NurbsSurfaceModification.removeKnot(data, false, index, multiplicity, tolerance, changed);
        if (changed[0]) {
            dataChanged();
        }
        return possible;
    }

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
    public void increaseUMultiplicity(int uIndex, int multiplicity)
    {
        increaseUMultiplicity(uIndex, uIndex, multiplicity);
    }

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
    public void increaseUMultiplicity(int firstKnotIndex, int lastKnotIndex, int multiplicity)
    {
        data.getUBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(firstKnotIndex, lastKnotIndex);
        RangedArrayOfInts missingMultiplicities = new RangedArrayOfInts(firstKnotIndex, lastKnotIndex);
        for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
            knots.setValue(knotIndex, data.getUBasis().getKnots().getValue(knotIndex));
            missingMultiplicities.setValue(knotIndex, multiplicity - data.getUBasis().getMultiplicities().getValue(
                knotIndex));
        }
        insertUKnots(knots, missingMultiplicities, Math.ulp(1.), true);
    }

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
    public void incrementUMultiplicity(int firstKnotIndex, int lastKnotIndex, int step)
    {
        data.getUBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(firstKnotIndex, lastKnotIndex);
        for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
            knots.setValue(knotIndex, data.getUBasis().getKnots().getValue(knotIndex));
        }
        insertUKnots(knots, RangedArrayOfInts.filled(firstKnotIndex, lastKnotIndex, step), Math.ulp(1.), true);
    }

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
    public void increaseVMultiplicity(int vIndex, int multiplicity)
    {
        increaseVMultiplicity(vIndex, vIndex, multiplicity);
    }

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
    public void increaseVMultiplicity(int firstKnotIndex, int lastKnotIndex, int multiplicity)
    {
        data.getVBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(firstKnotIndex, lastKnotIndex);
        RangedArrayOfInts missingMultiplicities = new RangedArrayOfInts(firstKnotIndex, lastKnotIndex);
        for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
            knots.setValue(knotIndex, data.getVBasis().getKnots().getValue(knotIndex));
            missingMultiplicities.setValue(knotIndex, multiplicity - data.getVBasis().getMultiplicities().getValue(
                knotIndex));
        }
        insertVKnots(knots, missingMultiplicities, Math.ulp(1.), true);
    }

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
    public void incrementVMultiplicity(int firstKnotIndex, int lastKnotIndex, int step)
    {
        data.getVBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(firstKnotIndex, lastKnotIndex);
        for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
            knots.setValue(knotIndex, data.getVBasis().getKnots().getValue(knotIndex));
        }
        insertVKnots(knots, RangedArrayOfInts.filled(firstKnotIndex, lastKnotIndex, step), Math.ulp(1.), true);
    }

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
    public void insertUKnot(double uParameter, int multiplicity, double parametricTolerance, boolean addMultiplicities)
    {
        insertUKnots(RangedArrayOfDoubles.filled(1, 1, uParameter), RangedArrayOfInts.filled(1, 1, multiplicity),
            parametricTolerance, addMultiplicities);
    }

    public void insertUKnot(double uParameter, int multiplicity, double parametricTolerance)
    {
        insertUKnot(uParameter, multiplicity, parametricTolerance, true);
    }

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
    public void insertVKnot(double vParameter, int multiplicity, double parametricTolerance, boolean addMultiplicities)
    {
        insertVKnots(RangedArrayOfDoubles.filled(1, 1, vParameter), RangedArrayOfInts.filled(1, 1, multiplicity),
            parametricTolerance, addMultiplicities);
    }

    public void insertVKnot(double vParameter, int multiplicity, double parametricTolerance)
    {
        insertVKnot(vParameter, multiplicity, parametricTolerance, true);
    }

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
     * i.e. ((U2 - U1) - UPeriod) > NurbsTolerances.PARAMETRIC_CONFUSION.
     * InvalidNurbsSegmentException if V2 - V1 exceeds the vperiod for vperiodic surfaces.
     * i.e. ((V2 - V1) - VPeriod) > NurbsTolerances.PARAMETRIC_CONFUSION).
     * The knots of a periodic direction are in the period of U1 or V1.
     */
    public void segment(double uFirstParameter, double uLastParameter, double vFirstParameter, double vLastParameter,
        double uTolerance, double vTolerance)
    {
        Interval uInterval = makeInterval(uFirstParameter, uLastParameter, uTolerance);
        Interval vInterval = makeInterval(vFirstParameter, vLastParameter, vTolerance);
        dataChanged();
        _NurbsSurfaceModification.segment(data, uInterval, vInterval);
    }

    public void segment(double uFirstParameter, double uLastParameter, double vFirstParameter, double vLastParameter,
        double uTolerance)
    {
        segment(uFirstParameter, uLastParameter, vFirstParameter, vLastParameter, uTolerance,
            NurbsTolerances.PARAMETRIC_CONFUSION);
    }

    public void segment(double uFirstParameter, double uLastParameter, double vFirstParameter, double vLastParameter)
    {
        segment(uFirstParameter, uLastParameter, vFirstParameter, vLastParameter, NurbsTolerances.PARAMETRIC_CONFUSION,
            NurbsTolerances.PARAMETRIC_CONFUSION);
    }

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
     * i.e. ((U2 - U1) - UPeriod) > NurbsTolerances.PARAMETRIC_CONFUSION.
     * InvalidNurbsSegmentException if V2 - V1 exceeds the vperiod for vperiodic surfaces.
     * i.e. ((V2 - V1) - VPeriod) > NurbsTolerances.PARAMETRIC_CONFUSION).
     */
    public void checkAndSegment(double uFirstParameter, double uLastParameter, double vFirstParameter,
        double vLastParameter, double uTolerance, double vTolerance)
    {
        Interval uInterval = makeInterval(uFirstParameter, uLastParameter, uTolerance);
        Interval vInterval = makeInterval(vFirstParameter, vLastParameter, vTolerance);
        dataChanged();
        _NurbsSurfaceModification.segment(data, cutIfNeeded(data.getUBasis(), uInterval), cutIfNeeded(data.getVBasis(),
            vInterval));
    }

    public void checkAndSegment(double uFirstParameter, double uLastParameter, double vFirstParameter,
        double vLastParameter, double uTolerance)
    {
        checkAndSegment(uFirstParameter, uLastParameter, vFirstParameter, vLastParameter, uTolerance,
            NurbsTolerances.PARAMETRIC_CONFUSION);
    }

    public void checkAndSegment(double uFirstParameter, double uLastParameter, double vFirstParameter,
        double vLastParameter)
    {
        checkAndSegment(uFirstParameter, uLastParameter, vFirstParameter, vLastParameter,
            NurbsTolerances.PARAMETRIC_CONFUSION, NurbsTolerances.PARAMETRIC_CONFUSION);
    }

    /**
     * Substitutes the UKnots of range uIndex with K.
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUKnots
     *
     * Raised if K >= getUKnots(uIndex+1) or K <= getUKnots(uIndex-1)
     */
    public void setUKnot(int uIndex, double knot)
    {
        if (data.getBasis(true).setKnot(uIndex, knot)) {
            dataChanged();
        }
    }

    /**
     * Changes all the U-knots of the surface.
     * The multiplicity of the knots are not modified.
     *
     * Raised if there is an index such that UK (Index+1) <= UK (Index).
     *
     * Raised if UK.lower() < 1 or UK.upper() > getNumberOfUKnots
     */
    public void setUKnots(RangedArrayOfDoubles value)
    {
        data.getBasis(true).setKnotRange(value);
        dataChanged();
    }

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
    public void setUKnot(int uIndex, double knot, int multiplicity)
    {
        increaseUMultiplicity(uIndex, multiplicity);
        setUKnot(uIndex, knot);
    }

    /**
     * Substitutes the VKnots of range vIndex with K.
     *
     * Raised if vIndex < 1 or vIndex > getNumberOfVKnots
     *
     * Raised if K >= getVKnots(vIndex+1) or K <= getVKnots(vIndex-1)
     */
    public void setVKnot(int vIndex, double knot)
    {
        if (data.getBasis(false).setKnot(vIndex, knot)) {
            dataChanged();
        }
    }

    /**
     * Changes all the V-knots of the surface.
     * The multiplicity of the knots are not modified.
     *
     * Raised if there is an index such that VK (Index+1) <= VK (Index).
     *
     * Raised if VK.lower() < 1 or VK.upper() > getNumberOfVKnots
     */
    public void setVKnots(RangedArrayOfDoubles value)
    {
        data.getBasis(false).setKnotRange(value);
        dataChanged();
    }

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
    public void setVKnot(int vIndex, double knot, int multiplicity)
    {
        increaseVMultiplicity(vIndex, multiplicity);
        setVKnot(vIndex, knot);
    }

    /**
     * Locates the parametric value U in the sequence of UKnots.
     * If "withKnotRepetition" is True we consider the knot's
     * representation with repetition of multiple knot value,
     * otherwise we consider the knot's representation with
     * no repetition of multiple knot values.
     * UKnots (I1) <= U <= UKnots (I2)
     * . if I1 = I2 U is a knot value (the tolerance criterion
     * parametricTolerance is used).
     * . if I1 < 1 => U < getUKnots(1) - std.abs(parametricTolerance)
     * . if I2 > getNumberOfUKnots => U > getUKnots(getNumberOfUKnots)+std.abs(parametricTolerance)
     */
    public void locateUParameter(double uParameter, double parametricTolerance, int[] firstKnotIndex,
        int[] lastKnotIndex, boolean withKnotRepetition)
    {
        double newParameter = uParameter;
        newParameter = _NurbsSurfaceEvaluation.normalizeParameter(data.getUBasis(), newParameter);
        data.getUBasis().locate(newParameter, parametricTolerance, firstKnotIndex, lastKnotIndex, withKnotRepetition);
    }

    public void locateUParameter(double uParameter, double parametricTolerance, int[] firstKnotIndex,
        int[] lastKnotIndex)
    {
        locateUParameter(uParameter, parametricTolerance, firstKnotIndex, lastKnotIndex, false);
    }

    /**
     * Locates the parametric value V in the sequence of knots.
     * If "withKnotRepetition" is True we consider the knot's
     * representation with repetition of multiple knot value,
     * otherwise we consider the knot's representation with
     * no repetition of multiple knot values.
     * VKnots (I1) <= V <= VKnots (I2)
     * . if I1 = I2 V is a knot value (the tolerance criterion
     * parametricTolerance is used).
     * . if I1 < 1 => V < getVKnots(1) - std.abs(parametricTolerance)
     * . if I2 > getNumberOfVKnots => V > getVKnots(getNumberOfVKnots)+std.abs(parametricTolerance)
     * poles insertion and removing
     * The following methods are available only if the surface
     * is Uniform or QuasiUniform in the considered direction
     * The knot repartition is modified.
     */
    public void locateVParameter(double vParameter, double parametricTolerance, int[] firstKnotIndex,
        int[] lastKnotIndex, boolean withKnotRepetition)
    {
        double newParameter = vParameter;
        newParameter = _NurbsSurfaceEvaluation.normalizeParameter(data.getVBasis(), newParameter);
        data.getVBasis().locate(newParameter, parametricTolerance, firstKnotIndex, lastKnotIndex, withKnotRepetition);
    }

    public void locateVParameter(double vParameter, double parametricTolerance, int[] firstKnotIndex,
        int[] lastKnotIndex)
    {
        locateVParameter(vParameter, parametricTolerance, firstKnotIndex, lastKnotIndex, false);
    }

    /**
     * Substitutes the pole of range (uIndex, vIndex) with P.
     * If the surface is rational the weight of range (uIndex, vIndex)
     * is not modified.
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUPoles or vIndex < 1 or
     * vIndex > getNumberOfVPoles.
     */
    public void setPole(int uIndex, int vIndex, Vector3Dd point)
    {
        data.setPole(uIndex, vIndex, point);
        dataChanged();
    }

    /**
     * Substitutes the pole and the weight of range (uIndex, vIndex)
     * with P and W.
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUPoles or vIndex < 1 or
     * vIndex > getNumberOfVPoles.
     * Raised if weight <= Resolution from the linear algebra package.
     */
    public void setPole(int uIndex, int vIndex, Vector3Dd point, double weight)
    {
        setWeight(uIndex, vIndex, weight);
        setPole(uIndex, vIndex, point);
    }

    /**
     * Changes a column of poles or a part of this column.
     * Raised if Vindex < 1 or vIndex > getNumberOfVPoles.
     *
     * Raised if linePoles.getLower() < 1 or linePoles.getUpper() > getNumberOfUPoles.
     */
    public void setPoleColumn(int vIndex, RangedArray<Vector3Dd> linePoles)
    {
        data.setPoleLine(false, vIndex, linePoles);
        dataChanged();
    }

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
    public void setPoleColumn(int vIndex, RangedArray<Vector3Dd> linePoles, RangedArrayOfDoubles lineWeights)
    {
        setPoleColumn(vIndex, linePoles);
        setWeightColumn(vIndex, lineWeights);
    }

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
    public void setPoleRow(int uIndex, RangedArray<Vector3Dd> linePoles, RangedArrayOfDoubles lineWeights)
    {
        setPoleRow(uIndex, linePoles);
        setWeightRow(uIndex, lineWeights);
    }

    /**
     * Changes a row of poles or a part of this row.
     * Raised if Uindex < 1 or uIndex > getNumberOfUPoles.
     *
     * Raised if linePoles.getLower() < 1 or linePoles.getUpper() > getNumberOfVPoles.
     */
    public void setPoleRow(int uIndex, RangedArray<Vector3Dd> linePoles)
    {
        data.setPoleLine(true, uIndex, linePoles);
        dataChanged();
    }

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
    public void setWeight(int uIndex, int vIndex, double weight)
    {
        data.setWeight(uIndex, vIndex, weight);
        dataChanged();
    }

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
    public void setWeightColumn(int vIndex, RangedArrayOfDoubles lineWeights)
    {
        data.setWeightLine(false, vIndex, lineWeights);
        dataChanged();
    }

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
    public void setWeightRow(int uIndex, RangedArrayOfDoubles lineWeights)
    {
        data.setWeightLine(true, uIndex, lineWeights);
        dataChanged();
    }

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
    public void movePoint(double uParameter, double vParameter, Vector3Dd point, int uFirstPole, int uLastPole,
        int vFirstPole, int vLastPole, int[] uFirstModifiedPole, int[] uLastModifiedPole, int[] vFirstModifiedPole,
        int[] vLastModifiedPole)
    {
        Vector3Dd displacement = point.subtract(evaluatePoint(uParameter, vParameter));
        if (_NurbsSurfaceModification.movePoint(data, uParameter, vParameter, displacement, uFirstPole, uLastPole,
            vFirstPole, vLastPole, uFirstModifiedPole, uLastModifiedPole, vFirstModifiedPole, vLastModifiedPole)) {
            dataChanged();
        }
    }

    /**
     * Returns true if the first control points row and the last
     * control points row are identical. The tolerance criterion
     * is Resolution from the linear algebra package.
     */
    @Override
    public boolean isUClosed()
    {
        return _NurbsSurfaceEvaluation.isClosed(data, true);
    }

    /**
     * Returns true if the first control points column and the
     * last last control points column are identical.
     * The tolerance criterion is Resolution from the linear algebra package.
     */
    @Override
    public boolean isVClosed()
    {
        return _NurbsSurfaceEvaluation.isClosed(data, false);
    }

    /**
     * Returns True if the order of continuity of the surface in the
     * U direction is N.
     * Raised if N < 0.
     */
    @Override
    public boolean hasUContinuityOrder(int order)
    {
        return data.getUBasis().hasContinuityOrder(order);
    }

    /**
     * Returns True if the order of continuity of the surface
     * in the V direction is N.
     * Raised if N < 0.
     */
    @Override
    public boolean hasVContinuityOrder(int order)
    {
        return data.getVBasis().hasContinuityOrder(order);
    }

    /**
     * Returns True if the surface is closed in the U direction
     * and if the B-spline has been turned into a periodic surface
     * using the function setUPeriodic.
     */
    @Override
    public boolean isUPeriodic()
    {
        return data.getUBasis().isPeriodic();
    }

    /**
     * Returns False if for each row of weights all the weights
     * are identical.
     * The tolerance criterion is resolution from the linear algebra package.
     * Example :
     * |1.0, 1.0, 1.0|
     * if Weights =  |0.5, 0.5, 0.5|   returns False
     * |2.0, 2.0, 2.0|
     */
    public boolean isURational()
    {
        return data.isURational();
    }

    /**
     * Returns True if the surface is closed in the V direction
     * and if the B-spline has been turned into a periodic
     * surface using the function setVPeriodic.
     */
    @Override
    public boolean isVPeriodic()
    {
        return data.getVBasis().isPeriodic();
    }

    /**
     * Returns False if for each column of weights all the weights
     * are identical.
     * The tolerance criterion is resolution from the linear algebra package.
     * Examples :
     * |1.0, 2.0, 0.5|
     * if Weights =  |1.0, 2.0, 0.5|   returns False
     * |1.0, 2.0, 0.5|
     */
    public boolean isVRational()
    {
        return data.isVRational();
    }

    /**
     * Returns the parametric bounds of the surface.
     * Warnings :
     * These parametric values are the bounds of the array of
     * knots UKnots and VKnots only if the first knots and the
     * last knots have a multiplicity equal to UDegree + 1 or
     * VDegree + 1
     */
    @Override
    public void computeBounds(double[] uFirstParameter, double[] uLastParameter, double[] vFirstParameter,
        double[] vLastParameter)
    {
        uFirstParameter[0] = data.getUBasis().getFirstParameter();
        uLastParameter[0] = data.getUBasis().getLastParameter();
        vFirstParameter[0] = data.getVBasis().getFirstParameter();
        vLastParameter[0] = data.getVBasis().getLastParameter();
    }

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
    @Override
    public ContinuityOrder getContinuity()
    {
        ContinuityOrder uContinuity = data.getUBasis().getContinuity();
        ContinuityOrder vContinuity = data.getVBasis().getContinuity();
        return vContinuity.ordinal() < uContinuity.ordinal() ? vContinuity : uContinuity;
    }

    /**
     * Computes the Index of the UKnots which gives the first
     * parametric value of the surface in the U direction.
     * The UIso curve corresponding to this value is a
     * boundary curve of the surface.
     */
    public int getFirstUKnotIndex()
    {
        return data.getUBasis().getFirstKnotIndex();
    }

    /**
     * Computes the Index of the VKnots which gives the
     * first parametric value of the surface in the V direction.
     * The VIso curve corresponding to this knot is a boundary
     * curve of the surface.
     */
    public int getFirstVKnotIndex()
    {
        return data.getVBasis().getFirstKnotIndex();
    }

    /**
     * Computes the Index of the UKnots which gives the
     * last parametric value of the surface in the U direction.
     * The UIso curve corresponding to this knot is a boundary
     * curve of the surface.
     */
    public int getLastUKnotIndex()
    {
        return data.getUBasis().getLastKnotIndex();
    }

    /**
     * Computes the Index of the VKnots which gives the
     * last parametric value of the surface in the V direction.
     * The VIso curve corresponding to this knot is a
     * boundary curve of the surface.
     */
    public int getLastVKnotIndex()
    {
        return data.getVBasis().getLastKnotIndex();
    }

    /** Returns the number of knots in the U direction. */
    public int getNumberOfUKnots()
    {
        return data.getUBasis().getKnots().getLength();
    }

    /** Returns number of poles in the U direction. */
    public int getNumberOfUPoles()
    {
        return data.getNumberOfUPoles();
    }

    /** Returns the number of knots in the V direction. */
    public int getNumberOfVKnots()
    {
        return data.getVBasis().getKnots().getLength();
    }

    /** Returns the number of poles in the V direction. */
    public int getNumberOfVPoles()
    {
        return data.getNumberOfVPoles();
    }

    /**
     * Returns the pole of range (uIndex, vIndex).
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUPoles or vIndex < 1 or
     * vIndex > getNumberOfVPoles.
     */
    public Vector3Dd getPole(int uIndex, int vIndex)
    {
        if (uIndex < 1 || uIndex > data.getNumberOfUPoles() || vIndex < 1 || vIndex > data.getNumberOfVPoles()) {
            throw new IndexOutOfBoundsException("NurbsSurface::getPole");
        }
        return data.getPoles().getValue(uIndex, vIndex);
    }

    /** Returns the poles of the B-spline surface. */
    public RangedArray2D<Vector3Dd> getPoles()
    {
        return data.getPoles();
    }

    /**
     * Returns the degree of the normalized B-splines Ni,n in the U
     * direction.
     */
    public int getUDegree()
    {
        return data.getUBasis().getDegree();
    }

    /**
     * Returns the Knot value of range uIndex.
     * Raised if uIndex < 1 or uIndex > getNumberOfUKnots
     */
    public double getUKnot(int uIndex)
    {
        return getChecked(data.getUBasis().getKnots(), uIndex);
    }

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
    public BSplineKnotDistribution getUKnotDistribution()
    {
        return data.getUBasis().getKnotDistribution();
    }

    /** Returns the knots in the U direction. */
    public RangedArrayOfDoubles getUKnots()
    {
        return data.getUBasis().getKnots();
    }

    /**
     * Returns the uknots sequence.
     * In this sequence the knots with a multiplicity greater than 1
     * are repeated.
     * Example :
     * Ku = {k1, k1, k1, k2, k3, k3, k4, k4, k4}
     */
    public RangedArrayOfDoubles getUKnotSequence()
    {
        return data.getUBasis().getFlatKnots();
    }

    /**
     * Returns the multiplicity value of knot of range uIndex in
     * the u direction.
     * Raised if uIndex < 1 or uIndex > getNumberOfUKnots.
     */
    public int getUMultiplicity(int uIndex)
    {
        return getChecked(data.getUBasis().getMultiplicities(), uIndex);
    }

    /** Returns the multiplicities of the knots in the U direction. */
    public RangedArrayOfInts getUMultiplicities()
    {
        return data.getUBasis().getMultiplicities();
    }

    /**
     * Returns the degree of the normalized B-splines Ni,d in the
     * V direction.
     */
    public int getVDegree()
    {
        return data.getVBasis().getDegree();
    }

    /**
     * Returns the Knot value of range vIndex.
     * Raised if vIndex < 1 or vIndex > getNumberOfVKnots
     */
    public double getVKnot(int vIndex)
    {
        return getChecked(data.getVBasis().getKnots(), vIndex);
    }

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
    public BSplineKnotDistribution getVKnotDistribution()
    {
        return data.getVBasis().getKnotDistribution();
    }

    /** Returns the knots in the V direction. */
    public RangedArrayOfDoubles getVKnots()
    {
        return data.getVBasis().getKnots();
    }

    /**
     * Returns the vknots sequence.
     * In this sequence the knots with a multiplicity greater than 1
     * are repeated.
     * Example :
     * Ku = {k1, k1, k1, k2, k3, k3, k4, k4, k4}
     */
    public RangedArrayOfDoubles getVKnotSequence()
    {
        return data.getVBasis().getFlatKnots();
    }

    /**
     * Returns the multiplicity value of knot of range vIndex in
     * the v direction.
     * Raised if vIndex < 1 or vIndex > getNumberOfVKnots
     */
    public int getVMultiplicity(int vIndex)
    {
        return getChecked(data.getVBasis().getMultiplicities(), vIndex);
    }

    /** Returns the multiplicities of the knots in the V direction. */
    public RangedArrayOfInts getVMultiplicities()
    {
        return data.getVBasis().getMultiplicities();
    }

    /**
     * Returns the weight value of range uIndex, vIndex.
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUPoles or vIndex < 1
     * or vIndex > getNumberOfVPoles.
     */
    public double getWeight(int uIndex, int vIndex)
    {
        if (uIndex < 1 || uIndex > data.getNumberOfUPoles() || vIndex < 1 || vIndex > data.getNumberOfVPoles()) {
            throw new IndexOutOfBoundsException("NurbsSurface::getWeight");
        }
        return data.isRational() ? data.getWeightsArray().getValue(uIndex, vIndex) : 1.0;
    }

    /**
     * Returns the weights array.
     * For rational surfaces: the internal owning weights array.
     * For non-rational surfaces: a non-owning view of unit weights from BSplineSurfaceAlgorithms.
     * The array is always sized to match getNumberOfUPoles() x getNumberOfVPoles().
     * @warning Do NOT modify elements through the returned reference.
     */
    public RangedArray2DOfDoubles getWeightsArray()
    {
        return data.getWeightsArray();
    }

    /**
     * Returns the weights of the B-spline surface.
     * value and derivatives computation
     */
    public RangedArray2DOfDoubles getWeights()
    {
        return data.getWeights();
    }

    /**
     * Computes the point of parameter (U, V) on the surface.
     * Raises an exception on failure.
     */
    @Override
    public Vector3Dd evaluatePoint(double uParameter, double vParameter)
    {
        Vector3Dd[] result = {new Vector3Dd()};
        if (alternateEvaluationRef != null && alternateEvaluationRef.tryEvaluatePoint(uParameter, vParameter, result)) {
            return result[0];
        }
        return _NurbsSurfaceEvaluation.evaluatePoint(data, uParameter, vParameter);
    }

    /**
     * Computes the point and first partial derivatives at (U, V).
     * Raises an exception if the surface continuity is not C1.
     */
    @Override
    public DifferentiableSurface.ValuesUpToFirstDerivative evaluateUpToFirstDerivative(double uParameter,
        double vParameter)
    {
        DifferentiableSurface.ValuesUpToFirstDerivative result = new DifferentiableSurface.ValuesUpToFirstDerivative();
        if (alternateEvaluationRef != null && alternateEvaluationRef.tryEvaluateUpToFirstDerivative(uParameter,
            vParameter, result)) {
            return result;
        }
        return _NurbsSurfaceEvaluation.evaluateUpToFirstDerivative(data, uParameter, vParameter);
    }

    /**
     * Computes the point and partial derivatives up to 2nd order at (U, V).
     * Raises an exception if the surface continuity is not C2.
     */
    @Override
    public DifferentiableSurface.ValuesUpToSecondDerivative evaluateUpToSecondDerivative(double uParameter,
        double vParameter)
    {
        DifferentiableSurface.ValuesUpToSecondDerivative result =
            new DifferentiableSurface.ValuesUpToSecondDerivative();
        if (alternateEvaluationRef != null && alternateEvaluationRef.tryEvaluateUpToSecondDerivative(uParameter,
            vParameter, result)) {
            return result;
        }
        return _NurbsSurfaceEvaluation.evaluateUpToSecondDerivative(data, uParameter, vParameter);
    }

    /**
     * Computes the point and partial derivatives up to 3rd order at (U, V).
     * Raises an exception if the surface continuity is not C3.
     */
    @Override
    public DifferentiableSurface.ValuesUpToThirdDerivative evaluateUpToThirdDerivative(double uParameter,
        double vParameter)
    {
        DifferentiableSurface.ValuesUpToThirdDerivative result = new DifferentiableSurface.ValuesUpToThirdDerivative();
        if (alternateEvaluationRef != null && alternateEvaluationRef.tryEvaluateUpToThirdDerivative(uParameter,
            vParameter, result)) {
            return result;
        }
        return _NurbsSurfaceEvaluation.evaluateUpToThirdDerivative(data, uParameter, vParameter);
    }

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
    @Override
    public Vector3Dd evaluateDerivative(double uParameter, double vParameter, int uDerivativeOrder,
        int vDerivativeOrder)
    {
        if (uDerivativeOrder + vDerivativeOrder < 1 || uDerivativeOrder < 0 || vDerivativeOrder < 0) {
            throw new IllegalArgumentException("The orders of the derivative are negative, or both zero");
        }
        Vector3Dd[] result = {new Vector3Dd()};
        if (alternateEvaluationRef != null && alternateEvaluationRef.tryEvaluateDerivative(uParameter, vParameter,
            uDerivativeOrder, vDerivativeOrder, result)) {
            return result[0];
        }
        return _NurbsSurfaceEvaluation.evaluateDerivative(data, uParameter, vParameter, uDerivativeOrder,
            vDerivativeOrder);
    }

    /** Raised if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex. */
    public Vector3Dd computeLocalPoint(double uParameter, double vParameter, int firstUKnotIndex, int lastUKnotIndex,
        int firstVKnotIndex, int lastVKnotIndex)
    {
        return evaluateLocalPoint(uParameter, vParameter, firstUKnotIndex, lastUKnotIndex, firstVKnotIndex,
            lastVKnotIndex);
    }

    /**
     * Raised if the local continuity of the surface is not C1
     * between the knots firstUKnotIndex, lastUKnotIndex and firstVKnotIndex, lastVKnotIndex.
     * Raised if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex.
     */
    public DifferentiableSurface.ValuesUpToFirstDerivative computeLocalUpToFirstDerivative(double uParameter,
        double vParameter, int firstUKnotIndex, int lastUKnotIndex, int firstVKnotIndex, int lastVKnotIndex)
    {
        return _NurbsSurfaceEvaluation.evaluateLocalUpToFirstDerivative(data, uParameter, vParameter,
            new KnotRectangle(firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex));
    }

    /**
     * Raised if the local continuity of the surface is not C2
     * between the knots firstUKnotIndex, lastUKnotIndex and firstVKnotIndex, lastVKnotIndex.
     * Raised if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex.
     */
    public DifferentiableSurface.ValuesUpToSecondDerivative computeLocalUpToSecondDerivative(double uParameter,
        double vParameter, int firstUKnotIndex, int lastUKnotIndex, int firstVKnotIndex, int lastVKnotIndex)
    {
        return _NurbsSurfaceEvaluation.evaluateLocalUpToSecondDerivative(data, uParameter, vParameter,
            new KnotRectangle(firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex));
    }

    /**
     * Raised if the local continuity of the surface is not C3
     * between the knots firstUKnotIndex, lastUKnotIndex and firstVKnotIndex, lastVKnotIndex.
     * Raised if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex.
     */
    public DifferentiableSurface.ValuesUpToThirdDerivative computeLocalUpToThirdDerivative(double uParameter,
        double vParameter, int firstUKnotIndex, int lastUKnotIndex, int firstVKnotIndex, int lastVKnotIndex)
    {
        return _NurbsSurfaceEvaluation.evaluateLocalUpToThirdDerivative(data, uParameter, vParameter,
            new KnotRectangle(firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex));
    }

    /**
     * Raised if the local continuity of the surface is not CNu
     * between the knots firstUKnotIndex, lastUKnotIndex and CNv between the knots
     * firstVKnotIndex, lastVKnotIndex.
     * Raised if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex.
     */
    public Vector3Dd evaluateLocalDerivative(double uParameter, double vParameter, int firstUKnotIndex,
        int lastUKnotIndex, int firstVKnotIndex, int lastVKnotIndex, int uDerivativeOrder, int vDerivativeOrder)
    {
        return _NurbsSurfaceEvaluation.evaluateLocalDerivative(data, uParameter, vParameter,
            new KnotRectangle(firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex), uDerivativeOrder,
            vDerivativeOrder);
    }

    /**
     * Computes the point of parameter U, V on the BSpline surface patch
     * defines between the knots UK1 UK2, VK1, VK2. U can be out of the
     * bounds [Knot UK1, Knot UK2] and V can be outof the bounds
     * [Knot VK1, Knot VK2] but for the computation we only use the
     * definition of the surface between these knot values.
     * Raises if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex.
     */
    public Vector3Dd evaluateLocalPoint(double uParameter, double vParameter, int firstUKnotIndex, int lastUKnotIndex,
        int firstVKnotIndex, int lastVKnotIndex)
    {
        return _NurbsSurfaceEvaluation.evaluateLocalPoint(data, uParameter, vParameter,
            new KnotRectangle(firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex));
    }

    /**
     * Computes the U isoparametric curve.
     * If checkRational=False, no try to make it non-rational.
     */
    /// OWN (return): new curve; the caller deletes it.
    public NurbsCurve getUIsoparametricCurve(double uParameter, boolean checkRational)
    {
        return new NurbsCurve(_NurbsSurfaceEvaluation.extractIsoparametricCurve(data, true, uParameter, checkRational));
    }

    public NurbsCurve getUIsoparametricCurve(double uParameter)
    {
        return getUIsoparametricCurve(uParameter, true);
    }

    /**
     * Computes the V isoparametric curve.
     * If checkRational=False, no try to make it non-rational.
     */
    /// OWN (return): new curve; the caller deletes it.
    public NurbsCurve getVIsoparametricCurve(double vParameter, boolean checkRational)
    {
        return new NurbsCurve(_NurbsSurfaceEvaluation.extractIsoparametricCurve(data, false, vParameter,
            checkRational));
    }

    public NurbsCurve getVIsoparametricCurve(double vParameter)
    {
        return getVIsoparametricCurve(vParameter, true);
    }

    /** Multiplies each pole by an affine matrix, with its translation in the last column. */
    public void transform(Matrix4x4d matrix)
    {
        dataChanged();
        data.transform(matrix);
    }

    /**
     * Returns the value of the maximum degree of the normalized
     * B-spline basis functions in the u and v directions.
     */
    public static int getMaximumDegree()
    {
        return BSplineCurveAlgorithms.getMaximumDegree();
    }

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
    public void computeParametricTolerance(double tolerance3D, double[] uTolerance, double[] vTolerance)
    {
        if (!resolutionKnown) {
            double[] uValue = new double[1];
            double[] vValue = new double[1];
            _NurbsSurfaceEvaluation.computeResolution(data, uValue, vValue);
            uResolution = uValue[0];
            vResolution = vValue[0];
            resolutionKnown = true;
        }
        uTolerance[0] = tolerance3D * uResolution;
        vTolerance[0] = tolerance3D * vResolution;
    }

    /** Creates a new object which is a copy of this BSpline surface. */
    /// OWN (return): new object; the caller deletes it. It has the same alternate evaluation, which it does not own.
    public NurbsSurface copy()
    {
        return new NurbsSurface(this);
    }

    /** The same as copy. */
    /// OWN (return): new object; the caller deletes it.
    @Override
    public Geometry copyGeometry()
    {
        return copy();
    }

    /**
     * The box of the poles. It contains the surface in the intervals of its parameters, because the weights are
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
        RangedArray2D<Vector3Dd> poles = getPoles();
        Vector3Dd minimum = poles.getValue(poles.getLowerRow(), poles.getLowerCol());
        Vector3Dd maximum = minimum;
        for (int row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
            for (int column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                Vector3Dd pole = poles.getValue(row, column);
                minimum = new Vector3Dd(Math.min(minimum.x(), pole.x()), Math.min(minimum.y(), pole.y()),
                    Math.min(minimum.z(), pole.z()));
                maximum = new Vector3Dd(Math.max(maximum.x(), pole.x()), Math.max(maximum.y(), pole.y()),
                    Math.max(maximum.z(), pole.z()));
            }
        }
        return new double[] {minimum.x(), minimum.y(), minimum.z(), maximum.x(), maximum.y(), maximum.z()};
    }

    /**
     * The boundary representation of the surface, with the deflections of NurbsSurfaceGrid: a solid if the surface has
     * no border, and otherwise a lamina of two sheets. See NurbsSurfaceGrid.createPolyhedralBoundedSolid.
     */
    /// OWN (return): new solid, null when it can not be built; the caller holds it.
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid()
    {
        return new NurbsSurfaceGrid(this).createPolyhedralBoundedSolid();
    }

    /**
     * The same, with the largest angle that the normal turns between two lines, in radians, and the largest distance to
     * the surface, as a fraction of the diagonal of its box.
     */
    /// OWN (return): new solid, null when it can not be built; the caller holds it.
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid(double angularDeflection, double relativeDeflection)
    {
        return new NurbsSurfaceGrid(this, angularDeflection, relativeDeflection).createPolyhedralBoundedSolid();
    }

    /** There is no intersection of a ray with a NURBS surface yet: always false. */
    @Override
    public boolean doIntersectionFirstHit(Ray inRay, RayHit outHitRef)
    {
        return false;
    }

    /** Without validation; for copy(). */
    private NurbsSurface(NurbsSurface other)
    {
        data = new _NurbsSurfaceData(other.data);
        alternateEvaluationRef = other.alternateEvaluationRef;
    }

    /** Forgets what was known about the surface when its data change. */
    private void dataChanged()
    {
        clearAlternateEvaluation();
        resolutionKnown = false;
    }

    /** Interval of a parameter, with a tolerance that is not lower than the precision of its ends. */
    private static Interval makeInterval(double first, double last, double tolerance)
    {
        if (last < first) {
            throw new InvalidNurbsSegmentException("NurbsSurface::segment");
        }
        double precision = Math.ulp(Math.max(Math.abs(last), Math.abs(first)));
        return new Interval(first, last, Math.max(precision, tolerance), true);
    }

    /** The same interval, that is only cut if its ends are not the ones of the knots. */
    private static Interval cutIfNeeded(BSplineBasis basis, Interval interval)
    {
        double tolerance = interval.getTolerance();
        return new Interval(interval.getFirst(), interval.getLast(), tolerance,
            Math.abs(interval.getFirst() - basis.getKnots().getFirst()) > tolerance ||
            Math.abs(interval.getLast() - basis.getKnots().getLast()) > tolerance);
    }

    /** The value, if the index is in the array. */
    private static double getChecked(RangedArrayOfDoubles array, int index)
    {
        if (index < 1 || index > array.getLength()) {
            throw new IndexOutOfBoundsException("NurbsSurface: index of knot out of range");
        }
        return array.getValue(index);
    }

    /** The value, if the index is in the array. */
    private static int getChecked(RangedArrayOfInts array, int index)
    {
        if (index < 1 || index > array.getLength()) {
            throw new IndexOutOfBoundsException("NurbsSurface: index of knot out of range");
        }
        return array.getValue(index);
    }
}
