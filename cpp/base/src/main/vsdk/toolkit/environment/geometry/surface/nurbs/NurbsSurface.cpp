// Created on: 1993-03-09
// Created by: JCV

#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"

#include <cmath>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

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

namespace {

/** Interval of a parameter, with a tolerance that is not lower than the precision of its ends. */
_NurbsSurfaceModification::Interval
makeInterval(const double first, const double last, const double tolerance)
{
    if (last < first) {
        throw InvalidNurbsSegmentException("NurbsSurface::segment");
    }
    const double precision = java::Math::ulp(java::Math::max(std::abs(last), std::abs(first)));
    return _NurbsSurfaceModification::Interval(first, last, java::Math::max(precision, tolerance), true);
}

/** The same interval, that is only cut if its ends are not the ones of the knots. */
_NurbsSurfaceModification::Interval
cutIfNeeded(const BSplineBasis& basis, const _NurbsSurfaceModification::Interval& interval)
{
    const double tolerance = interval.getTolerance();
    return _NurbsSurfaceModification::Interval(interval.getFirst(), interval.getLast(), tolerance,
        std::abs(interval.getFirst() - basis.getKnots().getFirst()) > tolerance ||
            std::abs(interval.getLast() - basis.getKnots().getLast()) > tolerance);
}

/** The value, if the index is in the array. */
template <class ItemType>
const ItemType&
getChecked(const RangedArray<ItemType>& array, const int index)
{
    if (index < 1 || index > array.getLength()) {
        throw java::IndexOutOfBoundsException("NurbsSurface: index of knot out of range");
    }
    return array(index);
}

} // namespace

NurbsSurface::NurbsSurface(const RangedArray2D<Vector3Dd>& poles, const RangedArray<double>& uKnots,
    const RangedArray<double>& vKnots, const RangedArray<int>& uMultiplicities, const RangedArray<int>& vMultiplicities,
    const int uDegree, const int vDegree, const bool uPeriodic, const bool vPeriodic)
    : data(poles, uKnots, vKnots, uMultiplicities, vMultiplicities, uDegree, vDegree, uPeriodic, vPeriodic)
{}

NurbsSurface::NurbsSurface(const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>& weights,
    const RangedArray<double>& uKnots, const RangedArray<double>& vKnots, const RangedArray<int>& uMultiplicities,
    const RangedArray<int>& vMultiplicities, const int uDegree, const int vDegree, const bool uPeriodic,
    const bool vPeriodic)
    : data(poles, weights, uKnots, vKnots, uMultiplicities, vMultiplicities, uDegree, vDegree, uPeriodic, vPeriodic)
{}

NurbsSurface::NurbsSurface(const NurbsSurface& other)
    : BoundedSurface(other), Surface(other), data(other.data), alternateEvaluationRef(other.alternateEvaluationRef)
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
            minimum = Vector3Dd(java::Math::min(minimum.x(), pole.x()), java::Math::min(minimum.y(), pole.y()),
                java::Math::min(minimum.z(), pole.z()));
            maximum = Vector3Dd(java::Math::max(maximum.x(), pole.x()), java::Math::max(maximum.y(), pole.y()),
                java::Math::max(maximum.z(), pole.z()));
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
    return NurbsSurfaceGrid(*this).createPolyhedralBoundedSolid();
}

/// OWN (return): new solid, null when it can not be built; the caller deletes it.
PolyhedralBoundedSolid*
NurbsSurface::exportToPolyhedralBoundedSolid(const double angularDeflection, const double relativeDeflection) const
{
    return NurbsSurfaceGrid(*this, angularDeflection, relativeDeflection).createPolyhedralBoundedSolid();
}

bool
NurbsSurface::doIntersectionFirstHit(const Ray&, RayHit*) const
{
    return false;
}

void
NurbsSurface::dataChanged()
{
    clearAlternateEvaluation();
    resolutionKnown = false;
}

