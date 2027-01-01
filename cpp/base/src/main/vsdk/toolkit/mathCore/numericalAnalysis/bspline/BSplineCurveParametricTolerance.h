#ifndef __B_SPLINE_CURVE_PARAMETRIC_TOLERANCE__
#define __B_SPLINE_CURVE_PARAMETRIC_TOLERANCE__

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * Converts a tolerance in the space of a B-spline curve to a tolerance in its parameter, with an upper bound of the derivative.
 *
 * It was part of the `BSplCLib` of OCCT.
 */
class BSplineCurveParametricTolerance {
public:
    /**
     * given a tolerance in 3D space returns a
     * tolerance in U parameter space such that
     * all u1 and u0 in the domain of the curve f(u)
     * | u1 - u0 | < uTolerance and
     * we have |f (u1) - f (u0)| < tolerance3D
     */
    static void computeParametricTolerance(const double& poles, const int dimension, const int numberOfPoles,
        const RangedArray<double>* weights, const RangedArray<double>& flatKnots, const int degree,
        const double tolerance3D, double& uTolerance);

    /**
     * given a tolerance in 3D space returns a
     * tolerance in U parameter space such that
     * all u1 and u0 in the domain of the curve f(u)
     * | u1 - u0 | < uTolerance and
     * we have |f (u1) - f (u0)| < tolerance3D
     */
    static void computeParametricTolerance(const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights,
        const int numberOfPoles, const RangedArray<double>& flatKnots, const int degree, const double tolerance3D,
        double& uTolerance);

    /**
     * given a tolerance in 3D space returns a
     * tolerance in U parameter space such that
     * all u1 and u0 in the domain of the curve f(u)
     * | u1 - u0 | < uTolerance and
     * we have |f (u1) - f (u0)| < tolerance3D
     */
    static void computeParametricTolerance(const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
        const int numberOfPoles, const RangedArray<double>& flatKnots, const int degree, const double tolerance3D,
        double& uTolerance);
};

#endif
