#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveData.h"

#include <math.h>

#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsTolerances.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/UnitWeights.h"

/** Tells if there are different weights. */
static BOOLEAN
isRationalWeights(const RangedArray<double>& weights)
{
    for (int weightIndex = weights.getLower(); weightIndex < weights.getUpper(); weightIndex++) {
        if (fabs(weights[weightIndex] - weights[weightIndex + 1]) > NurbsTolerances::RESOLUTION) {
            return TRUE;
        }
    }
    return FALSE;
}

void
_NurbsCurveData::copyPoles(const RangedArray<Vector3Dd>& poles)
{
    if (poles.getLength() < 2) {
        throw InvalidBSplineException("BSpline curve: at least 2 poles required");
    }
    if (poles.getLength() != basis.getNumberOfFunctions()) {
        throw InvalidBSplineException("BSpline curve: # Poles and degree mismatch");
    }
    this->poles.resize(1, poles.getLength(), FALSE);
    this->poles.copyValues(poles);
    useUnitWeights();
}

void
_NurbsCurveData::useUnitWeights()
{
    RangedArray<double> unitWeights(UnitWeights::forCurve(poles.getLength()));
    weightsArray.move(unitWeights);
}

_NurbsCurveData::_NurbsCurveData(const RangedArray<Vector3Dd>& poles, const RangedArray<double>& knots,
    const RangedArray<int>& multiplicities, const int degree, const BOOLEAN periodic)
    : basis(knots, multiplicities, degree, periodic), rational(FALSE)
{
    copyPoles(poles);
}

_NurbsCurveData::_NurbsCurveData(const RangedArray<Vector3Dd>& poles, const RangedArray<double>& weights,
    const RangedArray<double>& knots, const RangedArray<int>& multiplicities, const int degree, const BOOLEAN periodic,
    const BOOLEAN checkRational)
    : basis(knots, multiplicities, degree, periodic), rational(FALSE)
{
    copyPoles(poles);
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
        weightsArray.move(ownWeights);
    }
}

_NurbsCurveData::_NurbsCurveData(const _NurbsCurveData& other)
    : basis(other.basis), poles(other.poles), rational(other.rational)
{
    if (rational) {
        weightsArray = other.weightsArray;
    } else {
        useUnitWeights();
    }
}

void
_NurbsCurveData::setPole(const int index, const Vector3Dd& pole)
{
    if (index < 1 || index > poles.getLength()) {
        throw IndexOutOfBoundsException("BSpline curve: SetPole: index and #pole mismatch");
    }
    poles(index) = pole;
}

void
_NurbsCurveData::setPoles(RangedArray<Vector3Dd>& value)
{
    poles.move(value);
}

void
_NurbsCurveData::setWeight(const int index, const double weight)
{
    if (index < 1 || index > poles.getLength()) {
        throw IndexOutOfBoundsException("BSpline curve: SetWeight: Index and #pole mismatch");
    }
    if (weight <= NurbsTolerances::RESOLUTION) {
        throw InvalidBSplineException("BSpline curve: SetWeight: Weight too small");
    }

    if (!rational) {
        if (fabs(weight - 1.) <= NurbsTolerances::RESOLUTION) {
            return;
        }
        // The weights of a curve that is not rational are in shared memory
        RangedArray<double> ownWeights(weightsArray);
        weightsArray.move(ownWeights);
        weightsArray(index) = weight;
        rational = TRUE;
        return;
    }

    weightsArray(index) = weight;
    rational = isRationalWeights(weightsArray);
    if (!rational) {
        useUnitWeights();
    }
}

void
_NurbsCurveData::setPolesAndWeights(RangedArray<Vector3Dd>& newPoles, RangedArray<double>& newWeights)
{
    poles.move(newPoles);
    if (rational) {
        weightsArray.move(newWeights);
    } else {
        useUnitWeights();
    }
}

void
_NurbsCurveData::transform(const Matrix4x4d& matrix)
{
    for (int poleIndex = 1; poleIndex <= poles.getLength(); poleIndex++) {
        poles(poleIndex) = matrix.multiply(poles(poleIndex));
    }
}

BOOLEAN
_NurbsCurveData::isEqual(const _NurbsCurveData& other, const double tolerance) const
{
    const RangedArray<double>& knots = basis.getKnots();
    const RangedArray<int>& multiplicities = basis.getMultiplicities();
    const RangedArray<double>& otherKnots = other.basis.getKnots();
    if (basis.getDegree() != other.basis.getDegree() || rational != other.rational ||
        knots.getLength() != otherKnots.getLength() || poles.getLength() != other.poles.getLength()) {
        return FALSE;
    }

    for (int poleIndex = 1; poleIndex <= poles.getLength(); poleIndex++) {
        const Vector3Dd& pole = poles(poleIndex);
        const Vector3Dd& otherPole = other.poles(poleIndex);
        if (fabs(pole.x() - otherPole.x()) > tolerance || fabs(pole.y() - otherPole.y()) > tolerance ||
            fabs(pole.z() - otherPole.z()) > tolerance) {
            return FALSE;
        }
    }

    for (int knotIndex = 1; knotIndex <= knots.getLength(); knotIndex++) {
        if (fabs(knots(knotIndex) - otherKnots(knotIndex)) > NurbsTolerances::getParametric(tolerance) ||
            multiplicities(knotIndex) != other.basis.getMultiplicities()(knotIndex)) {
            return FALSE;
        }
    }

    if (rational) {
        for (int weightIndex = 1; weightIndex <= weightsArray.getLength(); weightIndex++) {
            if (fabs(weightsArray(weightIndex) - other.weightsArray(weightIndex)) >
                Math::ulp(weightsArray(weightIndex))) {
                return FALSE;
            }
        }
    }
    return TRUE;
}
