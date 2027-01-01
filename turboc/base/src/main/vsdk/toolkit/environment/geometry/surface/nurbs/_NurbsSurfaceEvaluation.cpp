#include "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceEvaluation.h"

#include <math.h>

#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsTolerances.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveData.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/DifferentiableSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceData.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasis.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineSurfaceAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineSurfaceParametricTolerance.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"

/**
 * Index of the flat knot where the interval of the parameter starts. Takes the parameter inside of the domain. The flat knots
 * select the interval of the correct side near of repeated knots.
 */
static int
locateSpan(const BSplineBasis& basis, double& parameter)
{
    int span = 0;
    const double original = parameter;
    _NurbsSurfaceEvaluation::normalizeParameter(basis, parameter);
    BSplineKnotAlgorithms::locateParameter(basis.getDegree(), basis.getFlatKnots(),
        BSplineKnotAlgorithms::noMultiplicities(), original, basis.isPeriodic(), span, parameter);
    return span;
}

/** Index of the knot, inside of the rectangle, where the interval of the parameter starts. */
static int
locateLocalSpan(const _NurbsSurfaceData& surface, const BOOLEAN inUDirection, double& parameter,
    const _NurbsSurfaceEvaluation::KnotRectangle& knots)
{
    if (knots.getFirst(inUDirection) == knots.getLast(inUDirection)) {
        throw InvalidBSplineException("_NurbsSurfaceEvaluation: the interval of knots is empty");
    }
    const BSplineBasis& basis = surface.getBasis(inUDirection);
    int span = 0;
    const double original = parameter;
    BSplineKnotAlgorithms::locateParameter(basis.getDegree(), basis.getKnots(), basis.getMultiplicities(), original,
        basis.isPeriodic(), knots.getFirst(inUDirection), knots.getLast(inUDirection), span, parameter);
    return span;
}

void
_NurbsSurfaceEvaluation::normalizeParameter(const BSplineBasis& basis, double& parameter)
{
    if (!basis.isPeriodic()) {
        return;
    }
    const double lastParameter = basis.getLastParameter();
    const double firstParameter = basis.getFirstParameter();
    const double period = lastParameter - firstParameter;
    if (period <= fabs(Math::ulp(parameter))) {
        throw IndexOutOfBoundsException("NurbsSurface::normalizeParameters: parameter is too great number");
    }

    const BOOLEAN isLess = firstParameter - parameter > 0;
    const BOOLEAN isGreater = parameter - lastParameter > 0;
    if (isLess || isGreater) {
        double numberOfPeriods;
        modf((isLess ? lastParameter - parameter : firstParameter - parameter) / period, &numberOfPeriods);
        parameter += numberOfPeriods * period;
    }
}

Vector3Dd
_NurbsSurfaceEvaluation::evaluatePoint(const _NurbsSurfaceData& surface, double uParameter, double vParameter)
{
    const BSplineBasis& uBasis = surface.getUBasis();
    const BSplineBasis& vBasis = surface.getVBasis();
    normalizeParameter(uBasis, uParameter);
    normalizeParameter(vBasis, vParameter);
    Vector3Dd point;
    BSplineSurfaceAlgorithms::computePoint(uParameter, vParameter, 0, 0, surface.getPoles(), surface.getWeights(),
        uBasis.getFlatKnots(), vBasis.getFlatKnots(), BSplineKnotAlgorithms::noMultiplicities(),
        BSplineKnotAlgorithms::noMultiplicities(), uBasis.getDegree(), vBasis.getDegree(), surface.isURational(),
        surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic(), point);
    return point;
}

DifferentiableSurface::ValuesUpToFirstDerivative
_NurbsSurfaceEvaluation::evaluateUpToFirstDerivative(
    const _NurbsSurfaceData& surface, double uParameter, double vParameter)
{
    const BSplineBasis& uBasis = surface.getUBasis();
    const BSplineBasis& vBasis = surface.getVBasis();
    const int uSpan = locateSpan(uBasis, uParameter);
    const int vSpan = locateSpan(vBasis, vParameter);
    DifferentiableSurface::ValuesUpToFirstDerivative result;
    BSplineSurfaceAlgorithms::computeUpToFirstDerivative(uParameter, vParameter, uSpan, vSpan, surface.getPoles(),
        surface.getWeights(), uBasis.getFlatKnots(), vBasis.getFlatKnots(), BSplineKnotAlgorithms::noMultiplicities(),
        BSplineKnotAlgorithms::noMultiplicities(), uBasis.getDegree(), vBasis.getDegree(), surface.isURational(),
        surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic(), result.changePoint(),
        result.changeFirstDerivativeU(), result.changeFirstDerivativeV());
    return result;
}

