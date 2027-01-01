// Created on: 1993-03-09
// Created by: JCV

#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"

#include <math.h>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/InvalidNurbsSegmentException.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/AlternateSurfaceEvaluation.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/DifferentiableSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurfaceGrid.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceData.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceEvaluation.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceModification.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasis.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotDistribution.h"
#include "vsdk/toolkit/mathCore/numerics/ContinuityOrder.h"

const Class NurbsSurface::CLASS = { "NurbsSurface", &Surface::CLASS };

const Class*
NurbsSurface::getClass() const
{
    return &CLASS;
}

/** Interval of a parameter, with a tolerance that is not lower than the precision of its ends. */
static _NurbsSurfaceModification::Interval
makeInterval(const double first, const double last, const double tolerance)
{
    if (last < first) {
        throw InvalidNurbsSegmentException("NurbsSurface::segment");
    }
    const double precision = Math::ulp(Math::max(fabs(last), fabs(first)));
    return _NurbsSurfaceModification::Interval(first, last, Math::max(precision, tolerance), TRUE);
}

/** The same interval, that is only cut if its ends are not the ones of the knots. */
static _NurbsSurfaceModification::Interval
cutIfNeeded(const BSplineBasis& basis, const _NurbsSurfaceModification::Interval& interval)
{
    const double tolerance = interval.getTolerance();
    return _NurbsSurfaceModification::Interval(interval.getFirst(), interval.getLast(), tolerance,
        fabs(interval.getFirst() - basis.getKnots().getFirst()) > tolerance ||
            fabs(interval.getLast() - basis.getKnots().getLast()) > tolerance);
}

/** The index, if it is in an array that starts at 1. */
static int
checkKnotIndex(const int index, const int length)
{
    if (index < 1 || index > length) {
        throw IndexOutOfBoundsException("NurbsSurface: index of knot out of range");
    }
    return index;
}

NurbsSurface::NurbsSurface(const RangedArray2D<Vector3Dd>& poles, const RangedArray<double>& uKnots,
    const RangedArray<double>& vKnots, const RangedArray<int>& uMultiplicities, const RangedArray<int>& vMultiplicities,
    const int uDegree, const int vDegree, const BOOLEAN uPeriodic, const BOOLEAN vPeriodic)
    : data(poles, uKnots, vKnots, uMultiplicities, vMultiplicities, uDegree, vDegree, uPeriodic, vPeriodic),
      alternateEvaluationRef(NULL),
      uResolution(0.0),
      vResolution(0.0),
      resolutionKnown(FALSE)
{}

NurbsSurface::NurbsSurface(const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>& weights,
    const RangedArray<double>& uKnots, const RangedArray<double>& vKnots, const RangedArray<int>& uMultiplicities,
    const RangedArray<int>& vMultiplicities, const int uDegree, const int vDegree, const BOOLEAN uPeriodic,
    const BOOLEAN vPeriodic)
    : data(poles, weights, uKnots, vKnots, uMultiplicities, vMultiplicities, uDegree, vDegree, uPeriodic, vPeriodic),
      alternateEvaluationRef(NULL),
      uResolution(0.0),
      vResolution(0.0),
      resolutionKnown(FALSE)
{}

NurbsSurface::NurbsSurface(const NurbsSurface& other)
    : BoundedSurface(other),
      Surface(other),
      data(other.data),
      alternateEvaluationRef(other.alternateEvaluationRef),
      uResolution(0.0),
      vResolution(0.0),
      resolutionKnown(FALSE)
{}

NurbsSurface*
NurbsSurface::copy() const
{
    return new NurbsSurface(*this);
}

/// OWN (return): new object; the caller deletes it.
Geometry*
NurbsSurface::copyGeometry() const
{
    return copy();
}

