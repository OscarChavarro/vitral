#ifndef __ALTERNATE_SURFACE_EVALUAT__
#define __ALTERNATE_SURFACE_EVALUAT__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/DifferentiableSurface.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * Another way to evaluate a surface, that a client attaches to it: for example, the same surface with simpler formulas. The surface
 * asks it first, and evaluates itself when the answer is false.
 */
class AlternateSurfaceEvaluation {
public:
    virtual ~AlternateSurfaceEvaluation() {}

    virtual BOOLEAN tryEvaluatePoint(const double uParameter, const double vParameter, Vector3Dd& result) = 0;
    virtual BOOLEAN tryEvaluateUpToFirstDerivative(
        const double uParameter, const double vParameter, DifferentiableSurface::ValuesUpToFirstDerivative& result) = 0;
    virtual BOOLEAN tryEvaluateUpToSecondDerivative(const double uParameter, const double vParameter,
        DifferentiableSurface::ValuesUpToSecondDerivative& result) = 0;
    virtual BOOLEAN tryEvaluateUpToThirdDerivative(
        const double uParameter, const double vParameter, DifferentiableSurface::ValuesUpToThirdDerivative& result) = 0;
    virtual BOOLEAN tryEvaluateDerivative(const double uParameter, const double vParameter, const int uDerivativeOrder,
        const int vDerivativeOrder, Vector3Dd& result) = 0;

    /** Throws a RuntimeException when it can not be attached to that surface. */
    virtual void validate(const DifferentiableSurface* user) = 0;
};

#endif
