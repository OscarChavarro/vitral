// Created on: 1993-03-09
// Created by: JCV

#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/AlternateCurveEvaluation.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/CurveSampler.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/DifferentiableCurve.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsTolerances.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveData.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveEvaluation.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveModification.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotDistribution.h"
#include "vsdk/toolkit/mathCore/numerics/ContinuityOrder.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.h"

const double NurbsCurve::EXPORT_ANGULAR_DEFLECTION = 0.17453292519943295;
const double NurbsCurve::EXPORT_RELATIVE_DEFLECTION = 0.002;

const Class NurbsCurve::CLASS = { "NurbsCurve", &Curve::CLASS };

const Class*
NurbsCurve::getClass() const
{
    return &CLASS;
}

NurbsCurve::NurbsCurve(const RangedArray<Vector3Dd>& poles, const RangedArray<double>& knots,
    const RangedArray<int>& multiplicities, const int degree, const BOOLEAN periodic)
    : data(poles, knots, multiplicities, degree, periodic),
      alternateEvaluationRef(NULL),
      resolution(0.0),
      resolutionKnown(FALSE)
{}

NurbsCurve::NurbsCurve(const RangedArray<Vector3Dd>& poles, const RangedArray<double>& weights,
    const RangedArray<double>& knots, const RangedArray<int>& multiplicities, const int degree, const BOOLEAN periodic,
    const BOOLEAN checkRational)
    : data(poles, weights, knots, multiplicities, degree, periodic, checkRational),
      alternateEvaluationRef(NULL),
      resolution(0.0),
      resolutionKnown(FALSE)
{}

NurbsCurve::NurbsCurve(const _NurbsCurveData& data)
    : data(data), alternateEvaluationRef(NULL), resolution(0.0), resolutionKnown(FALSE)
{}

NurbsCurve::NurbsCurve(const NurbsCurve& other)
    : BoundedCurve(other),
      Curve(other),
      data(other.data),
      alternateEvaluationRef(other.alternateEvaluationRef),
      resolution(0.0),
      resolutionKnown(FALSE)
{}

NurbsCurve*
NurbsCurve::copy() const
{
    return new NurbsCurve(*this);
}

/// OWN (return): new object; the caller deletes it.
Geometry*
NurbsCurve::copyGeometry() const
{
    return copy();
}

