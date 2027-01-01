#ifndef __B_SPLINE_SURFACE_DEFORM__
#define __B_SPLINE_SURFACE_DEFORM__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * Moves poles of a B-spline surface so that one of its points reaches a given position.
 *
 * It was part of the `BSplSLib` of OCCT.
 */
class BSplineSurfaceDeformation {
public:
    /**
     * Find the new poles which allows an old point (with a
     * given u,v as parameters) to reach a new position
     * uFirstPole,uLastPole indicate the range of poles we can
     * move for U
     * (1, UNbPoles-1) or (2, UNbPoles) -> no constraint
     * for one side in U
     * (2, UNbPoles-1) -> the ends are enforced for U
     * don't enter (1,getNumberOfPoles) and (1,VNbPoles)
     * -> error: rigid move
     * if problem in BSplineBasis calculation, or if the poles
     * of the ranges have no influence on the point, no change
     * for the surface and
     * uFirstModifiedPole, vLastModifiedPole = 0
     * vFirstModifiedPole, vLastModifiedPole = 0
     * In a periodic direction the first index is greater than
     * the last one if the poles that move pass from the last
     * one to the first one
     */
    static void movePoint(const double uParameter, const double vParameter, const Vector3Dd& displacement,
        const int uFirstPole, const int uLastPole, const int vFirstPole, const int vLastPole, const int uDegree,
        const int vDegree, const BOOLEAN rational, const RangedArray2D<Vector3Dd>& poles,
        const RangedArray2D<double>& weights, const RangedArray<double>& uFlatKnots,
        const RangedArray<double>& vFlatKnots, int& uFirstModifiedPole, int& uLastModifiedPole, int& vFirstModifiedPole,
        int& vLastModifiedPole, RangedArray2D<Vector3Dd>& newPoles);
};

#endif
