// Created on: 1993-03-10
// Created by: JCV

#ifndef __BOUNDED_CURVE__
#define __BOUNDED_CURVE__

#include "vsdk/toolkit/environment/geometry/curve/nurbs/DifferentiableCurve.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * The abstract class BoundedCurve describes the
 * common behavior of bounded curves in 3D space. A
 * bounded curve is limited by two finite values of the
 * parameter, termed respectively "first parameter" and
 * "last parameter". The "first parameter" gives the "start
 * point" of the bounded curve, and the "last parameter"
 * gives the "end point" of the bounded curve.
 * The length of a bounded curve is finite.
 * NurbsCurve is the concrete class.
 */
class BoundedCurve : public DifferentiableCurve {

public:
    /** Returns the end point of the curve. */
    virtual Vector3Dd getEndPoint() const = 0;

    /** Returns the start point of the curve. */
    virtual Vector3Dd getStartPoint() const = 0;
};

#endif
