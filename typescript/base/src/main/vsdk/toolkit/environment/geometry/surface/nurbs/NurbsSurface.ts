import { IllegalArgumentException } from "../../../../../../java/lang/IllegalArgumentException.js";
import { IndexOutOfBoundsException } from "../../../../../../java/lang/IndexOutOfBoundsException.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { NoSuchElementException } from "../../../../../../java/util/NoSuchElementException.js";
import type { RangedArray } from "../../../../common/dataStructures/RangedArray.js";
import type { RangedArray2D } from "../../../../common/dataStructures/RangedArray2D.js";
import type { RangedArray2DOfDoubles } from "../../../../common/dataStructures/RangedArray2DOfDoubles.js";
import { RangedArrayOfDoubles } from "../../../../common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "../../../../common/dataStructures/RangedArrayOfInts.js";
import type { Matrix4x4d } from "../../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { BSplineBasis } from "../../../../mathCore/numericalAnalysis/bspline/BSplineBasis.js";
import { BSplineCurveAlgorithms } from "../../../../mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.js";
import type { BSplineKnotDistribution } from "../../../../mathCore/numericalAnalysis/bspline/BSplineKnotDistribution.js";
import type { ContinuityOrder } from "../../../../mathCore/numerics/ContinuityOrder.js";
import type { Geometry, GeometryRay, GeometryRayHit } from "../../Geometry.js";
import type { GeometryBounds } from "../../element/GeometryBounds.js";
import { InvalidNurbsSegmentException } from "../../curve/nurbs/InvalidNurbsSegmentException.js";
import { NurbsCurve } from "../../curve/nurbs/NurbsCurve.js";
import { NurbsTolerances } from "../../curve/nurbs/NurbsTolerances.js";
import type { PolyhedralBoundedSolid } from "../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { Surface } from "../Surface.js";
import type { AlternateSurfaceEvaluation } from "./AlternateSurfaceEvaluation.js";
import type { BoundedSurface } from "./BoundedSurface.js";
import { DifferentiableSurface } from "./DifferentiableSurface.js";
import { NurbsSurfaceGrid } from "./NurbsSurfaceGrid.js";
import { _NurbsSurfaceData } from "./_NurbsSurfaceData.js";
import { _NurbsSurfaceEvaluation } from "./_NurbsSurfaceEvaluation.js";
import { _NurbsSurfaceModification } from "./_NurbsSurfaceModification.js";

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
export class NurbsSurface extends Surface implements BoundedSurface {
    private data: _NurbsSurfaceData;
    private alternateEvaluationRef: AlternateSurfaceEvaluation | null = null; // not owned
    private uResolution = 0.0; // see _NurbsSurfaceEvaluation.computeResolution
    private vResolution = 0.0;
    private resolutionKnown = false;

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
    public constructor(
        poles: RangedArray2D<Vector3Dd>,
        uKnots: RangedArrayOfDoubles,
        vKnots: RangedArrayOfDoubles,
        uMultiplicities: RangedArrayOfInts,
        vMultiplicities: RangedArrayOfInts,
        uDegree: number,
        vDegree: number,
        uPeriodic?: boolean,
        vPeriodic?: boolean,
    );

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
    public constructor(
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles,
        uKnots: RangedArrayOfDoubles,
        vKnots: RangedArrayOfDoubles,
        uMultiplicities: RangedArrayOfInts,
        vMultiplicities: RangedArrayOfInts,
        uDegree: number,
        vDegree: number,
        uPeriodic?: boolean,
        vPeriodic?: boolean,
    );

    /** Without validation; for copy(). */
    public constructor(other: NurbsSurface);
    public constructor(...args: unknown[]) {
        super();
        if (args[3] instanceof RangedArrayOfInts) {
            const [
                poles,
                uKnots,
                vKnots,
                uMultiplicities,
                vMultiplicities,
                uDegree,
                vDegree,
                uPeriodic = false,
                vPeriodic = false,
            ] = args as [
                poles: RangedArray2D<Vector3Dd>,
                uKnots: RangedArrayOfDoubles,
                vKnots: RangedArrayOfDoubles,
                uMultiplicities: RangedArrayOfInts,
                vMultiplicities: RangedArrayOfInts,
                uDegree: number,
                vDegree: number,
                uPeriodic?: boolean,
                vPeriodic?: boolean,
            ];
            this.data = new _NurbsSurfaceData(
                poles,
                uKnots,
                vKnots,
                uMultiplicities,
                vMultiplicities,
                uDegree,
                vDegree,
                uPeriodic,
                vPeriodic,
            );
        } else if (args.length !== 1) {
            const [
                poles,
                weights,
                uKnots,
                vKnots,
                uMultiplicities,
                vMultiplicities,
                uDegree,
                vDegree,
                uPeriodic = false,
                vPeriodic = false,
            ] = args as [
                poles: RangedArray2D<Vector3Dd>,
                weights: RangedArray2DOfDoubles,
                uKnots: RangedArrayOfDoubles,
                vKnots: RangedArrayOfDoubles,
                uMultiplicities: RangedArrayOfInts,
                vMultiplicities: RangedArrayOfInts,
                uDegree: number,
                vDegree: number,
                uPeriodic?: boolean,
                vPeriodic?: boolean,
            ];
            this.data = new _NurbsSurfaceData(
                poles,
                weights,
                uKnots,
                vKnots,
                uMultiplicities,
                vMultiplicities,
                uDegree,
                vDegree,
                uPeriodic,
                vPeriodic,
            );
        } else {
            const [other] = args as [other: NurbsSurface];
            this.data = new _NurbsSurfaceData(other.data);
            this.alternateEvaluationRef = other.alternateEvaluationRef;
        }
    }

    /** Returns true if an evaluation representation is attached. */
    public hasAlternateEvaluation(): boolean {
        return this.alternateEvaluationRef !== null;
    }

    /** Returns the current evaluation representation descriptor (may be null). */
    public getAlternateEvaluation(): AlternateSurfaceEvaluation | null {
        return this.alternateEvaluationRef;
    }