double*
NurbsSurface::getMinMax() const
{
    const RangedArray2D<Vector3Dd>& poles = getPoles();
    Vector3Dd minimum = poles.getValue(poles.getLowerRow(), poles.getLowerCol());
    Vector3Dd maximum = minimum;
    for (int row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
        for (int column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
            const Vector3Dd& pole = poles.getValue(row, column);
            minimum = Vector3Dd(Math::min(minimum.x(), pole.x()), Math::min(minimum.y(), pole.y()),
                Math::min(minimum.z(), pole.z()));
            maximum = Vector3Dd(Math::max(maximum.x(), pole.x()), Math::max(maximum.y(), pole.y()),
                Math::max(maximum.z(), pole.z()));
        }
    }

    /// OWN: returned to the caller.
    double* minMax = new double[6];
    minMax[0] = minimum.x();
    minMax[1] = minimum.y();
    minMax[2] = minimum.z();
    minMax[3] = maximum.x();
    minMax[4] = maximum.y();
    minMax[5] = maximum.z();
    return minMax;
}

void
NurbsSurface::getBounds(GeometryBounds& result) const
{
    /// OWN: deleted here.
    double* minMax = getMinMax();
    result.setFinite(Vector3Dd(minMax[0], minMax[1], minMax[2]), Vector3Dd(minMax[3], minMax[4], minMax[5]));
    delete[] minMax;
}

/// OWN (return): new solid, null when it can not be built; the caller deletes it.
PolyhedralBoundedSolid*
NurbsSurface::exportToPolyhedralBoundedSolid() const
{
    const NurbsSurfaceGrid grid(*this);
    return grid.createPolyhedralBoundedSolid();
}

/// OWN (return): new solid, null when it can not be built; the caller deletes it.
PolyhedralBoundedSolid*
NurbsSurface::exportToPolyhedralBoundedSolid(const double angularDeflection, const double relativeDeflection) const
{
    const NurbsSurfaceGrid grid(*this, angularDeflection, relativeDeflection);
    return grid.createPolyhedralBoundedSolid();
}

BOOLEAN
NurbsSurface::doIntersectionFirstHit(const Ray&, RayHit*) const
{
    return FALSE;
}

void
NurbsSurface::dataChanged()
{
    clearAlternateEvaluation();
    resolutionKnown = FALSE;
}

void
NurbsSurface::setAlternateEvaluation(AlternateSurfaceEvaluation* value)
{
    if (value != NULL) {
        value->validate(this);
    }
    alternateEvaluationRef = value;
}

int
NurbsSurface::getMaximumDegree()
{
    return BSplineCurveAlgorithms::getMaximumDegree();
}

void
NurbsSurface::exchangeUV()
{
    dataChanged();
    data.exchangeUV();
}

void
NurbsSurface::increaseDegree(const int uDegree, const int vDegree)
{
    if (_NurbsSurfaceModification::increaseDegree(data, TRUE, uDegree)) {
        dataChanged();
    }
    if (_NurbsSurfaceModification::increaseDegree(data, FALSE, vDegree)) {
        dataChanged();
    }
}

void
NurbsSurface::segment(const double uFirstParameter, const double uLastParameter, const double vFirstParameter,
    const double vLastParameter, const double uTolerance, const double vTolerance)
{
    const _NurbsSurfaceModification::Interval uInterval = makeInterval(uFirstParameter, uLastParameter, uTolerance);
    const _NurbsSurfaceModification::Interval vInterval = makeInterval(vFirstParameter, vLastParameter, vTolerance);
    dataChanged();
    _NurbsSurfaceModification::segment(data, uInterval, vInterval);
}

void
NurbsSurface::checkAndSegment(const double uFirstParameter, const double uLastParameter, const double vFirstParameter,
    const double vLastParameter, const double uTolerance, const double vTolerance)
{
    const _NurbsSurfaceModification::Interval uInterval = makeInterval(uFirstParameter, uLastParameter, uTolerance);
    const _NurbsSurfaceModification::Interval vInterval = makeInterval(vFirstParameter, vLastParameter, vTolerance);
    dataChanged();
    _NurbsSurfaceModification::segment(
        data, cutIfNeeded(data.getUBasis(), uInterval), cutIfNeeded(data.getVBasis(), vInterval));
}

void
NurbsSurface::increaseUMultiplicity(const int uIndex, const int multiplicity)
{
    increaseUMultiplicity(uIndex, uIndex, multiplicity);
}

