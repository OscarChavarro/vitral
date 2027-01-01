#ifndef __ALTERNATE_SURFACE_EVALUATION__
#define __ALTERNATE_SURFACE_EVALUATION__

#include "vsdk/toolkit/environment/geometry/surface/nurbs/DifferentiableSurface.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * Another way to evaluate a surface, that a client attaches to it: for example, the same surface with simpler formulas. The surface
 * asks it first, and evaluates itself when the answer is false.
 */
class AlternateSurfaceEvaluation {
public:
    virtual ~AlternateSurfaceEvaluation() = default;

    virtual bool tryEvaluatePoint(const double uParameter, const double vParameter, Vector3Dd& result) = 0;
    virtual bool tryEvaluateUpToFirstDerivative(
        const double uParameter, const double vParameter, DifferentiableSurface::ValuesUpToFirstDerivative& result) = 0;
    virtual bool tryEvaluateUpToSecondDerivative(const double uParameter, const double vParameter,
        DifferentiableSurface::ValuesUpToSecondDerivative& result) = 0;
    virtual bool tryEvaluateUpToThirdDerivative(
        const double uParameter, const double vParameter, DifferentiableSurface::ValuesUpToThirdDerivative& result) = 0;
    virtual bool tryEvaluateDerivative(const double uParameter, const double vParameter, const int uDerivativeOrder,
        const int vDerivativeOrder, Vector3Dd& result) = 0;

    /** Throws a java::RuntimeException when it can not be attached to that surface. */
    virtual void validate(const DifferentiableSurface* user) = 0;
};

#endif
