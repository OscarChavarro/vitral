#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveData.h"

#include <cmath>

#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsTolerances.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/UnitWeights.h"

namespace {

/** Tells if there are different weights. */
bool
isRationalWeights(const RangedArray<double>& weights)
{
    for (int weightIndex = weights.getLower(); weightIndex < weights.getUpper(); weightIndex++) {
        if (std::abs(weights[weightIndex] - weights[weightIndex + 1]) > NurbsTolerances::RESOLUTION) {
            return true;
        }
    }
    return false;
}

} // namespace

_NurbsCurveData::_NurbsCurveData(const RangedArray<Vector3Dd>& poles, const RangedArray<double>& knots,
    const RangedArray<int>& multiplicities, const int degree, const bool periodic)
    : basis(knots, multiplicities, degree, periodic), weightsArray(UnitWeights::forCurve(poles.getLength()))
{
    if (poles.getLength() < 2) {
        throw InvalidBSplineException("BSpline curve: at least 2 poles required");
    }
    if (poles.getLength() != basis.getNumberOfFunctions()) {
        throw InvalidBSplineException("BSpline curve: # Poles and degree mismatch");
    }
    this->poles.resize(1, poles.getLength(), false);
    this->poles.copyValues(poles);
}

_NurbsCurveData::_NurbsCurveData(const RangedArray<Vector3Dd>& poles, const RangedArray<double>& weights,
    const RangedArray<double>& knots, const RangedArray<int>& multiplicities, const int degree, const bool periodic,
    const bool checkRational)
    : _NurbsCurveData(poles, knots, multiplicities, degree, periodic)
{
    if (weights.getLength() != poles.getLength()) {
        throw InvalidBSplineException("NurbsCurve: Weights and Poles array size mismatch");
    }
    for (int weightIndex = weights.getLower(); weightIndex <= weights.getUpper(); weightIndex++) {
        if (weights(weightIndex) <= NurbsTolerances::RESOLUTION) {
            throw InvalidBSplineException("NurbsCurve: Weights values too small");
        }
    }
    rational = !checkRational || isRationalWeights(weights);
    if (rational) {
        RangedArray<double> ownWeights(1, weights.getLength());
        ownWeights.copyValues(weights);
        this->weightsArray = static_cast<RangedArray<double>&&>(ownWeights);
    }
}

_NurbsCurveData::_NurbsCurveData(const _NurbsCurveData& other)
    : basis(other.basis),
      poles(other.poles),
      weightsArray(
          other.rational ? RangedArray<double>(other.weightsArray) : UnitWeights::forCurve(other.poles.getLength())),
      rational(other.rational)
{}

void
_NurbsCurveData::setPole(const int index, const Vector3Dd& pole)
{
    if (index < 1 || index > poles.getLength()) {
        throw java::IndexOutOfBoundsException("BSpline curve: SetPole: index and #pole mismatch");
    }
    poles(index) = pole;
}

void
_NurbsCurveData::setPoles(RangedArray<Vector3Dd>&& value)
{
    poles = static_cast<RangedArray<Vector3Dd>&&>(value);
}

void
_NurbsCurveData::setWeight(const int index, const double weight)
{
    if (index < 1 || index > poles.getLength()) {
        throw java::IndexOutOfBoundsException("BSpline curve: SetWeight: Index and #pole mismatch");
    }
    if (weight <= NurbsTolerances::RESOLUTION) {
        throw InvalidBSplineException("BSpline curve: SetWeight: Weight too small");
    }

    if (!rational) {
        if (std::abs(weight - 1.) <= NurbsTolerances::RESOLUTION) {
            return;
        }
        // The weights of a curve that is not rational are in shared memory
        weightsArray = RangedArray<double>(static_cast<const RangedArray<double>&>(weightsArray));
        weightsArray(index) = weight;
        rational = true;
        return;
    }

    weightsArray(index) = weight;
    rational = isRationalWeights(weightsArray);
    if (!rational) {
        weightsArray = UnitWeights::forCurve(poles.getLength());
    }
}

void
_NurbsCurveData::setPolesAndWeights(RangedArray<Vector3Dd>&& newPoles, RangedArray<double>&& newWeights)
{
    poles = static_cast<RangedArray<Vector3Dd>&&>(newPoles);
    if (rational) {
        weightsArray = static_cast<RangedArray<double>&&>(newWeights);
    } else {
        weightsArray = UnitWeights::forCurve(poles.getLength());
    }
}

void
_NurbsCurveData::transform(const Matrix4x4d& matrix)
{
    for (int poleIndex = 1; poleIndex <= poles.getLength(); poleIndex++) {
        poles(poleIndex) = matrix.multiply(poles(poleIndex));
    }
}

bool
_NurbsCurveData::isEqual(const _NurbsCurveData& other, const double tolerance) const
{
    const RangedArray<double>& knots = basis.getKnots();
    const RangedArray<int>& multiplicities = basis.getMultiplicities();
    const RangedArray<double>& otherKnots = other.basis.getKnots();
    if (basis.getDegree() != other.basis.getDegree() || rational != other.rational ||
        knots.getLength() != otherKnots.getLength() || poles.getLength() != other.poles.getLength()) {
        return false;
    }

    for (int poleIndex = 1; poleIndex <= poles.getLength(); poleIndex++) {
        const Vector3Dd& pole = poles(poleIndex);
        const Vector3Dd& otherPole = other.poles(poleIndex);
        if (std::abs(pole.x() - otherPole.x()) > tolerance || std::abs(pole.y() - otherPole.y()) > tolerance ||
            std::abs(pole.z() - otherPole.z()) > tolerance) {
            return false;
        }
    }

    for (int knotIndex = 1; knotIndex <= knots.getLength(); knotIndex++) {
        if (std::abs(knots(knotIndex) - otherKnots(knotIndex)) > NurbsTolerances::getParametric(tolerance) ||
            multiplicities(knotIndex) != other.basis.getMultiplicities()(knotIndex)) {
            return false;
        }
    }

    if (rational) {
        for (int weightIndex = 1; weightIndex <= weightsArray.getLength(); weightIndex++) {
            if (std::abs(weightsArray(weightIndex) - other.weightsArray(weightIndex)) >
                java::Math::ulp(weightsArray(weightIndex))) {
                return false;
            }
        }
    }
    return true;
}
