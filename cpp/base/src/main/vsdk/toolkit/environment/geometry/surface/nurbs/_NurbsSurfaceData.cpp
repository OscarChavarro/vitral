#include "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceData.h"

#include <cmath>

#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsTolerances.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/UnitWeights.h"

namespace {

/** Tells if two weights that are together in the grid are different. */
bool
isDifferentWeight(const double weight, const double next)
{
    return std::abs(weight - next) > java::Math::ulp(std::abs(weight));
}

/** Throws the exceptions of a line of values that does not fit in the grid. */
void
checkLine(const int index, const int numberOfLines, const int lowerIndex, const int upperIndex, const int length)
{
    if (index < 1 || index > numberOfLines) {
        throw java::IndexOutOfBoundsException("NurbsSurface: Index and #pole mismatch");
    }
    if (lowerIndex < 1 || lowerIndex > length || upperIndex < 1 || upperIndex > length) {
        throw InvalidBSplineException("NurbsSurface: invalid array dimension");
    }
}

} // namespace

_NurbsSurfaceData::_NurbsSurfaceData(const RangedArray2D<Vector3Dd>& poles, const RangedArray<double>& uKnots,
    const RangedArray<double>& vKnots, const RangedArray<int>& uMultiplicities, const RangedArray<int>& vMultiplicities,
    const int uDegree, const int vDegree, const bool uPeriodic, const bool vPeriodic)
    : uBasis(uKnots, uMultiplicities, uDegree, uPeriodic),
      vBasis(vKnots, vMultiplicities, vDegree, vPeriodic),
      weightsArray(UnitWeights::forSurface(poles.getColLength(), poles.getRowLength()))
{
    if (poles.getColLength() < 2 || poles.getRowLength() < 2) {
        throw InvalidBSplineException("NurbsSurface: at least 2 poles required");
    }
    if (poles.getColLength() != uBasis.getNumberOfFunctions()) {
        throw InvalidBSplineException("NurbsSurface: # U Poles and degree mismatch");
    }
    if (poles.getRowLength() != vBasis.getNumberOfFunctions()) {
        throw InvalidBSplineException("NurbsSurface: # V Poles and degree mismatch");
    }
    this->poles.resize(1, poles.getColLength(), 1, poles.getRowLength(), false);
    this->poles.copyValues(poles);
}

_NurbsSurfaceData::_NurbsSurfaceData(const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>& weights,
    const RangedArray<double>& uKnots, const RangedArray<double>& vKnots, const RangedArray<int>& uMultiplicities,
    const RangedArray<int>& vMultiplicities, const int uDegree, const int vDegree, const bool uPeriodic,
    const bool vPeriodic)
    : _NurbsSurfaceData(poles, uKnots, vKnots, uMultiplicities, vMultiplicities, uDegree, vDegree, uPeriodic, vPeriodic)
{
    if (weights.getColLength() != poles.getColLength()) {
        throw InvalidBSplineException("NurbsSurface: U Weights and Poles array size mismatch");
    }
    if (weights.getRowLength() != poles.getRowLength()) {
        throw InvalidBSplineException("NurbsSurface: V Weights and Poles array size mismatch");
    }
    for (int row = weights.getLowerRow(); row <= weights.getUpperRow(); row++) {
        for (int column = weights.getLowerCol(); column <= weights.getUpperCol(); column++) {
            if (weights(row, column) <= NurbsTolerances::RESOLUTION) {
                throw InvalidBSplineException("NurbsSurface: Weights values too small");
            }
        }
    }

    RangedArray2D<double> ownWeights(1, poles.getColLength(), 1, poles.getRowLength());
    ownWeights.copyValues(weights);
    this->weightsArray = static_cast<RangedArray2D<double>&&>(ownWeights);
    updateRational();
}

_NurbsSurfaceData::_NurbsSurfaceData(const _NurbsSurfaceData& other)
    : uBasis(other.uBasis),
      vBasis(other.vBasis),
      poles(other.poles),
      weightsArray(other.isRational()
              ? RangedArray2D<double>(other.weightsArray)
              : UnitWeights::forSurface(other.poles.getColLength(), other.poles.getRowLength())),
      uRational(other.uRational),
      vRational(other.vRational)
{}

void
_NurbsSurfaceData::prepareWeightChange()
{
    if (!isRational()) {
        // The weights of a surface that is not rational are in shared memory
        weightsArray = RangedArray2D<double>(static_cast<const RangedArray2D<double>&>(weightsArray));
    }
}

void
_NurbsSurfaceData::updateRational()
{
    uRational = false;
    vRational = false;
    for (int row = 1; row <= weightsArray.getUpperRow() && !(uRational && vRational); row++) {
        for (int column = 1; column <= weightsArray.getUpperCol(); column++) {
            uRational = uRational ||
                (column < weightsArray.getUpperCol() &&
                    isDifferentWeight(weightsArray(row, column), weightsArray(row, column + 1)));
            vRational = vRational ||
                (row < weightsArray.getUpperRow() &&
                    isDifferentWeight(weightsArray(row, column), weightsArray(row + 1, column)));
        }
    }
    if (!isRational()) {
        weightsArray = UnitWeights::forSurface(poles.getColLength(), poles.getRowLength());
    }
}