    /**
     * Sets a new evaluation representation.
     * Validates descriptor data and ensures no circular references.
     */
    public setAlternateEvaluation(value: AlternateSurfaceEvaluation | null): void {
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
     * Exchanges the u and v parametric directions on
     * this BSpline surface.
     * As a consequence:
     * - the poles and weights tables are transposed,
     * - the knots and multiplicities tables are exchanged,
     * - degrees of continuity, and rational, periodic and
     * uniform characteristics are exchanged, and
     * - the orientation of the surface is inverted.
     */
    public exchangeUV(): void {
        this.dataChanged();
        this.data.exchangeUV();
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
    public setUPeriodic(): void {
        this.dataChanged();
        _NurbsSurfaceModification.setPeriodic(this.data, true);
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
    public setVPeriodic(): void {
        this.dataChanged();
        _NurbsSurfaceModification.setPeriodic(this.data, false);
    }

    /**
     * returns the parameter normalized within
     * the period if the surface is periodic : otherwise
     * does not do anything
     */
    public normalizeParameters(uParameter: Float64Array, vParameter: Float64Array): void {
        uParameter[0] = _NurbsSurfaceEvaluation.normalizeParameter(this.data.getUBasis(), uParameter[0]!);
        vParameter[0] = _NurbsSurfaceEvaluation.normalizeParameter(this.data.getVBasis(), vParameter[0]!);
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
    public setUOrigin(value: number): void {
        _NurbsSurfaceModification.setOrigin(this.data, true, value);
        this.dataChanged();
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
    public setVOrigin(value: number): void {
        _NurbsSurfaceModification.setOrigin(this.data, false, value);
        this.dataChanged();
    }

    /**
     * Sets the surface U not periodic.
     * Changes this BSpline surface into a non-periodic
     * surface along U direction.
     * If this surface is already non-periodic, it is not modified.
     * Note: the poles and knots tables are modified.
     */
    public setUNotPeriodic(): void {
        if (_NurbsSurfaceModification.setNotPeriodic(this.data, true)) {
            this.dataChanged();
        }
    }

    /**
     * Sets the surface V not periodic.
     * Changes this BSpline surface into a non-periodic
     * surface along V direction.
     * If this surface is already non-periodic, it is not modified.
     * Note: the poles and knots tables are modified.
     */
    public setVNotPeriodic(): void {
        if (_NurbsSurfaceModification.setNotPeriodic(this.data, false)) {
            this.dataChanged();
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
    public reverseU(): void {
        this.dataChanged();
        _NurbsSurfaceModification.reverse(this.data, true);
    }

    /**
     * Changes the orientation of this BSpline surface in the
     * V parametric direction. The bounds of the
     * surface are not changed but the given parametric
     * direction is reversed. Hence the orientation of the
     * surface is reversed.
     * The knots and poles tables are modified.
     */
    public reverseV(): void {
        this.dataChanged();
        _NurbsSurfaceModification.reverse(this.data, false);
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
    public getUReversedParameter(uParameter: number): number {
        return this.data.getUBasis().getKnots().getFirst() + this.data.getUBasis().getKnots().getLast() - uParameter;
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
    public getVReversedParameter(vParameter: number): number {
        return this.data.getVBasis().getKnots().getFirst() + this.data.getVBasis().getKnots().getLast() - vParameter;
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
    public increaseDegree(uDegree: number, vDegree: number): void {
        if (_NurbsSurfaceModification.increaseDegree(this.data, true, uDegree)) {
            this.dataChanged();
        }
        if (_NurbsSurfaceModification.increaseDegree(this.data, false, vDegree)) {
            this.dataChanged();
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
    public insertUKnots(
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        parametricTolerance = 0.0,
        addMultiplicities = true,
    ): void {
        if (
            _NurbsSurfaceModification.insertKnots(
                this.data,
                true,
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
    public insertVKnots(
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        parametricTolerance = 0.0,
        addMultiplicities = true,
    ): void {
        if (
            _NurbsSurfaceModification.insertKnots(
                this.data,
                false,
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
    public removeUKnot(index: number, multiplicity: number, tolerance: number): boolean {
        const changed: boolean[] = new Array<boolean>(1);
        const possible = _NurbsSurfaceModification.removeKnot(this.data, true, index, multiplicity, tolerance, changed);
        if (changed[0]!) {
            this.dataChanged();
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
    public removeVKnot(index: number, multiplicity: number, tolerance: number): boolean {
        const changed: boolean[] = new Array<boolean>(1);
        const possible = _NurbsSurfaceModification.removeKnot(
            this.data,
            false,
            index,
            multiplicity,
            tolerance,
            changed,
        );
        if (changed[0]!) {
            this.dataChanged();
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
    public increaseUMultiplicity(uIndex: number, multiplicity: number): void;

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
    public increaseUMultiplicity(firstKnotIndex: number, lastKnotIndex: number, multiplicity: number): void;
    public increaseUMultiplicity(...args: unknown[]): void {
        if (args.length === 2) {
            this.increaseUMultiplicityOfKnot(...(args as [uIndex: number, multiplicity: number]));
            return;
        }
        this.increaseUMultiplicityOfKnots(
            ...(args as [firstKnotIndex: number, lastKnotIndex: number, multiplicity: number]),
        );
    }

    private increaseUMultiplicityOfKnot(uIndex: number, multiplicity: number): void {
        this.increaseUMultiplicity(uIndex, uIndex, multiplicity);
    }

    private increaseUMultiplicityOfKnots(firstKnotIndex: number, lastKnotIndex: number, multiplicity: number): void {
        this.data.getUBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
        const knots = new RangedArrayOfDoubles(firstKnotIndex, lastKnotIndex);
        const missingMultiplicities = new RangedArrayOfInts(firstKnotIndex, lastKnotIndex);
        for (let knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
            knots.setValue(knotIndex, this.data.getUBasis().getKnots().getValue(knotIndex));
            missingMultiplicities.setValue(
                knotIndex,
                multiplicity - this.data.getUBasis().getMultiplicities().getValue(knotIndex),
            );
        }
        this.insertUKnots(knots, missingMultiplicities, JavaMath.ulp(1), true);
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
    public incrementUMultiplicity(firstKnotIndex: number, lastKnotIndex: number, step: number): void {
        this.data.getUBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
        const knots = new RangedArrayOfDoubles(firstKnotIndex, lastKnotIndex);
        for (let knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
            knots.setValue(knotIndex, this.data.getUBasis().getKnots().getValue(knotIndex));
        }
        this.insertUKnots(knots, RangedArrayOfInts.filled(firstKnotIndex, lastKnotIndex, step), JavaMath.ulp(1), true);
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
    public increaseVMultiplicity(vIndex: number, multiplicity: number): void;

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
    public increaseVMultiplicity(firstKnotIndex: number, lastKnotIndex: number, multiplicity: number): void;
    public increaseVMultiplicity(...args: unknown[]): void {
        if (args.length === 2) {
            this.increaseVMultiplicityOfKnot(...(args as [vIndex: number, multiplicity: number]));
            return;
        }
        this.increaseVMultiplicityOfKnots(
            ...(args as [firstKnotIndex: number, lastKnotIndex: number, multiplicity: number]),
        );
    }

    private increaseVMultiplicityOfKnot(vIndex: number, multiplicity: number): void {
        this.increaseVMultiplicity(vIndex, vIndex, multiplicity);
    }

    private increaseVMultiplicityOfKnots(firstKnotIndex: number, lastKnotIndex: number, multiplicity: number): void {
        this.data.getVBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
        const knots = new RangedArrayOfDoubles(firstKnotIndex, lastKnotIndex);
        const missingMultiplicities = new RangedArrayOfInts(firstKnotIndex, lastKnotIndex);
        for (let knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
            knots.setValue(knotIndex, this.data.getVBasis().getKnots().getValue(knotIndex));
            missingMultiplicities.setValue(
                knotIndex,
                multiplicity - this.data.getVBasis().getMultiplicities().getValue(knotIndex),
            );
        }
        this.insertVKnots(knots, missingMultiplicities, JavaMath.ulp(1), true);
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
    public incrementVMultiplicity(firstKnotIndex: number, lastKnotIndex: number, step: number): void {
        this.data.getVBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
        const knots = new RangedArrayOfDoubles(firstKnotIndex, lastKnotIndex);
        for (let knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
            knots.setValue(knotIndex, this.data.getVBasis().getKnots().getValue(knotIndex));
        }
        this.insertVKnots(knots, RangedArrayOfInts.filled(firstKnotIndex, lastKnotIndex, step), JavaMath.ulp(1), true);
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
    public insertUKnot(
        uParameter: number,
        multiplicity: number,
        parametricTolerance: number,
        addMultiplicities = true,
    ): void {
        this.insertUKnots(
            RangedArrayOfDoubles.filled(1, 1, uParameter),
            RangedArrayOfInts.filled(1, 1, multiplicity),
            parametricTolerance,
            addMultiplicities,
        );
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
    public insertVKnot(
        vParameter: number,
        multiplicity: number,
        parametricTolerance: number,
        addMultiplicities = true,
    ): void {
        this.insertVKnots(
            RangedArrayOfDoubles.filled(1, 1, vParameter),
            RangedArrayOfInts.filled(1, 1, multiplicity),
            parametricTolerance,
            addMultiplicities,
        );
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
    public segment(
        uFirstParameter: number,
        uLastParameter: number,
        vFirstParameter: number,
        vLastParameter: number,
        uTolerance = NurbsTolerances.PARAMETRIC_CONFUSION,
        vTolerance = NurbsTolerances.PARAMETRIC_CONFUSION,
    ): void {
        const uInterval = NurbsSurface.makeInterval(uFirstParameter, uLastParameter, uTolerance);
        const vInterval = NurbsSurface.makeInterval(vFirstParameter, vLastParameter, vTolerance);
        this.dataChanged();
        _NurbsSurfaceModification.segment(this.data, uInterval, vInterval);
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
    public checkAndSegment(
        uFirstParameter: number,
        uLastParameter: number,
        vFirstParameter: number,
        vLastParameter: number,
        uTolerance = NurbsTolerances.PARAMETRIC_CONFUSION,
        vTolerance = NurbsTolerances.PARAMETRIC_CONFUSION,
    ): void {
        const uInterval = NurbsSurface.makeInterval(uFirstParameter, uLastParameter, uTolerance);
        const vInterval = NurbsSurface.makeInterval(vFirstParameter, vLastParameter, vTolerance);
        this.dataChanged();
        _NurbsSurfaceModification.segment(
            this.data,
            NurbsSurface.cutIfNeeded(this.data.getUBasis(), uInterval),
            NurbsSurface.cutIfNeeded(this.data.getVBasis(), vInterval),
        );
    }

    /**
     * Substitutes the UKnots of range uIndex with K.
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUKnots
     *
     * Raised if K >= getUKnots(uIndex+1) or K <= getUKnots(uIndex-1)
     */
    public setUKnot(uIndex: number, knot: number): void;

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
    public setUKnot(uIndex: number, knot: number, multiplicity: number): void;
    public setUKnot(...args: unknown[]): void {
        if (args.length === 2) {
            this.setUKnotValue(...(args as [uIndex: number, knot: number]));
            return;
        }
        this.setUKnotValueAndMultiplicity(...(args as [uIndex: number, knot: number, multiplicity: number]));
    }

    private setUKnotValue(uIndex: number, knot: number): void {
        if (this.data.getBasis(true).setKnot(uIndex, knot)) {
            this.dataChanged();
        }
    }

    private setUKnotValueAndMultiplicity(uIndex: number, knot: number, multiplicity: number): void {
        this.increaseUMultiplicity(uIndex, multiplicity);
        this.setUKnot(uIndex, knot);
    }

    /**
     * Changes all the U-knots of the surface.
     * The multiplicity of the knots are not modified.
     *
     * Raised if there is an index such that UK (Index+1) <= UK (Index).
     *
     * Raised if UK.lower() < 1 or UK.upper() > getNumberOfUKnots
     */
    public setUKnots(value: RangedArrayOfDoubles): void {
        this.data.getBasis(true).setKnotRange(value);
        this.dataChanged();
    }

    /**
     * Substitutes the VKnots of range vIndex with K.
     *
     * Raised if vIndex < 1 or vIndex > getNumberOfVKnots
     *
     * Raised if K >= getVKnots(vIndex+1) or K <= getVKnots(vIndex-1)
     */
    public setVKnot(vIndex: number, knot: number): void;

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
    public setVKnot(vIndex: number, knot: number, multiplicity: number): void;
    public setVKnot(...args: unknown[]): void {
        if (args.length === 2) {
            this.setVKnotValue(...(args as [vIndex: number, knot: number]));
            return;
        }
        this.setVKnotValueAndMultiplicity(...(args as [vIndex: number, knot: number, multiplicity: number]));
    }

    private setVKnotValue(vIndex: number, knot: number): void {
        if (this.data.getBasis(false).setKnot(vIndex, knot)) {
            this.dataChanged();
        }
    }

    private setVKnotValueAndMultiplicity(vIndex: number, knot: number, multiplicity: number): void {
        this.increaseVMultiplicity(vIndex, multiplicity);
        this.setVKnot(vIndex, knot);
    }

    /**
     * Changes all the V-knots of the surface.
     * The multiplicity of the knots are not modified.
     *
     * Raised if there is an index such that VK (Index+1) <= VK (Index).
     *
     * Raised if VK.lower() < 1 or VK.upper() > getNumberOfVKnots
     */
    public setVKnots(value: RangedArrayOfDoubles): void {
        this.data.getBasis(false).setKnotRange(value);
        this.dataChanged();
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
    public locateUParameter(
        uParameter: number,
        parametricTolerance: number,
        firstKnotIndex: Int32Array,
        lastKnotIndex: Int32Array,
        withKnotRepetition = false,
    ): void {
        let newParameter = uParameter;
        newParameter = _NurbsSurfaceEvaluation.normalizeParameter(this.data.getUBasis(), newParameter);
        this.data
            .getUBasis()
            .locate(newParameter, parametricTolerance, firstKnotIndex, lastKnotIndex, withKnotRepetition);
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
    public locateVParameter(
        vParameter: number,
        parametricTolerance: number,
        firstKnotIndex: Int32Array,
        lastKnotIndex: Int32Array,
        withKnotRepetition = false,
    ): void {
        let newParameter = vParameter;
        newParameter = _NurbsSurfaceEvaluation.normalizeParameter(this.data.getVBasis(), newParameter);
        this.data
            .getVBasis()
            .locate(newParameter, parametricTolerance, firstKnotIndex, lastKnotIndex, withKnotRepetition);
    }

    /**
     * Substitutes the pole of range (uIndex, vIndex) with P.
     * If the surface is rational the weight of range (uIndex, vIndex)
     * is not modified.
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUPoles or vIndex < 1 or
     * vIndex > getNumberOfVPoles.
     */
    public setPole(uIndex: number, vIndex: number, point: Vector3Dd): void;

    /**
     * Substitutes the pole and the weight of range (uIndex, vIndex)
     * with P and W.
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUPoles or vIndex < 1 or
     * vIndex > getNumberOfVPoles.
     * Raised if weight <= Resolution from the linear algebra package.
     */
    public setPole(uIndex: number, vIndex: number, point: Vector3Dd, weight: number): void;
    public setPole(...args: unknown[]): void {
        if (args.length === 3) {
            this.setPolePoint(...(args as [uIndex: number, vIndex: number, point: Vector3Dd]));
            return;
        }
        this.setPolePointAndWeight(...(args as [uIndex: number, vIndex: number, point: Vector3Dd, weight: number]));
    }

    private setPolePoint(uIndex: number, vIndex: number, point: Vector3Dd): void {
        this.data.setPole(uIndex, vIndex, point);
        this.dataChanged();
    }

    private setPolePointAndWeight(uIndex: number, vIndex: number, point: Vector3Dd, weight: number): void {
        this.setWeight(uIndex, vIndex, weight);
        this.setPole(uIndex, vIndex, point);
    }

    /**
     * Changes a column of poles or a part of this column.
     * Raised if Vindex < 1 or vIndex > getNumberOfVPoles.
     *
     * Raised if linePoles.getLower() < 1 or linePoles.getUpper() > getNumberOfUPoles.
     */
    public setPoleColumn(vIndex: number, linePoles: RangedArray<Vector3Dd>): void;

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
    public setPoleColumn(vIndex: number, linePoles: RangedArray<Vector3Dd>, lineWeights: RangedArrayOfDoubles): void;
    public setPoleColumn(...args: unknown[]): void {
        if (args.length === 2) {
            this.setPoleColumnPoints(...(args as [vIndex: number, linePoles: RangedArray<Vector3Dd>]));
            return;
        }
        this.setPoleColumnPointsAndWeights(
            ...(args as [vIndex: number, linePoles: RangedArray<Vector3Dd>, lineWeights: RangedArrayOfDoubles]),
        );
    }

    private setPoleColumnPoints(vIndex: number, linePoles: RangedArray<Vector3Dd>): void {
        this.data.setPoleLine(false, vIndex, linePoles);
        this.dataChanged();
    }

    private setPoleColumnPointsAndWeights(
        vIndex: number,
        linePoles: RangedArray<Vector3Dd>,
        lineWeights: RangedArrayOfDoubles,
    ): void {
        this.setPoleColumn(vIndex, linePoles);
        this.setWeightColumn(vIndex, lineWeights);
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
    public setPoleRow(uIndex: number, linePoles: RangedArray<Vector3Dd>, lineWeights: RangedArrayOfDoubles): void;

    /**
     * Changes a row of poles or a part of this row.
     * Raised if Uindex < 1 or uIndex > getNumberOfUPoles.
     *
     * Raised if linePoles.getLower() < 1 or linePoles.getUpper() > getNumberOfVPoles.
     */
    public setPoleRow(uIndex: number, linePoles: RangedArray<Vector3Dd>): void;
    public setPoleRow(...args: unknown[]): void {
        if (args.length === 3) {
            this.setPoleRowPointsAndWeights(
                ...(args as [uIndex: number, linePoles: RangedArray<Vector3Dd>, lineWeights: RangedArrayOfDoubles]),
            );
            return;
        }
        this.setPoleRowPoints(...(args as [uIndex: number, linePoles: RangedArray<Vector3Dd>]));
    }

    private setPoleRowPointsAndWeights(
        uIndex: number,
        linePoles: RangedArray<Vector3Dd>,
        lineWeights: RangedArrayOfDoubles,
    ): void {
        this.setPoleRow(uIndex, linePoles);
        this.setWeightRow(uIndex, lineWeights);
    }

    private setPoleRowPoints(uIndex: number, linePoles: RangedArray<Vector3Dd>): void {
        this.data.setPoleLine(true, uIndex, linePoles);
        this.dataChanged();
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
    public setWeight(uIndex: number, vIndex: number, weight: number): void {
        this.data.setWeight(uIndex, vIndex, weight);
        this.dataChanged();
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
    public setWeightColumn(vIndex: number, lineWeights: RangedArrayOfDoubles): void {
        this.data.setWeightLine(false, vIndex, lineWeights);
        this.dataChanged();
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
    public setWeightRow(uIndex: number, lineWeights: RangedArrayOfDoubles): void {
        this.data.setWeightLine(true, uIndex, lineWeights);
        this.dataChanged();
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
    public movePoint(
        uParameter: number,
        vParameter: number,
        point: Vector3Dd,
        uFirstPole: number,
        uLastPole: number,
        vFirstPole: number,
        vLastPole: number,
        uFirstModifiedPole: Int32Array,
        uLastModifiedPole: Int32Array,
        vFirstModifiedPole: Int32Array,
        vLastModifiedPole: Int32Array,
    ): void {
        const displacement = point.subtract(this.evaluatePoint(uParameter, vParameter));
        if (
            _NurbsSurfaceModification.movePoint(
                this.data,
                uParameter,
                vParameter,
                displacement,
                uFirstPole,
                uLastPole,
                vFirstPole,
                vLastPole,
                uFirstModifiedPole,
                uLastModifiedPole,
                vFirstModifiedPole,
                vLastModifiedPole,
            )
        ) {
            this.dataChanged();
        }
    }

    /**
     * Returns true if the first control points row and the last
     * control points row are identical. The tolerance criterion
     * is Resolution from the linear algebra package.
     */
    public isUClosed(): boolean {
        return _NurbsSurfaceEvaluation.isClosed(this.data, true);
    }

    /**
     * Returns true if the first control points column and the
     * last last control points column are identical.
     * The tolerance criterion is Resolution from the linear algebra package.
     */
    public isVClosed(): boolean {
        return _NurbsSurfaceEvaluation.isClosed(this.data, false);
    }

    /**
     * Returns True if the order of continuity of the surface in the
     * U direction is N.
     * Raised if N < 0.
     */
    public hasUContinuityOrder(order: number): boolean {
        return this.data.getUBasis().hasContinuityOrder(order);
    }

    /**
     * Returns True if the order of continuity of the surface
     * in the V direction is N.
     * Raised if N < 0.
     */
    public hasVContinuityOrder(order: number): boolean {
        return this.data.getVBasis().hasContinuityOrder(order);
    }

    /**
     * Returns True if the surface is closed in the U direction
     * and if the B-spline has been turned into a periodic surface
     * using the function setUPeriodic.
     */
    public isUPeriodic(): boolean {
        return this.data.getUBasis().isPeriodic();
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
    public isURational(): boolean {
        return this.data.isURational();
    }

    /**
     * Returns True if the surface is closed in the V direction
     * and if the B-spline has been turned into a periodic
     * surface using the function setVPeriodic.
     */
    public isVPeriodic(): boolean {
        return this.data.getVBasis().isPeriodic();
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
    public isVRational(): boolean {
        return this.data.isVRational();
    }

    /**
     * Returns the parametric bounds of the surface.
     * Warnings :
     * These parametric values are the bounds of the array of
     * knots UKnots and VKnots only if the first knots and the
     * last knots have a multiplicity equal to UDegree + 1 or
     * VDegree + 1
     */
    public computeBounds(
        uFirstParameter: Float64Array,
        uLastParameter: Float64Array,
        vFirstParameter: Float64Array,
        vLastParameter: Float64Array,
    ): void {
        uFirstParameter[0] = this.data.getUBasis().getFirstParameter();
        uLastParameter[0] = this.data.getUBasis().getLastParameter();
        vFirstParameter[0] = this.data.getVBasis().getFirstParameter();
        vLastParameter[0] = this.data.getVBasis().getLastParameter();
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
    public getContinuity(): ContinuityOrder {
        const uContinuity = this.data.getUBasis().getContinuity();
        const vContinuity = this.data.getVBasis().getContinuity();
        return vContinuity < uContinuity ? vContinuity : uContinuity;
    }

    /**
     * Computes the Index of the UKnots which gives the first
     * parametric value of the surface in the U direction.
     * The UIso curve corresponding to this value is a
     * boundary curve of the surface.
     */
    public getFirstUKnotIndex(): number {
        return this.data.getUBasis().getFirstKnotIndex();
    }

    /**
     * Computes the Index of the VKnots which gives the
     * first parametric value of the surface in the V direction.
     * The VIso curve corresponding to this knot is a boundary
     * curve of the surface.
     */
    public getFirstVKnotIndex(): number {
        return this.data.getVBasis().getFirstKnotIndex();
    }

    /**
     * Computes the Index of the UKnots which gives the
     * last parametric value of the surface in the U direction.
     * The UIso curve corresponding to this knot is a boundary
     * curve of the surface.
     */
    public getLastUKnotIndex(): number {
        return this.data.getUBasis().getLastKnotIndex();
    }

    /**
     * Computes the Index of the VKnots which gives the
     * last parametric value of the surface in the V direction.
     * The VIso curve corresponding to this knot is a
     * boundary curve of the surface.
     */
    public getLastVKnotIndex(): number {
        return this.data.getVBasis().getLastKnotIndex();
    }

    /** Returns the number of knots in the U direction. */
    public getNumberOfUKnots(): number {
        return this.data.getUBasis().getKnots().getLength();
    }

    /** Returns number of poles in the U direction. */
    public getNumberOfUPoles(): number {
        return this.data.getNumberOfUPoles();
    }

    /** Returns the number of knots in the V direction. */
    public getNumberOfVKnots(): number {
        return this.data.getVBasis().getKnots().getLength();
    }

    /** Returns the number of poles in the V direction. */
    public getNumberOfVPoles(): number {
        return this.data.getNumberOfVPoles();
    }

    /**
     * Returns the pole of range (uIndex, vIndex).
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUPoles or vIndex < 1 or
     * vIndex > getNumberOfVPoles.
     */
    public getPole(uIndex: number, vIndex: number): Vector3Dd {
        if (
            uIndex < 1 ||
            uIndex > this.data.getNumberOfUPoles() ||
            vIndex < 1 ||
            vIndex > this.data.getNumberOfVPoles()
        ) {
            throw new IndexOutOfBoundsException("NurbsSurface.getPole");
        }
        return this.data.getPoles().getValue(uIndex, vIndex);
    }

    /** Returns the poles of the B-spline surface. */
    public getPoles(): RangedArray2D<Vector3Dd> {
        return this.data.getPoles();
    }

    /**
     * Returns the degree of the normalized B-splines Ni,n in the U
     * direction.
     */
    public getUDegree(): number {
        return this.data.getUBasis().getDegree();
    }

    /**
     * Returns the Knot value of range uIndex.
     * Raised if uIndex < 1 or uIndex > getNumberOfUKnots
     */
    public getUKnot(uIndex: number): number {
        return NurbsSurface.getChecked(this.data.getUBasis().getKnots(), uIndex);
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
    public getUKnotDistribution(): BSplineKnotDistribution {
        return this.data.getUBasis().getKnotDistribution();
    }

    /** Returns the knots in the U direction. */
    public getUKnots(): RangedArrayOfDoubles {
        return this.data.getUBasis().getKnots();
    }

    /**
     * Returns the uknots sequence.
     * In this sequence the knots with a multiplicity greater than 1
     * are repeated.
     * Example :
     * Ku = {k1, k1, k1, k2, k3, k3, k4, k4, k4}
     */
    public getUKnotSequence(): RangedArrayOfDoubles {
        return this.data.getUBasis().getFlatKnots();
    }

    /**
     * Returns the multiplicity value of knot of range uIndex in
     * the u direction.
     * Raised if uIndex < 1 or uIndex > getNumberOfUKnots.
     */
    public getUMultiplicity(uIndex: number): number {
        return NurbsSurface.getChecked(this.data.getUBasis().getMultiplicities(), uIndex);
    }

    /** Returns the multiplicities of the knots in the U direction. */
    public getUMultiplicities(): RangedArrayOfInts {
        return this.data.getUBasis().getMultiplicities();
    }

    /**
     * Returns the degree of the normalized B-splines Ni,d in the
     * V direction.
     */
    public getVDegree(): number {
        return this.data.getVBasis().getDegree();
    }

    /**
     * Returns the Knot value of range vIndex.
     * Raised if vIndex < 1 or vIndex > getNumberOfVKnots
     */
    public getVKnot(vIndex: number): number {
        return NurbsSurface.getChecked(this.data.getVBasis().getKnots(), vIndex);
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
    public getVKnotDistribution(): BSplineKnotDistribution {
        return this.data.getVBasis().getKnotDistribution();
    }

    /** Returns the knots in the V direction. */
    public getVKnots(): RangedArrayOfDoubles {
        return this.data.getVBasis().getKnots();
    }

    /**
     * Returns the vknots sequence.
     * In this sequence the knots with a multiplicity greater than 1
     * are repeated.
     * Example :
     * Ku = {k1, k1, k1, k2, k3, k3, k4, k4, k4}
     */
    public getVKnotSequence(): RangedArrayOfDoubles {
        return this.data.getVBasis().getFlatKnots();
    }

    /**
     * Returns the multiplicity value of knot of range vIndex in
     * the v direction.
     * Raised if vIndex < 1 or vIndex > getNumberOfVKnots
     */
    public getVMultiplicity(vIndex: number): number {
        return NurbsSurface.getChecked(this.data.getVBasis().getMultiplicities(), vIndex);
    }

    /** Returns the multiplicities of the knots in the V direction. */
    public getVMultiplicities(): RangedArrayOfInts {
        return this.data.getVBasis().getMultiplicities();
    }

    /**
     * Returns the weight value of range uIndex, vIndex.
     *
     * Raised if uIndex < 1 or uIndex > getNumberOfUPoles or vIndex < 1
     * or vIndex > getNumberOfVPoles.
     */
    public getWeight(uIndex: number, vIndex: number): number {
        if (
            uIndex < 1 ||
            uIndex > this.data.getNumberOfUPoles() ||
            vIndex < 1 ||
            vIndex > this.data.getNumberOfVPoles()
        ) {
            throw new IndexOutOfBoundsException("NurbsSurface.getWeight");
        }
        return this.data.isRational() ? this.data.getWeightsArray().getValue(uIndex, vIndex) : 1.0;
    }

    /**
     * Returns a const reference to the weights array.
     * For rational surfaces: the internal owning weights array.
     * For non-rational surfaces: a non-owning view of unit weights from BSplineSurfaceAlgorithms.
     * The array is always sized to match getNumberOfUPoles() x getNumberOfVPoles().
     * @warning Do NOT modify elements through the returned reference.
     */
    public getWeightsArray(): RangedArray2DOfDoubles {
        return this.data.getWeightsArray();
    }

    /**
     * Returns the weights of the B-spline surface.
     * value and derivatives computation
     */
    public getWeights(): RangedArray2DOfDoubles | null {
        return this.data.getWeights();
    }

    /**
     * Computes the point of parameter (U, V) on the surface.
     * Raises an exception on failure.
     */
    public evaluatePoint(uParameter: number, vParameter: number): Vector3Dd {
        const result: Vector3Dd[] = [new Vector3Dd()];
        if (
            this.alternateEvaluationRef !== null &&
            this.alternateEvaluationRef.tryEvaluatePoint(uParameter, vParameter, result)
        ) {
            return result[0]!;
        }
        return _NurbsSurfaceEvaluation.evaluatePoint(this.data, uParameter, vParameter);
    }

    /**
     * Computes the point and first partial derivatives at (U, V).
     * Raises an exception if the surface continuity is not C1.
     */
    public evaluateUpToFirstDerivative(
        uParameter: number,
        vParameter: number,
    ): DifferentiableSurface.ValuesUpToFirstDerivative {
        const result = new DifferentiableSurface.ValuesUpToFirstDerivative();
        if (
            this.alternateEvaluationRef !== null &&
            this.alternateEvaluationRef.tryEvaluateUpToFirstDerivative(uParameter, vParameter, result)
        ) {
            return result;
        }
        return _NurbsSurfaceEvaluation.evaluateUpToFirstDerivative(this.data, uParameter, vParameter);
    }

    /**
     * Computes the point and partial derivatives up to 2nd order at (U, V).
     * Raises an exception if the surface continuity is not C2.
     */
    public evaluateUpToSecondDerivative(
        uParameter: number,
        vParameter: number,
    ): DifferentiableSurface.ValuesUpToSecondDerivative {
        const result = new DifferentiableSurface.ValuesUpToSecondDerivative();
        if (
            this.alternateEvaluationRef !== null &&
            this.alternateEvaluationRef.tryEvaluateUpToSecondDerivative(uParameter, vParameter, result)
        ) {
            return result;
        }
        return _NurbsSurfaceEvaluation.evaluateUpToSecondDerivative(this.data, uParameter, vParameter);
    }

    /**
     * Computes the point and partial derivatives up to 3rd order at (U, V).
     * Raises an exception if the surface continuity is not C3.
     */
    public evaluateUpToThirdDerivative(
        uParameter: number,
        vParameter: number,
    ): DifferentiableSurface.ValuesUpToThirdDerivative {
        const result = new DifferentiableSurface.ValuesUpToThirdDerivative();
        if (
            this.alternateEvaluationRef !== null &&
            this.alternateEvaluationRef.tryEvaluateUpToThirdDerivative(uParameter, vParameter, result)
        ) {
            return result;
        }
        return _NurbsSurfaceEvaluation.evaluateUpToThirdDerivative(this.data, uParameter, vParameter);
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
    public evaluateDerivative(
        uParameter: number,
        vParameter: number,
        uDerivativeOrder: number,
        vDerivativeOrder: number,
    ): Vector3Dd {
        if (uDerivativeOrder + vDerivativeOrder < 1 || uDerivativeOrder < 0 || vDerivativeOrder < 0) {
            throw new IllegalArgumentException("The orders of the derivative are negative, or both zero");
        }
        const result: Vector3Dd[] = [new Vector3Dd()];
        if (
            this.alternateEvaluationRef !== null &&
            this.alternateEvaluationRef.tryEvaluateDerivative(
                uParameter,
                vParameter,
                uDerivativeOrder,
                vDerivativeOrder,
                result,
            )
        ) {
            return result[0]!;
        }
        return _NurbsSurfaceEvaluation.evaluateDerivative(
            this.data,
            uParameter,
            vParameter,
            uDerivativeOrder,
            vDerivativeOrder,
        );
    }

    /** Raised if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex. */
    public computeLocalPoint(
        uParameter: number,
        vParameter: number,
        firstUKnotIndex: number,
        lastUKnotIndex: number,
        firstVKnotIndex: number,
        lastVKnotIndex: number,
    ): Vector3Dd {
        return this.evaluateLocalPoint(
            uParameter,
            vParameter,
            firstUKnotIndex,
            lastUKnotIndex,
            firstVKnotIndex,
            lastVKnotIndex,
        );
    }

    /**
     * Raised if the local continuity of the surface is not C1
     * between the knots firstUKnotIndex, lastUKnotIndex and firstVKnotIndex, lastVKnotIndex.
     * Raised if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex.
     */
    public computeLocalUpToFirstDerivative(
        uParameter: number,
        vParameter: number,
        firstUKnotIndex: number,
        lastUKnotIndex: number,
        firstVKnotIndex: number,
        lastVKnotIndex: number,
    ): DifferentiableSurface.ValuesUpToFirstDerivative {
        return _NurbsSurfaceEvaluation.evaluateLocalUpToFirstDerivative(
            this.data,
            uParameter,
            vParameter,
            new _NurbsSurfaceEvaluation.KnotRectangle(firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex),
        );
    }

    /**
     * Raised if the local continuity of the surface is not C2
     * between the knots firstUKnotIndex, lastUKnotIndex and firstVKnotIndex, lastVKnotIndex.
     * Raised if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex.
     */
    public computeLocalUpToSecondDerivative(
        uParameter: number,
        vParameter: number,
        firstUKnotIndex: number,
        lastUKnotIndex: number,
        firstVKnotIndex: number,
        lastVKnotIndex: number,
    ): DifferentiableSurface.ValuesUpToSecondDerivative {
        return _NurbsSurfaceEvaluation.evaluateLocalUpToSecondDerivative(
            this.data,
            uParameter,
            vParameter,
            new _NurbsSurfaceEvaluation.KnotRectangle(firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex),
        );
    }

    /**
     * Raised if the local continuity of the surface is not C3
     * between the knots firstUKnotIndex, lastUKnotIndex and firstVKnotIndex, lastVKnotIndex.
     * Raised if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex.
     */
    public computeLocalUpToThirdDerivative(
        uParameter: number,
        vParameter: number,
        firstUKnotIndex: number,
        lastUKnotIndex: number,
        firstVKnotIndex: number,
        lastVKnotIndex: number,
    ): DifferentiableSurface.ValuesUpToThirdDerivative {
        return _NurbsSurfaceEvaluation.evaluateLocalUpToThirdDerivative(
            this.data,
            uParameter,
            vParameter,
            new _NurbsSurfaceEvaluation.KnotRectangle(firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex),
        );
    }

    /**
     * Raised if the local continuity of the surface is not CNu
     * between the knots firstUKnotIndex, lastUKnotIndex and CNv between the knots
     * firstVKnotIndex, lastVKnotIndex.
     * Raised if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex.
     */
    public evaluateLocalDerivative(
        uParameter: number,
        vParameter: number,
        firstUKnotIndex: number,
        lastUKnotIndex: number,
        firstVKnotIndex: number,
        lastVKnotIndex: number,
        uDerivativeOrder: number,
        vDerivativeOrder: number,
    ): Vector3Dd {
        return _NurbsSurfaceEvaluation.evaluateLocalDerivative(
            this.data,
            uParameter,
            vParameter,
            new _NurbsSurfaceEvaluation.KnotRectangle(firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex),
            uDerivativeOrder,
            vDerivativeOrder,
        );
    }

    /**
     * Computes the point of parameter U, V on the BSpline surface patch
     * defines between the knots UK1 UK2, VK1, VK2. U can be out of the
     * bounds [Knot UK1, Knot UK2] and V can be outof the bounds
     * [Knot VK1, Knot VK2] but for the computation we only use the
     * definition of the surface between these knot values.
     * Raises if firstUKnotIndex = lastUKnotIndex or firstVKnotIndex = lastVKnotIndex.
     */
    public evaluateLocalPoint(
        uParameter: number,
        vParameter: number,
        firstUKnotIndex: number,
        lastUKnotIndex: number,
        firstVKnotIndex: number,
        lastVKnotIndex: number,
    ): Vector3Dd {
        return _NurbsSurfaceEvaluation.evaluateLocalPoint(
            this.data,
            uParameter,
            vParameter,
            new _NurbsSurfaceEvaluation.KnotRectangle(firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex),
        );
    }

    /**
     * Computes the U isoparametric curve.
     * If checkRational=False, no try to make it non-rational.
     */
    /// OWN (return): new curve; the caller deletes it.
    public getUIsoparametricCurve(uParameter: number, checkRational = true): NurbsCurve {
        return new NurbsCurve(
            _NurbsSurfaceEvaluation.extractIsoparametricCurve(this.data, true, uParameter, checkRational),
        );
    }

    /**
     * Computes the V isoparametric curve.
     * If checkRational=False, no try to make it non-rational.
     */
    /// OWN (return): new curve; the caller deletes it.
    public getVIsoparametricCurve(vParameter: number, checkRational = true): NurbsCurve {
        return new NurbsCurve(
            _NurbsSurfaceEvaluation.extractIsoparametricCurve(this.data, false, vParameter, checkRational),
        );
    }

    /** Multiplies each pole by an affine matrix, with its translation in the last column. */
    public transform(matrix: Matrix4x4d): void {
        this.dataChanged();
        this.data.transform(matrix);
    }

    /**
     * Returns the value of the maximum degree of the normalized
     * B-spline basis functions in the u and v directions.
     */
    public static getMaximumDegree(): number {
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
    public computeParametricTolerance(tolerance3D: number, uTolerance: Float64Array, vTolerance: Float64Array): void {
        if (!this.resolutionKnown) {
            const uValue = new Float64Array(1);
            const vValue = new Float64Array(1);
            _NurbsSurfaceEvaluation.computeResolution(this.data, uValue, vValue);
            this.uResolution = uValue[0]!;
            this.vResolution = vValue[0]!;
            this.resolutionKnown = true;
        }
        uTolerance[0] = tolerance3D * this.uResolution;
        vTolerance[0] = tolerance3D * this.vResolution;
    }

    /** Creates a new object which is a copy of this BSpline surface. */
    /// OWN (return): new object; the caller deletes it. It has the same alternate evaluation, which it does not own.
    public copy(): NurbsSurface {
        return new NurbsSurface(this);
    }

    /** The same as copy. */
    /// OWN (return): new object; the caller deletes it.
    public override copyGeometry(): Geometry {
        return this.copy();
    }

    /**
     * The box of the poles. It contains the surface in the intervals of its parameters, because the weights are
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
        let minimum = poles.getValue(poles.getLowerRow(), poles.getLowerCol());
        let maximum = minimum;
        for (let row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
            for (let column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                const pole = poles.getValue(row, column);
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
        }
        return [minimum.x(), minimum.y(), minimum.z(), maximum.x(), maximum.y(), maximum.z()];
    }

    /**
     * The boundary representation of the surface, with the deflections of NurbsSurfaceGrid: a solid if the surface has
     * no border, and otherwise a lamina of two sheets, or null when it can not be built. See
     * NurbsSurfaceGrid.createPolyhedralBoundedSolid.
     */
    public exportToPolyhedralBoundedSolid(): PolyhedralBoundedSolid | null;

    /**
     * The same, with the largest angle that the normal turns between two lines, in radians, and the largest distance to
     * the surface, as a fraction of the diagonal of its box.
     */
    public exportToPolyhedralBoundedSolid(
        angularDeflection: number,
        relativeDeflection: number,
    ): PolyhedralBoundedSolid | null;
    public exportToPolyhedralBoundedSolid(
        angularDeflection?: number,
        relativeDeflection?: number,
    ): PolyhedralBoundedSolid | null {
        return new NurbsSurfaceGrid(this, angularDeflection, relativeDeflection).createPolyhedralBoundedSolid();
    }

    /** There is no intersection of a ray with a NURBS surface yet: always false. */
    public override doIntersectionFirstHit(_inRay: GeometryRay, _outHitRef: GeometryRayHit): boolean {
        return false;
    }

    /**
     * Returns the period of this surface in the u parametric direction.
     * Raises if the surface is not uperiodic.
     */
    public getUPeriod(): number {
        if (!this.isUPeriodic()) {
            throw new NoSuchElementException("DifferentiableSurface.getUPeriod");
        }

        const uFirstParameter = new Float64Array(1);
        const uLastParameter = new Float64Array(1);
        const vFirstParameter = new Float64Array(1);
        const vLastParameter = new Float64Array(1);
        this.computeBounds(uFirstParameter, uLastParameter, vFirstParameter, vLastParameter);
        return uLastParameter[0]! - uFirstParameter[0]!;
    }

    /**
     * Returns the period of this surface in the v parametric direction.
     * raises if the surface is not vperiodic.
     */
    public getVPeriod(): number {
        if (!this.isVPeriodic()) {
            throw new NoSuchElementException("DifferentiableSurface.getVPeriod");
        }

        const uFirstParameter = new Float64Array(1);
        const uLastParameter = new Float64Array(1);
        const vFirstParameter = new Float64Array(1);
        const vLastParameter = new Float64Array(1);
        this.computeBounds(uFirstParameter, uLastParameter, vFirstParameter, vLastParameter);
        return vLastParameter[0]! - vFirstParameter[0]!;
    }

    /** Computes the point of parameter (U, V). */
    public computePoint(uParameter: number, vParameter: number): Vector3Dd {
        return this.evaluatePoint(uParameter, vParameter);
    }

    /** Computes the point and first partial derivatives. */
    public computeUpToFirstDerivative(
        uParameter: number,
        vParameter: number,
    ): DifferentiableSurface.ValuesUpToFirstDerivative {
        return this.evaluateUpToFirstDerivative(uParameter, vParameter);
    }

    /** Computes the point and partial derivatives up to 2nd order. */
    public computeUpToSecondDerivative(
        uParameter: number,
        vParameter: number,
    ): DifferentiableSurface.ValuesUpToSecondDerivative {
        return this.evaluateUpToSecondDerivative(uParameter, vParameter);
    }

    /** Computes the point and partial derivatives up to 3rd order. */
    public computeUpToThirdDerivative(
        uParameter: number,
        vParameter: number,
    ): DifferentiableSurface.ValuesUpToThirdDerivative {
        return this.evaluateUpToThirdDerivative(uParameter, vParameter);
    }

    /** Computes the derivative of order Nu in U and Nv in V. */
    public computeDerivative(
        uParameter: number,
        vParameter: number,
        uDerivativeOrder: number,
        vDerivativeOrder: number,
    ): Vector3Dd {
        return this.evaluateDerivative(uParameter, vParameter, uDerivativeOrder, vDerivativeOrder);
    }

    /** Computes the point of parameter (U, V) on the surface. */
    public getValue(uParameter: number, vParameter: number): Vector3Dd {
        return this.evaluatePoint(uParameter, vParameter);
    }

    /** Forgets what was known about the surface when its data change. */
    private dataChanged(): void {
        this.clearAlternateEvaluation();
        this.resolutionKnown = false;
    }

    /** Interval of a parameter, with a tolerance that is not lower than the precision of its ends. */
    private static makeInterval(first: number, last: number, tolerance: number): _NurbsSurfaceModification.Interval {
        if (last < first) {
            throw new InvalidNurbsSegmentException("NurbsSurface.segment");
        }
        const precision = JavaMath.ulp(Math.max(Math.abs(last), Math.abs(first)));
        return new _NurbsSurfaceModification.Interval(first, last, Math.max(precision, tolerance), true);
    }

    /** The same interval, that is only cut if its ends are not the ones of the knots. */
    private static cutIfNeeded(
        basis: BSplineBasis,
        interval: _NurbsSurfaceModification.Interval,
    ): _NurbsSurfaceModification.Interval {
        const tolerance = interval.getTolerance();
        return new _NurbsSurfaceModification.Interval(
            interval.getFirst(),
            interval.getLast(),
            tolerance,
            Math.abs(interval.getFirst() - basis.getKnots().getFirst()) > tolerance ||
                Math.abs(interval.getLast() - basis.getKnots().getLast()) > tolerance,
        );
    }

    /** The value, if the index is in the array. */
    private static getChecked(array: RangedArrayOfDoubles | RangedArrayOfInts, index: number): number {
        if (index < 1 || index > array.getLength()) {
            throw new IndexOutOfBoundsException("NurbsSurface: index of knot out of range");
        }
        return array.getValue(index);
    }
}