void
NurbsSurface::increaseUMultiplicity(const int firstKnotIndex, const int lastKnotIndex, const int multiplicity)
{
    data.getUBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
    RangedArray<double> knots(firstKnotIndex, lastKnotIndex);
    RangedArray<int> missingMultiplicities(firstKnotIndex, lastKnotIndex);
    for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
        knots(knotIndex) = data.getUBasis().getKnots()(knotIndex);
        missingMultiplicities(knotIndex) = multiplicity - data.getUBasis().getMultiplicities()(knotIndex);
    }
    insertUKnots(knots, missingMultiplicities, Math::ulp(1.), TRUE);
}

void
NurbsSurface::incrementUMultiplicity(const int firstKnotIndex, const int lastKnotIndex, const int step)
{
    data.getUBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
    RangedArray<double> knots(firstKnotIndex, lastKnotIndex);
    for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
        knots(knotIndex) = data.getUBasis().getKnots()(knotIndex);
    }
    insertUKnots(knots, RangedArray<int>::filled(firstKnotIndex, lastKnotIndex, step), Math::ulp(1.), TRUE);
}

void
NurbsSurface::insertUKnot(
    const double uParameter, const int multiplicity, const double parametricTolerance, const BOOLEAN addMultiplicities)
{
    insertUKnots(RangedArray<double>::filled(1, 1, uParameter), RangedArray<int>::filled(1, 1, multiplicity),
        parametricTolerance, addMultiplicities);
}

void
NurbsSurface::insertUKnots(const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
    const double parametricTolerance, const BOOLEAN addMultiplicities)
{
    if (_NurbsSurfaceModification::insertKnots(
            data, TRUE, knots, multiplicities, parametricTolerance, addMultiplicities)) {
        dataChanged();
    }
}

BOOLEAN
NurbsSurface::removeUKnot(const int index, const int multiplicity, const double tolerance)
{
    BOOLEAN changed;
    const BOOLEAN possible = _NurbsSurfaceModification::removeKnot(data, TRUE, index, multiplicity, tolerance, changed);
    if (changed) {
        dataChanged();
    }
    return possible;
}

void
NurbsSurface::setUKnot(const int uIndex, const double knot)
{
    if (data.changeBasis(TRUE).setKnot(uIndex, knot)) {
        dataChanged();
    }
}

void
NurbsSurface::setUKnots(const RangedArray<double>& value)
{
    data.changeBasis(TRUE).setKnotRange(value);
    dataChanged();
}

void
NurbsSurface::setUKnot(const int uIndex, const double knot, const int multiplicity)
{
    increaseUMultiplicity(uIndex, multiplicity);
    setUKnot(uIndex, knot);
}

void
NurbsSurface::setUPeriodic()
{
    dataChanged();
    _NurbsSurfaceModification::setPeriodic(data, TRUE);
}

void
NurbsSurface::setUNotPeriodic()
{
    if (_NurbsSurfaceModification::setNotPeriodic(data, TRUE)) {
        dataChanged();
    }
}

void
NurbsSurface::setUOrigin(const int value)
{
    _NurbsSurfaceModification::setOrigin(data, TRUE, value);
    dataChanged();
}

void
NurbsSurface::reverseU()
{
    dataChanged();
    _NurbsSurfaceModification::reverse(data, TRUE);
}

double
NurbsSurface::getUReversedParameter(const double uParameter) const
{
    return data.getUBasis().getKnots().getFirst() + data.getUBasis().getKnots().getLast() - uParameter;
}

BOOLEAN
NurbsSurface::isUClosed() const
{
    return _NurbsSurfaceEvaluation::isClosed(data, TRUE);
}

BOOLEAN
NurbsSurface::isUPeriodic() const
{
    return data.getUBasis().isPeriodic();
}

BOOLEAN
NurbsSurface::isURational() const
{
    return data.isURational();
}

BOOLEAN
NurbsSurface::hasUContinuityOrder(const int order) const
{
    return data.getUBasis().hasContinuityOrder(order);
}

int
NurbsSurface::getFirstUKnotIndex() const
{
    return data.getUBasis().getFirstKnotIndex();
}

int
NurbsSurface::getLastUKnotIndex() const
{
    return data.getUBasis().getLastKnotIndex();
}

int
NurbsSurface::getNumberOfUKnots() const
{
    return data.getUBasis().getKnots().getLength();
}

int
NurbsSurface::getNumberOfUPoles() const
{
    return data.getNumberOfUPoles();
}