void
_NurbsSurfaceData::setPole(const int uIndex, const int vIndex, const Vector3Dd& pole)
{
    if (uIndex < 1 || uIndex > poles.getColLength() || vIndex < 1 || vIndex > poles.getRowLength()) {
        throw java::IndexOutOfBoundsException("NurbsSurface::setPole: Index and #pole mismatch");
    }
    poles.setValue(uIndex, vIndex, pole);
}

void
_NurbsSurfaceData::setPoleLine(const bool isRow, const int index, const RangedArray<Vector3Dd>& lineValues)
{
    checkLine(index, getNumberOfPoles(isRow), lineValues.getLower(), lineValues.getUpper(), getNumberOfPoles(!isRow));
    for (int lineIndex = lineValues.getLower(); lineIndex <= lineValues.getUpper(); lineIndex++) {
        poles(isRow ? index : lineIndex, isRow ? lineIndex : index) = lineValues(lineIndex);
    }
}

void
_NurbsSurfaceData::setWeight(const int uIndex, const int vIndex, const double weight)
{
    if (weight <= NurbsTolerances::RESOLUTION) {
        throw InvalidBSplineException("NurbsSurface::setWeight: Weight too small");
    }
    if (uIndex < 1 || uIndex > poles.getColLength() || vIndex < 1 || vIndex > poles.getRowLength()) {
        throw java::IndexOutOfBoundsException("NurbsSurface::setWeight: Index and #pole mismatch");
    }
    prepareWeightChange();
    weightsArray(uIndex, vIndex) = weight;
    updateRational();
}

void
_NurbsSurfaceData::setWeightLine(const bool isRow, const int index, const RangedArray<double>& lineValues)
{
    checkLine(index, getNumberOfPoles(isRow), lineValues.getLower(), lineValues.getUpper(), getNumberOfPoles(!isRow));
    for (int lineIndex = lineValues.getLower(); lineIndex <= lineValues.getUpper(); lineIndex++) {
        if (lineValues(lineIndex) <= NurbsTolerances::RESOLUTION) {
            throw InvalidBSplineException("NurbsSurface: Weight too small");
        }
    }
    prepareWeightChange();
    for (int lineIndex = lineValues.getLower(); lineIndex <= lineValues.getUpper(); lineIndex++) {
        weightsArray(isRow ? index : lineIndex, isRow ? lineIndex : index) = lineValues(lineIndex);
    }
    updateRational();
}

void
_NurbsSurfaceData::setPoles(RangedArray2D<Vector3Dd>&& value)
{
    poles = static_cast<RangedArray2D<Vector3Dd>&&>(value);
}

void
_NurbsSurfaceData::setPolesAndWeights(RangedArray2D<Vector3Dd>&& newPoles, RangedArray2D<double>&& newWeights)
{
    poles = static_cast<RangedArray2D<Vector3Dd>&&>(newPoles);
    if (isRational()) {
        weightsArray = static_cast<RangedArray2D<double>&&>(newWeights);
    } else {
        weightsArray = UnitWeights::forSurface(poles.getColLength(), poles.getRowLength());
    }
}

void
_NurbsSurfaceData::exchangeUV()
{
    const int numberOfUPoles = poles.getRowLength();
    const int numberOfVPoles = poles.getColLength();
    RangedArray2D<Vector3Dd> newPoles(1, numberOfUPoles, 1, numberOfVPoles);
    RangedArray2D<double> newWeights;
    if (isRational()) {
        newWeights = RangedArray2D<double>(1, numberOfUPoles, 1, numberOfVPoles);
    }
    for (int row = 1; row <= numberOfUPoles; row++) {
        for (int column = 1; column <= numberOfVPoles; column++) {
            newPoles(row, column) = poles(column, row);
            if (isRational()) {
                newWeights(row, column) = weightsArray(column, row);
            }
        }
    }
    setPolesAndWeights(
        static_cast<RangedArray2D<Vector3Dd>&&>(newPoles), static_cast<RangedArray2D<double>&&>(newWeights));
    const bool oldURational = uRational;
    uRational = vRational;
    vRational = oldURational;
    BSplineBasis oldUBasis(static_cast<BSplineBasis&&>(uBasis));
    uBasis = static_cast<BSplineBasis&&>(vBasis);
    vBasis = static_cast<BSplineBasis&&>(oldUBasis);
}

void
_NurbsSurfaceData::transform(const Matrix4x4d& matrix)
{
    for (int column = 1; column <= poles.getUpperCol(); column++) {
        for (int row = 1; row <= poles.getUpperRow(); row++) {
            poles(row, column) = matrix.multiply(poles(row, column));
        }
    }
}