double*
NurbsCurve::getMinMax() const
{
    const RangedArray<Vector3Dd>& poles = getPoles();
    Vector3Dd minimum = poles.getValue(poles.getLower());
    Vector3Dd maximum = minimum;
    for (int index = poles.getLower() + 1; index <= poles.getUpper(); index++) {
        const Vector3Dd& pole = poles.getValue(index);
        minimum = Vector3Dd(Math::min(minimum.x(), pole.x()), Math::min(minimum.y(), pole.y()),
            Math::min(minimum.z(), pole.z()));
        maximum = Vector3Dd(Math::max(maximum.x(), pole.x()), Math::max(maximum.y(), pole.y()),
            Math::max(maximum.z(), pole.z()));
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
NurbsCurve::getBounds(GeometryBounds& result) const
{
    /// OWN: deleted here.
    double* minMax = getMinMax();
    result.setFinite(Vector3Dd(minMax[0], minMax[1], minMax[2]), Vector3Dd(minMax[3], minMax[4], minMax[5]));
    delete[] minMax;
}

/// OWN (return): new object; the caller deletes it.
Calligraphic3DBuffer*
NurbsCurve::exportToCalligraphic3DBuffer()
{
    ArrayList<double> corners;
    for (int k = getKnots().getLower(); k <= getKnots().getUpper(); k++) {
        if (getMultiplicity(k) >= getDegree()) {
            corners.add(getKnot(k));
        }
    }
    /// OWN: deleted here.
    double* minMax = getMinMax();
    const double size =
        Vector3Dd(minMax[3] - minMax[0], minMax[4] - minMax[1], minMax[5] - minMax[2]).length();
    delete[] minMax;

    CurveSampler sampler(*this, EXPORT_ANGULAR_DEFLECTION, EXPORT_RELATIVE_DEFLECTION * size);
    sampler.divide(getFirstParameter(), getLastParameter(), corners);
    /// OWN: returned to the caller.
    Calligraphic3DBuffer* lines = new Calligraphic3DBuffer();
    for (long i = 0; i + 1 < sampler.getPoints().size(); i++) {
        lines->add3DLine(sampler.getPoints().get(i), sampler.getPoints().get(i + 1));
    }
    return lines;
}

BOOLEAN
NurbsCurve::doIntersectionFirstHit(const Ray&, RayHit*) const
{
    return FALSE;
}

void
NurbsCurve::dataChanged()
{
    clearAlternateEvaluation();
    resolutionKnown = FALSE;
}

void
NurbsCurve::setAlternateEvaluation(AlternateCurveEvaluation* value)
{
    if (value != NULL) {
        value->validate(this);
    }
    alternateEvaluationRef = value;
}

int
NurbsCurve::getMaximumDegree()
{
    return BSplineCurveAlgorithms::getMaximumDegree();
}

void
NurbsCurve::increaseDegree(const int degree)
{
    if (_NurbsCurveModification::increaseDegree(data, degree)) {
        dataChanged();
    }
}

void
NurbsCurve::increaseMultiplicity(const int index, const int multiplicity)
{
    increaseMultiplicity(index, index, multiplicity);
}

void
NurbsCurve::increaseMultiplicity(const int firstKnotIndex, const int lastKnotIndex, const int multiplicity)
{
    data.getBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
    RangedArray<double> knots(firstKnotIndex, lastKnotIndex);
    RangedArray<int> missingMultiplicities(firstKnotIndex, lastKnotIndex);
    for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
        knots(knotIndex) = getKnots()(knotIndex);
        missingMultiplicities(knotIndex) = multiplicity - getMultiplicities()(knotIndex);
    }
    insertKnots(knots, missingMultiplicities, Math::ulp(1.), TRUE);
}

void
NurbsCurve::incrementMultiplicity(const int firstKnotIndex, const int lastKnotIndex, const int step)
{
    data.getBasis().checkKnotIndices(firstKnotIndex, lastKnotIndex);
    RangedArray<double> knots(firstKnotIndex, lastKnotIndex);
    for (int knotIndex = firstKnotIndex; knotIndex <= lastKnotIndex; knotIndex++) {
        knots(knotIndex) = getKnots()(knotIndex);
    }
    insertKnots(knots, RangedArray<int>::filled(firstKnotIndex, lastKnotIndex, step), Math::ulp(1.), TRUE);
}

void
NurbsCurve::insertKnot(
    const double parameter, const int multiplicity, const double parametricTolerance, const BOOLEAN addMultiplicities)
{
    insertKnots(RangedArray<double>::filled(1, 1, parameter), RangedArray<int>::filled(1, 1, multiplicity),
        parametricTolerance, addMultiplicities);
}

void
NurbsCurve::insertKnots(const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
    const double parametricTolerance, const BOOLEAN addMultiplicities)
{
    if (_NurbsCurveModification::insertKnots(data, knots, multiplicities, parametricTolerance, addMultiplicities)) {
        dataChanged();
    }
}

BOOLEAN
NurbsCurve::removeKnot(const int index, const int multiplicity, const double tolerance)
{
    BOOLEAN changed;
    const BOOLEAN possible = _NurbsCurveModification::removeKnot(data, index, multiplicity, tolerance, changed);
    if (changed) {
        dataChanged();
    }
    return possible;
}

void
NurbsCurve::reverse()
{
    dataChanged();
    _NurbsCurveModification::reverse(data);
}

double
NurbsCurve::getReversedParameter(const double parameter) const
{
    return getFirstParameter() + getLastParameter() - parameter;
}

void
NurbsCurve::segment(const double firstParameter, const double lastParameter, const double tolerance)
{
    dataChanged();
    _NurbsCurveModification::segment(data, firstParameter, lastParameter, tolerance);
}

void
NurbsCurve::setKnot(const int index, const double knot)
{
    if (data.changeBasis().setKnot(index, knot)) {
        dataChanged();
    }
}

void
NurbsCurve::setKnots(const RangedArray<double>& value)
{
    data.changeBasis().setKnots(value);
    dataChanged();
}

void
NurbsCurve::setKnot(const int index, const double knot, const int multiplicity)
{
    increaseMultiplicity(index, multiplicity);
    setKnot(index, knot);
}

void
NurbsCurve::normalizeParameter(double& parameter) const
{
    data.getBasis().normalizeParameter(parameter);
}

void
NurbsCurve::setPeriodic()
{
    dataChanged();
    _NurbsCurveModification::setPeriodic(data);
}

void
NurbsCurve::setOrigin(const int value)
{
    _NurbsCurveModification::setOrigin(data, value);
    dataChanged();
}

void
NurbsCurve::setOrigin(const double parameter, const double tolerance)
{
    if (_NurbsCurveModification::setOrigin(data, parameter, tolerance)) {
        dataChanged();
    }
}

void
NurbsCurve::setNotPeriodic()
{
    if (_NurbsCurveModification::setNotPeriodic(data)) {
        dataChanged();
    }
}

void
NurbsCurve::setPole(const int index, const Vector3Dd& point)
{
    data.setPole(index, point);
    dataChanged();
}

void
NurbsCurve::setPole(const int index, const Vector3Dd& point, const double weight)
{
    setPole(index, point);
    setWeight(index, weight);
}

void
NurbsCurve::setWeight(const int index, const double weight)
{
    data.setWeight(index, weight);
    dataChanged();
}

void
NurbsCurve::movePoint(const double parameter, const Vector3Dd& point, const int firstPole, const int lastPole,
    int& firstModifiedPole, int& lastModifiedPole)
{
    const Vector3Dd displacement = point.subtract(evaluatePoint(parameter));
    if (_NurbsCurveModification::movePoint(
            data, parameter, displacement, firstPole, lastPole, firstModifiedPole, lastModifiedPole)) {
        dataChanged();
    }
}

void
NurbsCurve::movePointAndTangent(const double parameter, const Vector3Dd& point, const Vector3Dd& tangent,
    const double tolerance, const int startingCondition, const int endingCondition, int& errorStatus)
{
    // for the time being do not deal with periodic curves
    setNotPeriodic();
    const DifferentiableCurve::ValuesUpToFirstDerivative current = evaluateUpToFirstDerivative(parameter);
    if (_NurbsCurveModification::movePointAndTangent(data, parameter, point.subtract(current.getPoint()),
            tangent.subtract(current.getFirstDerivative()), tolerance, startingCondition, endingCondition,
            errorStatus)) {
        dataChanged();
    }
}

BOOLEAN
NurbsCurve::hasContinuityOrder(const int order) const
{
    return data.getBasis().hasContinuityOrder(order);
}

BOOLEAN
NurbsCurve::isTangentContinuous(
    const double firstParameter, const double lastParameter, const double angularTolerance) const
{
    return _NurbsCurveEvaluation::isTangentContinuous(data, firstParameter, lastParameter, angularTolerance);
}

BOOLEAN
NurbsCurve::isClosed() const
{
    return getStartPoint().distanceSquared(getEndPoint()) <= NurbsTolerances::COMPUTATIONAL;
}

BOOLEAN
NurbsCurve::isPeriodic() const
{
    return data.getBasis().isPeriodic();
}

BOOLEAN
NurbsCurve::isRational() const
{
    return data.isRational();
}

ContinuityOrder
NurbsCurve::getContinuity() const
{
    return data.getBasis().getContinuity();
}

int
NurbsCurve::getDegree() const
{
    return data.getBasis().getDegree();
}

Vector3Dd
NurbsCurve::evaluatePoint(const double parameter) const
{
    Vector3Dd result;
    if (alternateEvaluationRef != NULL && alternateEvaluationRef->tryEvaluatePoint(parameter, result)) {
        return result;
    }
    return _NurbsCurveEvaluation::evaluatePoint(data, parameter);
}

DifferentiableCurve::ValuesUpToFirstDerivative
NurbsCurve::evaluateUpToFirstDerivative(const double parameter) const
{
    DifferentiableCurve::ValuesUpToFirstDerivative result;
    if (alternateEvaluationRef != NULL &&
        alternateEvaluationRef->tryEvaluateUpToFirstDerivative(parameter, result)) {
        return result;
    }
    return _NurbsCurveEvaluation::evaluateUpToFirstDerivative(data, parameter);
}

DifferentiableCurve::ValuesUpToSecondDerivative
NurbsCurve::evaluateUpToSecondDerivative(const double parameter) const
{
    DifferentiableCurve::ValuesUpToSecondDerivative result;
    if (alternateEvaluationRef != NULL &&
        alternateEvaluationRef->tryEvaluateUpToSecondDerivative(parameter, result)) {
        return result;
    }
    return _NurbsCurveEvaluation::evaluateUpToSecondDerivative(data, parameter);
}

DifferentiableCurve::ValuesUpToThirdDerivative
NurbsCurve::evaluateUpToThirdDerivative(const double parameter) const
{
    DifferentiableCurve::ValuesUpToThirdDerivative result;
    if (alternateEvaluationRef != NULL &&
        alternateEvaluationRef->tryEvaluateUpToThirdDerivative(parameter, result)) {
        return result;
    }
    return _NurbsCurveEvaluation::evaluateUpToThirdDerivative(data, parameter);
}

Vector3Dd
NurbsCurve::evaluateDerivative(const double parameter, const int derivativeOrder) const
{
    if (derivativeOrder < 1) {
        throw IllegalArgumentException("The order of the derivative is not positive");
    }
    Vector3Dd result;
    if (alternateEvaluationRef != NULL &&
        alternateEvaluationRef->tryEvaluateDerivative(parameter, derivativeOrder, result)) {
        return result;
    }
    return _NurbsCurveEvaluation::evaluateDerivative(data, parameter, derivativeOrder);
}

Vector3Dd
NurbsCurve::evaluateLocalPoint(const double parameter, const int firstKnotIndex, const int lastKnotIndex) const
{
    return _NurbsCurveEvaluation::evaluateLocalPoint(data, parameter, firstKnotIndex, lastKnotIndex);
}

void
NurbsCurve::computeLocalPoint(
    const double parameter, const int firstKnotIndex, const int lastKnotIndex, Vector3Dd& point) const
{
    point = _NurbsCurveEvaluation::evaluateLocalPoint(data, parameter, firstKnotIndex, lastKnotIndex);
}

void
NurbsCurve::computeLocalUpToFirstDerivative(const double parameter, const int firstKnotIndex, const int lastKnotIndex,
    Vector3Dd& point, Vector3Dd& firstDerivative) const
{
    const DifferentiableCurve::ValuesUpToFirstDerivative result =
        _NurbsCurveEvaluation::evaluateLocalUpToFirstDerivative(data, parameter, firstKnotIndex, lastKnotIndex);
    point = result.getPoint();
    firstDerivative = result.getFirstDerivative();
}

void
NurbsCurve::computeLocalUpToSecondDerivative(const double parameter, const int firstKnotIndex, const int lastKnotIndex,
    Vector3Dd& point, Vector3Dd& firstDerivative, Vector3Dd& secondDerivative) const
{
    const DifferentiableCurve::ValuesUpToSecondDerivative result =
        _NurbsCurveEvaluation::evaluateLocalUpToSecondDerivative(data, parameter, firstKnotIndex, lastKnotIndex);
    point = result.getPoint();
    firstDerivative = result.getFirstDerivative();
    secondDerivative = result.getSecondDerivative();
}

void
NurbsCurve::computeLocalUpToThirdDerivative(const double parameter, const int firstKnotIndex, const int lastKnotIndex,
    Vector3Dd& point, Vector3Dd& firstDerivative, Vector3Dd& secondDerivative, Vector3Dd& thirdDerivative) const
{
    const DifferentiableCurve::ValuesUpToThirdDerivative result =
        _NurbsCurveEvaluation::evaluateLocalUpToThirdDerivative(data, parameter, firstKnotIndex, lastKnotIndex);
    point = result.getPoint();
    firstDerivative = result.getFirstDerivative();
    secondDerivative = result.getSecondDerivative();
    thirdDerivative = result.getThirdDerivative();
}

Vector3Dd
NurbsCurve::evaluateLocalDerivative(
    const double parameter, const int firstKnotIndex, const int lastKnotIndex, const int derivativeOrder) const
{
    return _NurbsCurveEvaluation::evaluateLocalDerivative(
        data, parameter, firstKnotIndex, lastKnotIndex, derivativeOrder);
}

Vector3Dd
NurbsCurve::getStartPoint() const
{
    if (getMultiplicities()(1) == getDegree() + 1) {
        return getPoles()(1);
    }
    return getValue(getFirstParameter());
}

Vector3Dd
NurbsCurve::getEndPoint() const
{
    if (getMultiplicities()(getNumberOfKnots()) == getDegree() + 1) {
        return getPoles()(getNumberOfPoles());
    }
    return getValue(getLastParameter());
}

int
NurbsCurve::getFirstUKnotIndex() const
{
    return data.getBasis().getFirstKnotIndex();
}

int
NurbsCurve::getLastUKnotIndex() const
{
    return data.getBasis().getLastKnotIndex();
}

double
NurbsCurve::getFirstParameter() const
{
    return data.getBasis().getFirstParameter();
}

double
NurbsCurve::getLastParameter() const
{
    return data.getBasis().getLastParameter();
}

double
NurbsCurve::getKnot(const int index) const
{
    if (index < 1 || index > getNumberOfKnots()) {
        throw IndexOutOfBoundsException("NurbsCurve::getKnot");
    }
    return getKnots()(index);
}

const RangedArray<double>&
NurbsCurve::getKnots() const
{
    return data.getBasis().getKnots();
}

const RangedArray<double>&
NurbsCurve::getKnotSequence() const
{
    return data.getBasis().getFlatKnots();
}

BSplineKnotDistribution
NurbsCurve::getKnotDistribution() const
{
    return data.getBasis().getKnotDistribution();
}

int
NurbsCurve::getMultiplicity(const int index) const
{
    if (index < 1 || index > getNumberOfKnots()) {
        throw IndexOutOfBoundsException("NurbsCurve::getMultiplicity");
    }
    return getMultiplicities()(index);
}

const RangedArray<int>&
NurbsCurve::getMultiplicities() const
{
    return data.getBasis().getMultiplicities();
}

int
NurbsCurve::getNumberOfKnots() const
{
    return data.getBasis().getKnots().getLength();
}

int
NurbsCurve::getNumberOfPoles() const
{
    return data.getNumberOfPoles();
}

const Vector3Dd&
NurbsCurve::getPole(const int index) const
{
    if (index < 1 || index > getNumberOfPoles()) {
        throw IndexOutOfBoundsException("NurbsCurve::getPole");
    }
    return getPoles()(index);
}

const RangedArray<Vector3Dd>&
NurbsCurve::getPoles() const
{
    return data.getPoles();
}

double
NurbsCurve::getWeight(const int index) const
{
    if (index < 1 || index > getNumberOfPoles()) {
        throw IndexOutOfBoundsException("NurbsCurve::getWeight");
    }
    return isRational() ? getWeightsArray()(index) : 1.;
}

const RangedArray<double>*
NurbsCurve::getWeights() const
{
    return data.getWeights();
}

void
NurbsCurve::locateUParameter(const double parameter, const double parametricTolerance, int& firstKnotIndex,
    int& lastKnotIndex, const BOOLEAN withKnotRepetition) const
{
    double newParameter = parameter;
    data.getBasis().normalizeParameter(newParameter);
    data.getBasis().locate(newParameter, parametricTolerance, firstKnotIndex, lastKnotIndex, withKnotRepetition);
}

void
NurbsCurve::transform(const Matrix4x4d& matrix)
{
    dataChanged();
    data.transform(matrix);
}

void
NurbsCurve::computeParametricTolerance(const double tolerance3D, double& uTolerance)
{
    if (!resolutionKnown) {
        resolution = _NurbsCurveEvaluation::computeResolution(data);
        resolutionKnown = TRUE;
    }
    uTolerance = tolerance3D * resolution;
}

BOOLEAN
NurbsCurve::isEqual(NurbsCurve* other, const double tolerance) const
{
    return data.isEqual(other->data, tolerance);
}