int
NurbsSurface::getUDegree() const
{
    return data.getUBasis().getDegree();
}

double
NurbsSurface::getUKnot(const int uIndex) const
{
    return data.getUBasis().getKnots()(checkKnotIndex(uIndex, data.getUBasis().getKnots().getLength()));
}

const RangedArray<double>&
NurbsSurface::getUKnots() const
{
    return data.getUBasis().getKnots();
}

const RangedArray<double>&
NurbsSurface::getUKnotSequence() const
{
    return data.getUBasis().getFlatKnots();
}

BSplineKnotDistribution
NurbsSurface::getUKnotDistribution() const
{
    return data.getUBasis().getKnotDistribution();
}

int
NurbsSurface::getUMultiplicity(const int uIndex) const
{
    return data.getUBasis().getMultiplicities()(
        checkKnotIndex(uIndex, data.getUBasis().getMultiplicities().getLength()));
}

const RangedArray<int>&
NurbsSurface::getUMultiplicities() const
{
    return data.getUBasis().getMultiplicities();
}

NurbsCurve*
NurbsSurface::getUIsoparametricCurve(const double uParameter, const BOOLEAN checkRational) const
{
    return new NurbsCurve(_NurbsSurfaceEvaluation::extractIsoparametricCurve(data, TRUE, uParameter, checkRational));
}

void
NurbsSurface::locateUParameter(const double uParameter, const double parametricTolerance, int& firstKnotIndex,
    int& lastKnotIndex, const BOOLEAN withKnotRepetition) const
{
    double newParameter = uParameter;
    _NurbsSurfaceEvaluation::normalizeParameter(data.getUBasis(), newParameter);
    data.getUBasis().locate(newParameter, parametricTolerance, firstKnotIndex, lastKnotIndex, withKnotRepetition);
}

void
NurbsSurface::increaseVMultiplicity(const int vIndex, const int multiplicity)
{
    increaseVMultiplicity(vIndex, vIndex, multiplicity);
}

void
NurbsSurface::increaseVMultiplicity(const int firstKnotIndex, const int lastKnotIndex, const int multiplicity)
{
    data.getVBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
    RangedArray<double> knots(firstKnotIndex, lastKnotIndex);
    RangedArray<int> missingMultiplicities(firstKnotIndex, lastKnotIndex);
    for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
        knots(knotIndex) = data.getVBasis().getKnots()(knotIndex);
        missingMultiplicities(knotIndex) = multiplicity - data.getVBasis().getMultiplicities()(knotIndex);
    }
    insertVKnots(knots, missingMultiplicities, Math::ulp(1.), TRUE);
}

void
NurbsSurface::incrementVMultiplicity(const int firstKnotIndex, const int lastKnotIndex, const int step)
{
    data.getVBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
    RangedArray<double> knots(firstKnotIndex, lastKnotIndex);
    for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
        knots(knotIndex) = data.getVBasis().getKnots()(knotIndex);
    }
    insertVKnots(knots, RangedArray<int>::filled(firstKnotIndex, lastKnotIndex, step), Math::ulp(1.), TRUE);
}

void
NurbsSurface::insertVKnot(
    const double vParameter, const int multiplicity, const double parametricTolerance, const BOOLEAN addMultiplicities)
{
    insertVKnots(RangedArray<double>::filled(1, 1, vParameter), RangedArray<int>::filled(1, 1, multiplicity),
        parametricTolerance, addMultiplicities);
}

void
NurbsSurface::insertVKnots(const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
    const double parametricTolerance, const BOOLEAN addMultiplicities)
{
    if (_NurbsSurfaceModification::insertKnots(
            data, FALSE, knots, multiplicities, parametricTolerance, addMultiplicities)) {
        dataChanged();
    }
}

BOOLEAN
NurbsSurface::removeVKnot(const int index, const int multiplicity, const double tolerance)
{
    BOOLEAN changed;
    const BOOLEAN possible =
        _NurbsSurfaceModification::removeKnot(data, FALSE, index, multiplicity, tolerance, changed);
    if (changed) {
        dataChanged();
    }
    return possible;
}

void
NurbsSurface::setVKnot(const int vIndex, const double knot)
{
    if (data.changeBasis(FALSE).setKnot(vIndex, knot)) {
        dataChanged();
    }
}