DifferentiableSurface::ValuesUpToSecondDerivative
_NurbsSurfaceEvaluation::evaluateUpToSecondDerivative(
    const _NurbsSurfaceData& surface, double uParameter, double vParameter)
{
    const BSplineBasis& uBasis = surface.getUBasis();
    const BSplineBasis& vBasis = surface.getVBasis();
    const int uSpan = locateSpan(uBasis, uParameter);
    const int vSpan = locateSpan(vBasis, vParameter);
    DifferentiableSurface::ValuesUpToSecondDerivative result;
    BSplineSurfaceAlgorithms::computeUpToSecondDerivative(uParameter, vParameter, uSpan, vSpan, surface.getPoles(),
        surface.getWeights(), uBasis.getFlatKnots(), vBasis.getFlatKnots(), BSplineKnotAlgorithms::noMultiplicities(),
        BSplineKnotAlgorithms::noMultiplicities(), uBasis.getDegree(), vBasis.getDegree(), surface.isURational(),
        surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic(), result.changePoint(),
        result.changeFirstDerivativeU(), result.changeFirstDerivativeV(), result.changeSecondDerivativeU(),
        result.changeSecondDerivativeV(), result.changeMixedDerivativeUV());
    return result;
}

DifferentiableSurface::ValuesUpToThirdDerivative
_NurbsSurfaceEvaluation::evaluateUpToThirdDerivative(
    const _NurbsSurfaceData& surface, const double uParameter, const double vParameter)
{
    const BSplineBasis& uBasis = surface.getUBasis();
    const BSplineBasis& vBasis = surface.getVBasis();
    DifferentiableSurface::ValuesUpToThirdDerivative result;
    BSplineSurfaceAlgorithms::computeUpToThirdDerivative(uParameter, vParameter, 0, 0, surface.getPoles(),
        surface.getWeights(), uBasis.getFlatKnots(), vBasis.getFlatKnots(), BSplineKnotAlgorithms::noMultiplicities(),
        BSplineKnotAlgorithms::noMultiplicities(), uBasis.getDegree(), vBasis.getDegree(), surface.isURational(),
        surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic(), result.changePoint(),
        result.changeFirstDerivativeU(), result.changeFirstDerivativeV(), result.changeSecondDerivativeU(),
        result.changeSecondDerivativeV(), result.changeMixedDerivativeUV(), result.changeThirdDerivativeU(),
        result.changeThirdDerivativeV(), result.changeMixedDerivativeUUV(), result.changeMixedDerivativeUVV());
    return result;
}

Vector3Dd
_NurbsSurfaceEvaluation::evaluateDerivative(const _NurbsSurfaceData& surface, const double uParameter,
    const double vParameter, const int uDerivativeOrder, const int vDerivativeOrder)
{
    const BSplineBasis& uBasis = surface.getUBasis();
    const BSplineBasis& vBasis = surface.getVBasis();
    Vector3Dd derivative;
    BSplineSurfaceAlgorithms::computeDerivative(uParameter, vParameter, uDerivativeOrder, vDerivativeOrder, 0, 0,
        surface.getPoles(), surface.getWeights(), uBasis.getFlatKnots(), vBasis.getFlatKnots(),
        BSplineKnotAlgorithms::noMultiplicities(), BSplineKnotAlgorithms::noMultiplicities(), uBasis.getDegree(),
        vBasis.getDegree(), surface.isURational(), surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic(),
        derivative);
    return derivative;
}