void
NurbsSurface::setAlternateEvaluation(AlternateSurfaceEvaluation* value)
{
    if (value != nullptr) {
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
    if (_NurbsSurfaceModification::increaseDegree(data, true, uDegree)) {
        dataChanged();
    }
    if (_NurbsSurfaceModification::increaseDegree(data, false, vDegree)) {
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
    insertUKnots(knots, missingMultiplicities, java::Math::ulp(1.), true);
}

void
NurbsSurface::incrementUMultiplicity(const int firstKnotIndex, const int lastKnotIndex, const int step)
{
    data.getUBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
    RangedArray<double> knots(firstKnotIndex, lastKnotIndex);
    for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
        knots(knotIndex) = data.getUBasis().getKnots()(knotIndex);
    }
    insertUKnots(knots, RangedArray<int>::filled(firstKnotIndex, lastKnotIndex, step), java::Math::ulp(1.), true);
}

void
NurbsSurface::insertUKnot(
    const double uParameter, const int multiplicity, const double parametricTolerance, const bool addMultiplicities)
{
    insertUKnots(RangedArray<double>::filled(1, 1, uParameter), RangedArray<int>::filled(1, 1, multiplicity),
        parametricTolerance, addMultiplicities);
}

void
NurbsSurface::insertUKnots(const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
    const double parametricTolerance, const bool addMultiplicities)
{
    if (_NurbsSurfaceModification::insertKnots(
            data, true, knots, multiplicities, parametricTolerance, addMultiplicities)) {
        dataChanged();
    }
}

bool
NurbsSurface::removeUKnot(const int index, const int multiplicity, const double tolerance)
{
    bool changed;
    const bool possible = _NurbsSurfaceModification::removeKnot(data, true, index, multiplicity, tolerance, changed);
    if (changed) {
        dataChanged();
    }
    return possible;
}

void
NurbsSurface::setUKnot(const int uIndex, const double knot)
{
    if (data.changeBasis(true).setKnot(uIndex, knot)) {
        dataChanged();
    }
}

void
NurbsSurface::setUKnots(const RangedArray<double>& value)
{
    data.changeBasis(true).setKnotRange(value);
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
    _NurbsSurfaceModification::setPeriodic(data, true);
}

void
NurbsSurface::setUNotPeriodic()
{
    if (_NurbsSurfaceModification::setNotPeriodic(data, true)) {
        dataChanged();
    }
}

void
NurbsSurface::setUOrigin(const int value)
{
    _NurbsSurfaceModification::setOrigin(data, true, value);
    dataChanged();
}

void
NurbsSurface::reverseU()
{
    dataChanged();
    _NurbsSurfaceModification::reverse(data, true);
}

double
NurbsSurface::getUReversedParameter(const double uParameter) const
{
    return data.getUBasis().getKnots().getFirst() + data.getUBasis().getKnots().getLast() - uParameter;
}

bool
NurbsSurface::isUClosed() const
{
    return _NurbsSurfaceEvaluation::isClosed(data, true);
}

bool
NurbsSurface::isUPeriodic() const
{
    return data.getUBasis().isPeriodic();
}

bool
NurbsSurface::isURational() const
{
    return data.isURational();
}

bool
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
    return getChecked(data.getUBasis().getKnots(), uIndex);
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
    return getChecked(data.getUBasis().getMultiplicities(), uIndex);
}

const RangedArray<int>&
NurbsSurface::getUMultiplicities() const
{
    return data.getUBasis().getMultiplicities();
}

NurbsCurve*
NurbsSurface::getUIsoparametricCurve(const double uParameter, const bool checkRational) const
{
    return new NurbsCurve(_NurbsSurfaceEvaluation::extractIsoparametricCurve(data, true, uParameter, checkRational));
}

void
NurbsSurface::locateUParameter(const double uParameter, const double parametricTolerance, int& firstKnotIndex,
    int& lastKnotIndex, const bool withKnotRepetition) const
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
    insertVKnots(knots, missingMultiplicities, java::Math::ulp(1.), true);
}

void
NurbsSurface::incrementVMultiplicity(const int firstKnotIndex, const int lastKnotIndex, const int step)
{
    data.getVBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
    RangedArray<double> knots(firstKnotIndex, lastKnotIndex);
    for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
        knots(knotIndex) = data.getVBasis().getKnots()(knotIndex);
    }
    insertVKnots(knots, RangedArray<int>::filled(firstKnotIndex, lastKnotIndex, step), java::Math::ulp(1.), true);
}

void
NurbsSurface::insertVKnot(
    const double vParameter, const int multiplicity, const double parametricTolerance, const bool addMultiplicities)
{
    insertVKnots(RangedArray<double>::filled(1, 1, vParameter), RangedArray<int>::filled(1, 1, multiplicity),
        parametricTolerance, addMultiplicities);
}

void
NurbsSurface::insertVKnots(const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
    const double parametricTolerance, const bool addMultiplicities)
{
    if (_NurbsSurfaceModification::insertKnots(
            data, false, knots, multiplicities, parametricTolerance, addMultiplicities)) {
        dataChanged();
    }
}

bool
NurbsSurface::removeVKnot(const int index, const int multiplicity, const double tolerance)
{
    bool changed;
    const bool possible = _NurbsSurfaceModification::removeKnot(data, false, index, multiplicity, tolerance, changed);
    if (changed) {
        dataChanged();
    }
    return possible;
}