void
NurbsSurface::setVKnots(const RangedArray<double>& value)
{
    data.changeBasis(FALSE).setKnotRange(value);
    dataChanged();
}

void
NurbsSurface::setVKnot(const int vIndex, const double knot, const int multiplicity)
{
    increaseVMultiplicity(vIndex, multiplicity);
    setVKnot(vIndex, knot);
}

void
NurbsSurface::setVPeriodic()
{
    dataChanged();
    _NurbsSurfaceModification::setPeriodic(data, FALSE);
}

void
NurbsSurface::setVNotPeriodic()
{
    if (_NurbsSurfaceModification::setNotPeriodic(data, FALSE)) {
        dataChanged();
    }
}

void
NurbsSurface::setVOrigin(const int value)
{
    _NurbsSurfaceModification::setOrigin(data, FALSE, value);
    dataChanged();
}

void
NurbsSurface::reverseV()
{
    dataChanged();
    _NurbsSurfaceModification::reverse(data, FALSE);
}

double
NurbsSurface::getVReversedParameter(const double vParameter) const
{
    return data.getVBasis().getKnots().getFirst() + data.getVBasis().getKnots().getLast() - vParameter;
}

BOOLEAN
NurbsSurface::isVClosed() const
{
    return _NurbsSurfaceEvaluation::isClosed(data, FALSE);
}

BOOLEAN
NurbsSurface::isVPeriodic() const
{
    return data.getVBasis().isPeriodic();
}

BOOLEAN
NurbsSurface::isVRational() const
{
    return data.isVRational();
}

BOOLEAN
NurbsSurface::hasVContinuityOrder(const int order) const
{
    return data.getVBasis().hasContinuityOrder(order);
}

int
NurbsSurface::getFirstVKnotIndex() const
{
    return data.getVBasis().getFirstKnotIndex();
}

int
NurbsSurface::getLastVKnotIndex() const
{
    return data.getVBasis().getLastKnotIndex();
}

int
NurbsSurface::getNumberOfVKnots() const
{
    return data.getVBasis().getKnots().getLength();
}

int
NurbsSurface::getNumberOfVPoles() const
{
    return data.getNumberOfVPoles();
}

int
NurbsSurface::getVDegree() const
{
    return data.getVBasis().getDegree();
}

double
NurbsSurface::getVKnot(const int vIndex) const
{
    return data.getVBasis().getKnots()(checkKnotIndex(vIndex, data.getVBasis().getKnots().getLength()));
}

const RangedArray<double>&
NurbsSurface::getVKnots() const
{
    return data.getVBasis().getKnots();
}

const RangedArray<double>&
NurbsSurface::getVKnotSequence() const
{
    return data.getVBasis().getFlatKnots();
}

BSplineKnotDistribution
NurbsSurface::getVKnotDistribution() const
{
    return data.getVBasis().getKnotDistribution();
}

int
NurbsSurface::getVMultiplicity(const int vIndex) const
{
    return data.getVBasis().getMultiplicities()(
        checkKnotIndex(vIndex, data.getVBasis().getMultiplicities().getLength()));
}

const RangedArray<int>&
NurbsSurface::getVMultiplicities() const
{
    return data.getVBasis().getMultiplicities();
}

NurbsCurve*
NurbsSurface::getVIsoparametricCurve(const double vParameter, const BOOLEAN checkRational) const
{
    return new NurbsCurve(_NurbsSurfaceEvaluation::extractIsoparametricCurve(data, FALSE, vParameter, checkRational));
}

void
NurbsSurface::locateVParameter(const double vParameter, const double parametricTolerance, int& firstKnotIndex,
    int& lastKnotIndex, const BOOLEAN withKnotRepetition) const
{
    double newParameter = vParameter;
    _NurbsSurfaceEvaluation::normalizeParameter(data.getVBasis(), newParameter);
    data.getVBasis().locate(newParameter, parametricTolerance, firstKnotIndex, lastKnotIndex, withKnotRepetition);
}

void
NurbsSurface::normalizeParameters(double& uParameter, double& vParameter) const
{
    _NurbsSurfaceEvaluation::normalizeParameter(data.getUBasis(), uParameter);
    _NurbsSurfaceEvaluation::normalizeParameter(data.getVBasis(), vParameter);
}