Vector3Dd
_NurbsSurfaceEvaluation::evaluateLocalPoint(
    const _NurbsSurfaceData& surface, double uParameter, double vParameter, const KnotRectangle& knots)
{
    const BSplineBasis& uBasis = surface.getUBasis();
    const BSplineBasis& vBasis = surface.getVBasis();
    const int uSpan = locateLocalSpan(surface, TRUE, uParameter, knots);
    const int vSpan = locateLocalSpan(surface, FALSE, vParameter, knots);
    Vector3Dd point;
    BSplineSurfaceAlgorithms::computePoint(uParameter, vParameter, uSpan, vSpan, surface.getPoles(),
        surface.getWeights(), uBasis.getKnots(), vBasis.getKnots(), &uBasis.getMultiplicities(),
        &vBasis.getMultiplicities(), uBasis.getDegree(), vBasis.getDegree(), surface.isURational(),
        surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic(), point);
    return point;
}

DifferentiableSurface::ValuesUpToFirstDerivative
_NurbsSurfaceEvaluation::evaluateLocalUpToFirstDerivative(
    const _NurbsSurfaceData& surface, double uParameter, double vParameter, const KnotRectangle& knots)
{
    const BSplineBasis& uBasis = surface.getUBasis();
    const BSplineBasis& vBasis = surface.getVBasis();
    const int uSpan = locateLocalSpan(surface, TRUE, uParameter, knots);
    const int vSpan = locateLocalSpan(surface, FALSE, vParameter, knots);
    DifferentiableSurface::ValuesUpToFirstDerivative result;
    BSplineSurfaceAlgorithms::computeUpToFirstDerivative(uParameter, vParameter, uSpan, vSpan, surface.getPoles(),
        surface.getWeights(), uBasis.getKnots(), vBasis.getKnots(), &uBasis.getMultiplicities(),
        &vBasis.getMultiplicities(), uBasis.getDegree(), vBasis.getDegree(), surface.isURational(),
        surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic(), result.changePoint(),
        result.changeFirstDerivativeU(), result.changeFirstDerivativeV());
    return result;
}

DifferentiableSurface::ValuesUpToSecondDerivative
_NurbsSurfaceEvaluation::evaluateLocalUpToSecondDerivative(
    const _NurbsSurfaceData& surface, double uParameter, double vParameter, const KnotRectangle& knots)
{
    const BSplineBasis& uBasis = surface.getUBasis();
    const BSplineBasis& vBasis = surface.getVBasis();
    const int uSpan = locateLocalSpan(surface, TRUE, uParameter, knots);
    const int vSpan = locateLocalSpan(surface, FALSE, vParameter, knots);
    DifferentiableSurface::ValuesUpToSecondDerivative result;
    BSplineSurfaceAlgorithms::computeUpToSecondDerivative(uParameter, vParameter, uSpan, vSpan, surface.getPoles(),
        surface.getWeights(), uBasis.getKnots(), vBasis.getKnots(), &uBasis.getMultiplicities(),
        &vBasis.getMultiplicities(), uBasis.getDegree(), vBasis.getDegree(), surface.isURational(),
        surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic(), result.changePoint(),
        result.changeFirstDerivativeU(), result.changeFirstDerivativeV(), result.changeSecondDerivativeU(),
        result.changeSecondDerivativeV(), result.changeMixedDerivativeUV());
    return result;
}

DifferentiableSurface::ValuesUpToThirdDerivative
_NurbsSurfaceEvaluation::evaluateLocalUpToThirdDerivative(
    const _NurbsSurfaceData& surface, double uParameter, double vParameter, const KnotRectangle& knots)
{
    const BSplineBasis& uBasis = surface.getUBasis();
    const BSplineBasis& vBasis = surface.getVBasis();
    const int uSpan = locateLocalSpan(surface, TRUE, uParameter, knots);
    const int vSpan = locateLocalSpan(surface, FALSE, vParameter, knots);
    DifferentiableSurface::ValuesUpToThirdDerivative result;
    BSplineSurfaceAlgorithms::computeUpToThirdDerivative(uParameter, vParameter, uSpan, vSpan, surface.getPoles(),
        surface.getWeights(), uBasis.getKnots(), vBasis.getKnots(), &uBasis.getMultiplicities(),
        &vBasis.getMultiplicities(), uBasis.getDegree(), vBasis.getDegree(), surface.isURational(),
        surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic(), result.changePoint(),
        result.changeFirstDerivativeU(), result.changeFirstDerivativeV(), result.changeSecondDerivativeU(),
        result.changeSecondDerivativeV(), result.changeMixedDerivativeUV(), result.changeThirdDerivativeU(),
        result.changeThirdDerivativeV(), result.changeMixedDerivativeUUV(), result.changeMixedDerivativeUVV());
    return result;
}