void
NurbsSurface::setVKnot(const int vIndex, const double knot)
{
    if (data.changeBasis(false).setKnot(vIndex, knot)) {
        dataChanged();
    }
}

void
NurbsSurface::setVKnots(const RangedArray<double>& value)
{
    data.changeBasis(false).setKnotRange(value);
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
    _NurbsSurfaceModification::setPeriodic(data, false);
}

void
NurbsSurface::setVNotPeriodic()
{
    if (_NurbsSurfaceModification::setNotPeriodic(data, false)) {
        dataChanged();
    }
}

void
NurbsSurface::setVOrigin(const int value)
{
    _NurbsSurfaceModification::setOrigin(data, false, value);
    dataChanged();
}

void
NurbsSurface::reverseV()
{
    dataChanged();
    _NurbsSurfaceModification::reverse(data, false);
}

double
NurbsSurface::getVReversedParameter(const double vParameter) const
{
    return data.getVBasis().getKnots().getFirst() + data.getVBasis().getKnots().getLast() - vParameter;
}

bool
NurbsSurface::isVClosed() const
{
    return _NurbsSurfaceEvaluation::isClosed(data, false);
}

bool
NurbsSurface::isVPeriodic() const
{
    return data.getVBasis().isPeriodic();
}

bool
NurbsSurface::isVRational() const
{
    return data.isVRational();
}

bool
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
    return getChecked(data.getVBasis().getKnots(), vIndex);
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
    return getChecked(data.getVBasis().getMultiplicities(), vIndex);
}

const RangedArray<int>&
NurbsSurface::getVMultiplicities() const
{
    return data.getVBasis().getMultiplicities();
}

NurbsCurve*
NurbsSurface::getVIsoparametricCurve(const double vParameter, const bool checkRational) const
{
    return new NurbsCurve(_NurbsSurfaceEvaluation::extractIsoparametricCurve(data, false, vParameter, checkRational));
}

void
NurbsSurface::locateVParameter(const double vParameter, const double parametricTolerance, int& firstKnotIndex,
    int& lastKnotIndex, const bool withKnotRepetition) const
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
    data.setPoleLine(false, vIndex, linePoles);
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
    data.setWeightLine(false, vIndex, lineWeights);
    dataChanged();
}

void
NurbsSurface::setPoleRow(const int uIndex, const RangedArray<Vector3Dd>& linePoles)
{
    data.setPoleLine(true, uIndex, linePoles);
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
    data.setWeightLine(true, uIndex, lineWeights);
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
        throw java::IndexOutOfBoundsException("NurbsSurface::getPole");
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
        throw java::IndexOutOfBoundsException("NurbsSurface::getWeight");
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
    if (alternateEvaluationRef != nullptr && alternateEvaluationRef->tryEvaluatePoint(uParameter, vParameter, result)) {
        return result;
    }
    return _NurbsSurfaceEvaluation::evaluatePoint(data, uParameter, vParameter);
}

DifferentiableSurface::ValuesUpToFirstDerivative
NurbsSurface::evaluateUpToFirstDerivative(const double uParameter, const double vParameter) const
{
    DifferentiableSurface::ValuesUpToFirstDerivative result;
    if (alternateEvaluationRef != nullptr &&
        alternateEvaluationRef->tryEvaluateUpToFirstDerivative(uParameter, vParameter, result)) {
        return result;
    }
    return _NurbsSurfaceEvaluation::evaluateUpToFirstDerivative(data, uParameter, vParameter);
}

DifferentiableSurface::ValuesUpToSecondDerivative
NurbsSurface::evaluateUpToSecondDerivative(const double uParameter, const double vParameter) const
{
    DifferentiableSurface::ValuesUpToSecondDerivative result;
    if (alternateEvaluationRef != nullptr &&
        alternateEvaluationRef->tryEvaluateUpToSecondDerivative(uParameter, vParameter, result)) {
        return result;
    }
    return _NurbsSurfaceEvaluation::evaluateUpToSecondDerivative(data, uParameter, vParameter);
}

DifferentiableSurface::ValuesUpToThirdDerivative
NurbsSurface::evaluateUpToThirdDerivative(const double uParameter, const double vParameter) const
{
    DifferentiableSurface::ValuesUpToThirdDerivative result;
    if (alternateEvaluationRef != nullptr &&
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
        throw java::IllegalArgumentException("The orders of the derivative are negative, or both zero");
    }
    Vector3Dd result;
    if (alternateEvaluationRef != nullptr &&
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
        resolutionKnown = true;
    }
    uTolerance = tolerance3D * uResolution;
    vTolerance = tolerance3D * vResolution;
}