void
NurbsSurface::computeBounds(
    double& uFirstParameter, double& uLastParameter, double& vFirstParameter, double& vLastParameter) const
{
    uFirstParameter = data.getUBasis().getFirstParameter();
    uLastParameter = data.getUBasis().getLastParameter();
    vFirstParameter = data.getVBasis().getFirstParameter();
    vLastParameter = data.getVBasis().getLastParameter();
}

ContinuityOrder
NurbsSurface::getContinuity() const
{
    const ContinuityOrder uContinuity = data.getUBasis().getContinuity();
    const ContinuityOrder vContinuity = data.getVBasis().getContinuity();
    return vContinuity < uContinuity ? vContinuity : uContinuity;
}

void
NurbsSurface::setPole(const int uIndex, const int vIndex, const Vector3Dd& point)
{
    data.setPole(uIndex, vIndex, point);
    dataChanged();
}

void
NurbsSurface::setPole(const int uIndex, const int vIndex, const Vector3Dd& point, const double weight)
{
    setWeight(uIndex, vIndex, weight);
    setPole(uIndex, vIndex, point);
}

void
NurbsSurface::setWeight(const int uIndex, const int vIndex, const double weight)
{
    data.setWeight(uIndex, vIndex, weight);
    dataChanged();
}

void
NurbsSurface::setPoleColumn(const int vIndex, const RangedArray<Vector3Dd>& linePoles)
{
    data.setPoleLine(FALSE, vIndex, linePoles);
    dataChanged();
}

void
NurbsSurface::setPoleColumn(
    const int vIndex, const RangedArray<Vector3Dd>& linePoles, const RangedArray<double>& lineWeights)
{
    setPoleColumn(vIndex, linePoles);
    setWeightColumn(vIndex, lineWeights);
}

void
NurbsSurface::setWeightColumn(const int vIndex, const RangedArray<double>& lineWeights)
{
    data.setWeightLine(FALSE, vIndex, lineWeights);
    dataChanged();
}

void
NurbsSurface::setPoleRow(const int uIndex, const RangedArray<Vector3Dd>& linePoles)
{
    data.setPoleLine(TRUE, uIndex, linePoles);
    dataChanged();
}

void
NurbsSurface::setPoleRow(
    const int uIndex, const RangedArray<Vector3Dd>& linePoles, const RangedArray<double>& lineWeights)
{
    setPoleRow(uIndex, linePoles);
    setWeightRow(uIndex, lineWeights);
}

void
NurbsSurface::setWeightRow(const int uIndex, const RangedArray<double>& lineWeights)
{
    data.setWeightLine(TRUE, uIndex, lineWeights);
    dataChanged();
}

void
NurbsSurface::movePoint(const double uParameter, const double vParameter, const Vector3Dd& point, const int uFirstPole,
    const int uLastPole, const int vFirstPole, const int vLastPole, int& uFirstModifiedPole, int& uLastModifiedPole,
    int& vFirstModifiedPole, int& vLastModifiedPole)
{
    const Vector3Dd displacement = point.subtract(evaluatePoint(uParameter, vParameter));
    if (_NurbsSurfaceModification::movePoint(data, uParameter, vParameter, displacement, uFirstPole, uLastPole,
            vFirstPole, vLastPole, uFirstModifiedPole, uLastModifiedPole, vFirstModifiedPole, vLastModifiedPole)) {
        dataChanged();
    }
}

const Vector3Dd&
NurbsSurface::getPole(const int uIndex, const int vIndex) const
{
    if (uIndex < 1 || uIndex > data.getNumberOfUPoles() || vIndex < 1 || vIndex > data.getNumberOfVPoles()) {
        throw IndexOutOfBoundsException("NurbsSurface::getPole");
    }
    return data.getPoles()(uIndex, vIndex);
}

const RangedArray2D<Vector3Dd>&
NurbsSurface::getPoles() const
{
    return data.getPoles();
}

double
NurbsSurface::getWeight(const int uIndex, const int vIndex) const
{
    if (uIndex < 1 || uIndex > data.getNumberOfUPoles() || vIndex < 1 || vIndex > data.getNumberOfVPoles()) {
        throw IndexOutOfBoundsException("NurbsSurface::getWeight");
    }
    return data.isRational() ? data.getWeightsArray()(uIndex, vIndex) : 1.0;
}