Vector3Dd
_NurbsSurfaceEvaluation::evaluateLocalDerivative(const _NurbsSurfaceData& surface, double uParameter, double vParameter,
    const KnotRectangle& knots, const int uDerivativeOrder, const int vDerivativeOrder)
{
    const BSplineBasis& uBasis = surface.getUBasis();
    const BSplineBasis& vBasis = surface.getVBasis();
    const int uSpan = locateLocalSpan(surface, TRUE, uParameter, knots);
    const int vSpan = locateLocalSpan(surface, FALSE, vParameter, knots);
    Vector3Dd derivative;
    BSplineSurfaceAlgorithms::computeDerivative(uParameter, vParameter, uDerivativeOrder, vDerivativeOrder, uSpan,
        vSpan, surface.getPoles(), surface.getWeights(), uBasis.getKnots(), vBasis.getKnots(),
        &uBasis.getMultiplicities(), &vBasis.getMultiplicities(), uBasis.getDegree(), vBasis.getDegree(),
        surface.isURational(), surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic(), derivative);
    return derivative;
}

_NurbsCurveData
_NurbsSurfaceEvaluation::extractIsoparametricCurve(
    const _NurbsSurfaceData& surface, const BOOLEAN constantU, const double parameter, const BOOLEAN checkRational)
{
    const BSplineBasis& basis = surface.getBasis(constantU);
    const BSplineBasis& curveBasis = surface.getBasis(!constantU);
    const int numberOfPoles = surface.getNumberOfPoles(!constantU);
    RangedArray<Vector3Dd> poles(1, numberOfPoles);
    RangedArray<double> weights(1, numberOfPoles);
    BSplineSurfaceAlgorithms::computeIsoparametricCurve(parameter, constantU, surface.getPoles(), surface.getWeights(),
        basis.getFlatKnots(), BSplineKnotAlgorithms::noMultiplicities(), basis.getDegree(), basis.isPeriodic(), poles,
        &weights);
    if (surface.isRational()) {
        return _NurbsCurveData(poles, weights, curveBasis.getKnots(), curveBasis.getMultiplicities(),
            curveBasis.getDegree(), curveBasis.isPeriodic(), checkRational);
    }
    return _NurbsCurveData(
        poles, curveBasis.getKnots(), curveBasis.getMultiplicities(), curveBasis.getDegree(), curveBasis.isPeriodic());
}

BOOLEAN
_NurbsSurfaceEvaluation::isClosed(const _NurbsSurfaceData& surface, const BOOLEAN inUDirection)
{
    const BSplineBasis& basis = surface.getBasis(inUDirection);
    return basis.isPeriodic() ||
        extractIsoparametricCurve(surface, inUDirection, basis.getFirstParameter(), TRUE)
            .isEqual(extractIsoparametricCurve(surface, inUDirection, basis.getLastParameter(), TRUE),
                NurbsTolerances::CONFUSION);
}

void
_NurbsSurfaceEvaluation::computeResolution(const _NurbsSurfaceData& surface, double& uResolution, double& vResolution)
{
    const BSplineBasis& uBasis = surface.getUBasis();
    const BSplineBasis& vBasis = surface.getVBasis();
    BSplineSurfaceParametricTolerance::computeParametricTolerance(surface.getPoles(), surface.getWeights(),
        uBasis.getKnots(), vBasis.getKnots(), uBasis.getMultiplicities(), vBasis.getMultiplicities(),
        uBasis.getDegree(), vBasis.getDegree(), surface.isURational(), surface.isVRational(), uBasis.isPeriodic(),
        vBasis.isPeriodic(), 1., uResolution, vResolution);
}
