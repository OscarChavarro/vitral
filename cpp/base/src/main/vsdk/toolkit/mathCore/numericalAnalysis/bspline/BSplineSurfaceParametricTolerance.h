#ifndef __B_SPLINE_SURFACE_PARAMETRIC_TOLERANCE__
#define __B_SPLINE_SURFACE_PARAMETRIC_TOLERANCE__

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * Computes the tolerances in the parameters of a B-spline surface that correspond to a tolerance in the space.
 *
 * It was part of the `BSplSLib` of OCCT.
 */
class BSplineSurfaceParametricTolerance {
public:
    /**
     * Given a tolerance in 3D space returns two
     * tolerances, one in U one in V such that for
     * all (u1,v1) and (u0,v0) in the domain of
     * the surface f(u,v) we have :
     * | u1 - u0 | < uTolerance and
     * | v1 - v0 | < vTolerance
     * we have |f (u1,v1) - f (u0,v0)| < tolerance3D
     */
    static void computeParametricTolerance(const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights,
        const RangedArray<double>& uKnots, const RangedArray<double>& vKnots, const RangedArray<int>& uMultiplicities,
        const RangedArray<int>& vMultiplicities, const int uDegree, const int vDegree, const bool uRational,
        const bool vRational, const bool uPeriodic, const bool vPeriodic, const double tolerance3D, double& uTolerance,
        double& vTolerance);
};

#endif