const RangedArray2D<double>*
NurbsSurface::getWeights() const
{
    return data.getWeights();
}

Vector3Dd
NurbsSurface::evaluatePoint(const double uParameter, const double vParameter) const
{
    Vector3Dd result;
    if (alternateEvaluationRef != NULL && alternateEvaluationRef->tryEvaluatePoint(uParameter, vParameter, result)) {
        return result;
    }
    return _NurbsSurfaceEvaluation::evaluatePoint(data, uParameter, vParameter);
}

DifferentiableSurface::ValuesUpToFirstDerivative
NurbsSurface::evaluateUpToFirstDerivative(const double uParameter, const double vParameter) const
{
    DifferentiableSurface::ValuesUpToFirstDerivative result;
    if (alternateEvaluationRef != NULL &&
        alternateEvaluationRef->tryEvaluateUpToFirstDerivative(uParameter, vParameter, result)) {
        return result;
    }
    return _NurbsSurfaceEvaluation::evaluateUpToFirstDerivative(data, uParameter, vParameter);
}

DifferentiableSurface::ValuesUpToSecondDerivative
NurbsSurface::evaluateUpToSecondDerivative(const double uParameter, const double vParameter) const
{
    DifferentiableSurface::ValuesUpToSecondDerivative result;
    if (alternateEvaluationRef != NULL &&
        alternateEvaluationRef->tryEvaluateUpToSecondDerivative(uParameter, vParameter, result)) {
        return result;
    }
    return _NurbsSurfaceEvaluation::evaluateUpToSecondDerivative(data, uParameter, vParameter);
}

DifferentiableSurface::ValuesUpToThirdDerivative
NurbsSurface::evaluateUpToThirdDerivative(const double uParameter, const double vParameter) const
{
    DifferentiableSurface::ValuesUpToThirdDerivative result;
    if (alternateEvaluationRef != NULL &&
        alternateEvaluationRef->tryEvaluateUpToThirdDerivative(uParameter, vParameter, result)) {
        return result;
    }
    return _NurbsSurfaceEvaluation::evaluateUpToThirdDerivative(data, uParameter, vParameter);
}

Vector3Dd
NurbsSurface::evaluateDerivative(
    const double uParameter, const double vParameter, const int uDerivativeOrder, const int vDerivativeOrder) const
{
    if (uDerivativeOrder + vDerivativeOrder < 1 || uDerivativeOrder < 0 || vDerivativeOrder < 0) {
        throw IllegalArgumentException("The orders of the derivative are negative, or both zero");
    }
    Vector3Dd result;
    if (alternateEvaluationRef != NULL &&
        alternateEvaluationRef->tryEvaluateDerivative(
            uParameter, vParameter, uDerivativeOrder, vDerivativeOrder, result)) {
        return result;
    }
    return _NurbsSurfaceEvaluation::evaluateDerivative(
        data, uParameter, vParameter, uDerivativeOrder, vDerivativeOrder);
}

Vector3Dd
NurbsSurface::evaluateLocalPoint(const double uParameter, const double vParameter, const int firstUKnotIndex,
    const int lastUKnotIndex, const int firstVKnotIndex, const int lastVKnotIndex) const
{
    return _NurbsSurfaceEvaluation::evaluateLocalPoint(data, uParameter, vParameter,
        _NurbsSurfaceEvaluation::KnotRectangle(firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex));
}

void
NurbsSurface::computeLocalPoint(const double uParameter, const double vParameter, const int firstUKnotIndex,
    const int lastUKnotIndex, const int firstVKnotIndex, const int lastVKnotIndex, Vector3Dd& point) const
{
    point =
        evaluateLocalPoint(uParameter, vParameter, firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex);
}

void
NurbsSurface::computeLocalUpToFirstDerivative(const double uParameter, const double vParameter,
    const int firstUKnotIndex, const int lastUKnotIndex, const int firstVKnotIndex, const int lastVKnotIndex,
    Vector3Dd& point, Vector3Dd& firstDerivativeU, Vector3Dd& firstDerivativeV) const
{
    const DifferentiableSurface::ValuesUpToFirstDerivative result =
        _NurbsSurfaceEvaluation::evaluateLocalUpToFirstDerivative(data, uParameter, vParameter,
            _NurbsSurfaceEvaluation::KnotRectangle(firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex));
    point = result.getPoint();
    firstDerivativeU = result.getFirstDerivativeU();
    firstDerivativeV = result.getFirstDerivativeV();
}

