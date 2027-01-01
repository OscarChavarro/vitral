#ifndef __B_SPLINE_SURFACE_KNOT_MODIF__
#define __B_SPLINE_SURFACE_KNOT_MODIF__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * Changes the knots or the degree of a B-spline surface in one of its two directions, without changing its shape.
 *
 * A row or a column of poles is one pole of a curve in a space of more dimensions: the algorithms are the ones of the curves.
 *
 * It was part of the `BSplSLib` of OCCT.
 */
class BSplineSurfaceKnotModification {
public:
    /** Copies in poleCoordinates the coordinates of the poles. */
    static void copyPolesToCoordinates(
        const RangedArray2D<Vector3Dd>& poles, RangedArray<double>& poleCoordinates, const BOOLEAN uDirection);

    /** Copies in poleCoordinates the coordinates of the poles. */
    static void copyPolesToCoordinates(const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>& weights,
        RangedArray<double>& poleCoordinates, const BOOLEAN uDirection);

    /** Copies from poleCoordinates the coordinates of the poles. */
    static void copyCoordinatesToPoles(
        const RangedArray<double>& poleCoordinates, RangedArray2D<Vector3Dd>& poles, const BOOLEAN uDirection);

    /** Copies from poleCoordinates the coordinates of the poles. */
    static void copyCoordinatesToPoles(const RangedArray<double>& poleCoordinates, RangedArray2D<Vector3Dd>& poles,
        RangedArray2D<double>& weights, const BOOLEAN uDirection);

    static void insertKnots(const BOOLEAN uDirection, const int degree, const BOOLEAN periodic,
        const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights, const RangedArray<double>& knots,
        const RangedArray<int>& multiplicities, const RangedArray<double>& insertedKnots,
        const RangedArray<int>* insertedMultiplicities, RangedArray2D<Vector3Dd>& newPoles,
        RangedArray2D<double>* newWeights, RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities,
        const double tolerance, const BOOLEAN addMultiplicities = TRUE);

    static BOOLEAN removeKnot(const BOOLEAN uDirection, const int index, const int multiplicity, const int degree,
        const BOOLEAN periodic, const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>& multiplicities, RangedArray2D<Vector3Dd>& newPoles,
        RangedArray2D<double>* newWeights, RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities,
        const double tolerance);

    static void increaseDegree(const BOOLEAN uDirection, const int degree, const int newDegree, const BOOLEAN periodic,
        const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights, const RangedArray<double>& knots,
        const RangedArray<int>& multiplicities, RangedArray2D<Vector3Dd>& newPoles, RangedArray2D<double>* newWeights,
        RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities);

    static void unperiodize(const BOOLEAN uDirection, const int degree, const RangedArray<int>& multiplicities,
        const RangedArray<double>& knots, const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights,
        RangedArray<int>& newMultiplicities, RangedArray<double>& newKnots, RangedArray2D<Vector3Dd>& newPoles,
        RangedArray2D<double>* newWeights);

    /**
     * Reverses the array of poles. last is the Index of
     * the new first getRow( Col) of poles.
     * On a non periodic surface last is
     * poles.getUpper().
     * On a periodic curve last is
     * (number of flat knots - degree - 1)
     * or
     * (sum of multiplicities(but for the last) + degree
     * - 1)
     */
    static void reverse(RangedArray2D<Vector3Dd>& poles, const int last, const BOOLEAN uDirection);

    /** Reverses the array of weights. */
    static void reverse(RangedArray2D<double>& weights, const int last, const BOOLEAN uDirection);
};

#endif