void
NurbsSurface::computeLocalUpToSecondDerivative(const double uParameter, const double vParameter,
    const int firstUKnotIndex, const int lastUKnotIndex, const int firstVKnotIndex, const int lastVKnotIndex,
    Vector3Dd& point, Vector3Dd& firstDerivativeU, Vector3Dd& firstDerivativeV, Vector3Dd& secondDerivativeU,
    Vector3Dd& secondDerivativeV, Vector3Dd& mixedDerivativeUV) const
{
    const DifferentiableSurface::ValuesUpToSecondDerivative result =
        _NurbsSurfaceEvaluation::evaluateLocalUpToSecondDerivative(data, uParameter, vParameter,
            _NurbsSurfaceEvaluation::KnotRectangle(firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex));
    point = result.getPoint();
    firstDerivativeU = result.getFirstDerivativeU();
    firstDerivativeV = result.getFirstDerivativeV();
    secondDerivativeU = result.getSecondDerivativeU();
    secondDerivativeV = result.getSecondDerivativeV();
    mixedDerivativeUV = result.getMixedDerivativeUV();
}

void
NurbsSurface::computeLocalUpToThirdDerivative(const double uParameter, const double vParameter,
    const int firstUKnotIndex, const int lastUKnotIndex, const int firstVKnotIndex, const int lastVKnotIndex,
    Vector3Dd& point, Vector3Dd& firstDerivativeU, Vector3Dd& firstDerivativeV, Vector3Dd& secondDerivativeU,
    Vector3Dd& secondDerivativeV, Vector3Dd& mixedDerivativeUV, Vector3Dd& thirdDerivativeU,
    Vector3Dd& thirdDerivativeV, Vector3Dd& thirdDerivativeUUV, Vector3Dd& thirdDerivativeUVV) const
{
    const DifferentiableSurface::ValuesUpToThirdDerivative result =
        _NurbsSurfaceEvaluation::evaluateLocalUpToThirdDerivative(data, uParameter, vParameter,
            _NurbsSurfaceEvaluation::KnotRectangle(firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex));
    point = result.getPoint();
    firstDerivativeU = result.getFirstDerivativeU();
    firstDerivativeV = result.getFirstDerivativeV();
    secondDerivativeU = result.getSecondDerivativeU();
    secondDerivativeV = result.getSecondDerivativeV();
    mixedDerivativeUV = result.getMixedDerivativeUV();
    thirdDerivativeU = result.getThirdDerivativeU();
    thirdDerivativeV = result.getThirdDerivativeV();
    thirdDerivativeUUV = result.getMixedDerivativeUUV();
    thirdDerivativeUVV = result.getMixedDerivativeUVV();
}

Vector3Dd
NurbsSurface::evaluateLocalDerivative(const double uParameter, const double vParameter, const int firstUKnotIndex,
    const int lastUKnotIndex, const int firstVKnotIndex, const int lastVKnotIndex, const int uDerivativeOrder,
    const int vDerivativeOrder) const
{
    return _NurbsSurfaceEvaluation::evaluateLocalDerivative(data, uParameter, vParameter,
        _NurbsSurfaceEvaluation::KnotRectangle(firstUKnotIndex, lastUKnotIndex, firstVKnotIndex, lastVKnotIndex),
        uDerivativeOrder, vDerivativeOrder);
}

void
NurbsSurface::transform(const Matrix4x4d& matrix)
{
    dataChanged();
    data.transform(matrix);
}

void
NurbsSurface::computeParametricTolerance(const double tolerance3D, double& uTolerance, double& vTolerance)
{
    if (!resolutionKnown) {
        _NurbsSurfaceEvaluation::computeResolution(data, uResolution, vResolution);
        resolutionKnown = TRUE;
    }
    uTolerance = tolerance3D * uResolution;
    vTolerance = tolerance3D * vResolution;
}
