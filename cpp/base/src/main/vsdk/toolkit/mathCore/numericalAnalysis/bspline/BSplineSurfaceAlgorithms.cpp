// Created on: 1991-08-26
// Created by: JCV

// Modified RLE Aug 93 - Complete rewrite
// xab  21-Mar-95  implemented cache mechanism
// pmn  25-09-96   Interpolation
// jct  25-09-96 : Correction de l'alloc de LocalArray dans computeRationalDerivative.
// pmn  07-10-96 : Correction de DN dans le cas rationnal.
// pmn  06-02-97 : Correction des poids dans computeRationalDerivative. (PRO700)

#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineSurfaceAlgorithms.h"

#include <cmath>
#include <cstring>

#include "java/lang/Math.h"

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasisRecurrence.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialAlgorithms.h"

// for null derivatives
static constexpr double ZERO_COORDINATES[3] = {0.0, 0.0, 0.0};

namespace {
/** Maximum supported degree for B-spline surfaces. */
static constexpr int MAXIMUM_DEGREE = BSplineCurveAlgorithms::getMaximumDegree();

// struct : BSplineSurfaceDataContainer
// purpose: Auxiliary structure providing buffers for poles and knots used in
//         evaluation of bspline (allocated in the stack)
class BSplineSurfaceDataContainer {
private:
    int weightExponent; // Binary scale of the homogeneous coefficients.
    double poles[4 * (MAXIMUM_DEGREE + 1) * (MAXIMUM_DEGREE + 1)];
    double firstKnots[2 * MAXIMUM_DEGREE];
    double secondKnots[2 * MAXIMUM_DEGREE];
    double derivatives[48];

public:
    int getWeightExponent() const { return weightExponent; }

    void setWeightExponent(int value) { weightExponent = value; }

    int& changeWeightExponent() { return weightExponent; }

    const double* getPoles() const { return poles; }

    double* changePoles() { return poles; }

    double* changeFirstKnots() { return firstKnots; }

    double* changeSecondKnots() { return secondKnots; }

    double* changeDerivatives() { return derivatives; }
};

// Evaluate each direction once, with the other direction stored as coordinates.
void
evaluateCache(const double uParameter, const double vParameter, const int uDegree, const int vDegree,
    const size_t dimension, BSplineSurfaceDataContainer& data)
{
    const size_t numberOfUPoles = static_cast<size_t>(uDegree + 1);
    const size_t numberOfVPoles = static_cast<size_t>(vDegree + 1);
    BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(uParameter, uDegree, uDegree,
        data.changeFirstKnots()[0], static_cast<int>(dimension * numberOfVPoles), data.changePoles()[0]);
    const size_t numberOfCoordinates = numberOfUPoles * numberOfVPoles * dimension;
    double localTransposed[4 * (MAXIMUM_DEGREE + 1)];
    RangedArray<double> transposedStorage = numberOfCoordinates <= 4 * (MAXIMUM_DEGREE + 1)
        ? RangedArray<double>(localTransposed, numberOfCoordinates)
        : RangedArray<double>(numberOfCoordinates);
    double* const transposed = transposedStorage.getData();
    for (size_t uPoleIndex = 0; uPoleIndex < numberOfUPoles; ++uPoleIndex) {
        for (size_t vPoleIndex = 0; vPoleIndex < numberOfVPoles; ++vPoleIndex) {
            std::memcpy(&transposed[(vPoleIndex * numberOfUPoles + uPoleIndex) * dimension],
                data.getPoles() + (uPoleIndex * numberOfVPoles + vPoleIndex) * dimension,
                static_cast<size_t>(dimension) * sizeof(double));
        }
    }
    BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(vParameter, vDegree, vDegree,
        data.changeSecondKnots()[0], static_cast<int>(dimension * numberOfUPoles), transposed[0]);
    for (size_t uPoleIndex = 0; uPoleIndex < numberOfUPoles; ++uPoleIndex) {
        for (size_t vPoleIndex = 0; vPoleIndex < numberOfVPoles; ++vPoleIndex) {
            std::memcpy(data.changePoles() + (uPoleIndex * numberOfVPoles + vPoleIndex) * dimension,
                &transposed[(vPoleIndex * numberOfUPoles + uPoleIndex) * dimension],
                static_cast<size_t>(dimension) * sizeof(double));
        }
    }
}

// An explicit domain span selects its polynomial even when uParameter lies outside that span.
void
locateSpan(const int degree, const RangedArray<double>& knots, const RangedArray<int>* multiplicities,
    const bool periodic, const double parameter, int& index, double& newParameter)
{
    bool isUsable = false;
    if (multiplicities != nullptr) {
        const int firstIndex =
            periodic ? knots.getLower() : BSplineKnotAlgorithms::getFirstUKnotIndex(degree, *multiplicities);
        const int lastIndex =
            periodic ? knots.getUpper() : BSplineKnotAlgorithms::getLastUKnotIndex(degree, *multiplicities);
        isUsable = index >= firstIndex && index < lastIndex;
    } else {
        const int firstIndex = knots.getLower() + degree;
        const int lastIndex = knots.getUpper() - degree;
        if (!periodic && lastIndex - firstIndex == 1) {
            index = firstIndex;
        }
        isUsable = index >= firstIndex && index < lastIndex && knots.getValue(index) < knots.getValue(index + 1);
    }
    if (isUsable) {
        newParameter = parameter;
        return;
    }
    index = knots.getLower() - 1;
    BSplineKnotAlgorithms::locateParameter(degree, knots, multiplicities, parameter, periodic, index, newParameter);
}

} // namespace

//                     Evaluation methods

// function : computeRationalDerivative
// purpose  : computes the rational derivatives when we have the
//           the derivatives of the homogeneous numerator and the
//           the derivatives of the denominator

void
BSplineSurfaceAlgorithms::computeRationalDerivative(const int uDegree, const int vDegree, const int uDerivativeOrder,
    const int vDerivativeOrder, double& homogeneousDerivatives, double& rationalDerivatives, const bool all)
{
    //
    //  if all is True all derivatives are computed. if Not only
    //  the requested N, M is computed
    //
    //                                           Numerator(u,v)
    //   let f(u,v) be a rational function  = ------------------
    //                                         Denominator(u,v)
    //
    //
    //   Let (N,M) the order of the derivatives we want : then since
    //   we have :
    //
    //         Numerator = f * Denominator
    //
    //   we derive :
    //
    //   (N,M)         1           (         (N M)                  (p q)            (N -p M-q) )
    //  f       =  ------------    (  Numerator   -  SUM SUM  a   * f    * Denominator          )
    //                       (0,0) (                 p<N q<M   p q                              )
    //             Denominator
    //
    //   with :
    //
    //              ( N )  ( M )
    //    a      =  (   )  (   )
    //     p q      ( p )  ( q )
    //
    //
    //   homogeneousDerivatives is an array where derivatives are stored in the following form
    //   Numerator is assumee to have 3 functions that is a vector of dimension
    //   3
    //
    //             (0,0)           (0,0)                       (0, DegV)           (0, DegV)
    //     Numerator     Denominator      ...         Numerator          Denominator
    //
    //             (1,0)           (1,0)                       (1, DegV)           (1, DegV)
    //     Numerator     Denominator      ...         Numerator          Denominator
    //
    //         ...........................................................
    //
    //
    //            (DegU,0)        (DegU,0)                  (DegU, DegV)           (DegU, DegV)
    //     Numerator     Denominator      ...         Numerator          Denominator
    //
    //
    int vOrder;
    int vLowerOrder;
    int lowerOrderIndex;
    int weightIndex;
    int uOrderLimit;
    int vOrderLimit;
    int vectorIndex;
    int weightStoreIndex;

    int vOrderCount = vDerivativeOrder + 1;
    int uOrderCount = uDerivativeOrder + 1;
    int uOrder;
    int vectorStride = (vOrderCount << 1) + vOrderCount;
    int homogeneousStride = (vDegree + 1) << 2;

    // Local arrays: in the stack for the usual orders, up to the third one in both directions
    const size_t numberOfDerivatives = static_cast<size_t>(uOrderCount * vOrderCount);
    const size_t numberOfCoordinates = all ? 0 : 3 * numberOfDerivatives;
    double stackDerivatives[48];
    RangedArray<double> storedDerivativesStorage = numberOfCoordinates <= 48
        ? RangedArray<double>(stackDerivatives, numberOfCoordinates)
        : RangedArray<double>(numberOfCoordinates);
    double* const storedDerivatives = storedDerivativesStorage.getData();
    double* resultArray = all ? &rationalDerivatives : storedDerivatives;
    double stackWeights[16];
    RangedArray<double> storedWeightsStorage = numberOfDerivatives <= 16
        ? RangedArray<double>(stackWeights, numberOfDerivatives)
        : RangedArray<double>(numberOfDerivatives);
    double* const storedWeights = storedWeightsStorage.getData();
    double* homogeneousArray = &homogeneousDerivatives;
    double factor;

    double denominator = 1.0e0 / homogeneousArray[3];
    int vectorRowStart = 0;
    int homogeneousRowStart = 0;
    if (uDegree < uDerivativeOrder) {
        uOrderLimit = uDegree;
    } else {
        uOrderLimit = uDerivativeOrder;
    }
    if (vDegree < vDerivativeOrder) {
        vOrderLimit = vDegree;
    } else {
        vOrderLimit = vDerivativeOrder;
    }
    int uAvailableCount = uOrderLimit + 1;
    int vAvailableCount = vOrderLimit + 1;
    int weightRowStart = -vOrderCount;

    for (uOrder = 0; uOrder < uAvailableCount; uOrder++) {
        weightRowStart += vOrderCount;
        vectorIndex = vectorRowStart;
        int homogeneousIndex = homogeneousRowStart;
        weightStoreIndex = weightRowStart;

        for (vOrder = 0; vOrder < vAvailableCount; vOrder++) {
            resultArray[vectorIndex++] = homogeneousArray[homogeneousIndex++];
            resultArray[vectorIndex++] = homogeneousArray[homogeneousIndex++];
            resultArray[vectorIndex++] = homogeneousArray[homogeneousIndex++];
            storedWeights[weightStoreIndex++] = homogeneousArray[homogeneousIndex++];
        }

        for (vOrder = vAvailableCount; vOrder < vOrderCount; vOrder++) {
            resultArray[vectorIndex++] = 0.;
            resultArray[vectorIndex++] = 0.;
            resultArray[vectorIndex++] = 0.;
            storedWeights[weightStoreIndex++] = 0.;
        }
        homogeneousRowStart += homogeneousStride;
        vectorRowStart += vectorStride;
    }
    vectorIndex = uAvailableCount * vectorStride;
    weightStoreIndex = uAvailableCount * vOrderCount;

    for (uOrder = uAvailableCount; uOrder < uOrderCount; uOrder++) {
        for (vOrder = 0; vOrder < vOrderCount; vOrder++) {
            resultArray[vectorIndex++] = 0.0e0;
            resultArray[vectorIndex++] = 0.0e0;
            resultArray[vectorIndex++] = 0.0e0;
            storedWeights[weightStoreIndex++] = 0.0e0;
        }
    }

    // ---------------  Calculation ----------------

    weightRowStart = -vOrderCount;
    int resultRowStart = -vectorStride;

    for (uOrder = 0; uOrder <= uDerivativeOrder; uOrder++) {
        weightRowStart += vOrderCount;
        resultRowStart += vectorStride;
        int resultIndex = resultRowStart - 3;
        int weightEnd = weightRowStart;

        for (vOrder = 0; vOrder <= vDerivativeOrder; vOrder++) {
            weightEnd++;
            int lowerWeightOffset = -vOrderCount;
            int lowerResultOffset = -vectorStride;
            resultIndex += 3;

            for (int uLowerOrder = 0; uLowerOrder < uOrder; uLowerOrder++) {
                lowerWeightOffset += vOrderCount;
                lowerResultOffset += vectorStride;
                lowerOrderIndex = lowerResultOffset;
                weightIndex = weightEnd - lowerWeightOffset;
                double uBinomial = PolynomialAlgorithms::getBinomialCoefficient(uOrder, uLowerOrder);

                for (vLowerOrder = 0; vLowerOrder <= vOrder; vLowerOrder++) {
                    weightIndex--;
                    factor = uBinomial * PolynomialAlgorithms::getBinomialCoefficient(vOrder, vLowerOrder) *
                        storedWeights[weightIndex];
                    resultArray[resultIndex] -= factor * resultArray[lowerOrderIndex];
                    lowerOrderIndex++;
                    resultIndex++;
                    resultArray[resultIndex] -= factor * resultArray[lowerOrderIndex];
                    lowerOrderIndex++;
                    resultIndex++;
                    resultArray[resultIndex] -= factor * resultArray[lowerOrderIndex];
                    lowerOrderIndex++;
                    resultIndex -= 2;
                }
            }
            lowerOrderIndex = resultRowStart;
            weightIndex = vOrder + 1;
            double uBinomial = PolynomialAlgorithms::getBinomialCoefficient(uOrder, uOrder);

            for (vLowerOrder = 0; vLowerOrder < vOrder; vLowerOrder++) {
                weightIndex--;
                factor = uBinomial * PolynomialAlgorithms::getBinomialCoefficient(vOrder, vLowerOrder) *
                    storedWeights[weightIndex];
                resultArray[resultIndex] -= factor * resultArray[lowerOrderIndex];
                lowerOrderIndex++;
                resultIndex++;
                resultArray[resultIndex] -= factor * resultArray[lowerOrderIndex];
                lowerOrderIndex++;
                resultIndex++;
                resultArray[resultIndex] -= factor * resultArray[lowerOrderIndex];
                lowerOrderIndex++;
                resultIndex -= 2;
            }
            resultArray[resultIndex] *= denominator;
            resultIndex++;
            resultArray[resultIndex] *= denominator;
            resultIndex++;
            resultArray[resultIndex] *= denominator;
            resultIndex -= 2;
        }
    }
    if (!all) {
        resultArray = &rationalDerivatives;
        lowerOrderIndex = uDerivativeOrder * vOrderCount + vDerivativeOrder;
        lowerOrderIndex = (lowerOrderIndex << 1) + lowerOrderIndex;
        resultArray[0] = storedDerivatives[lowerOrderIndex];
        lowerOrderIndex++;
        resultArray[1] = storedDerivatives[lowerOrderIndex];
        lowerOrderIndex++;
        resultArray[2] = storedDerivatives[lowerOrderIndex];
    }
}

namespace {
/** Form of the local poles prepared by prepareEvaluation. */
enum class SurfaceValue {
    Cartesian, // point; constant weights are dropped
    Homogeneous, // weighted point and weight, always rational when weights exist
    Affine // weighted projection onto a direction and weight
};

/** The poles that have influence in a span of the surface. In a periodic surface they can straddle the last and first ones. */
class ActivePoles {
private:
    const RangedArray2D<Vector3Dd>& poles;
    const int firstRow;
    const int firstColumn;
    const int uDegree;
    const int vDegree;

public:
    ActivePoles(const RangedArray2D<Vector3Dd>& poles, int firstRow, int firstColumn, int uDegree, int vDegree)
        : poles(poles), firstRow(firstRow), firstColumn(firstColumn), uDegree(uDegree), vDegree(vDegree)
    {}

    /** Calls visit(uPoleIndex, vPoleIndex, row, column, count) for each group of poles that are contiguous in a row. */
    template <class Visitor>
    void visitRows(const Visitor& visit) const
    {
        int column = firstColumn;
        for (int vPoleIndex = 0; vPoleIndex <= vDegree;) {
            const int count = java::Math::min(vDegree + 1 - vPoleIndex, poles.getNumberOfColumns() - column);
            int row = firstRow;
            for (int uPoleIndex = 0; uPoleIndex <= uDegree; ++uPoleIndex) {
                visit(uPoleIndex, vPoleIndex, row, column, count);
                if (++row == poles.getNumberOfRows()) {
                    row = 0;
                }
            }
            vPoleIndex += count;
            column = 0;
        }
    }

    /** Copies the poles to the evaluation buffer, multiplied by their scaled weights if Rational. */
    template <SurfaceValue Mode, bool Rational>
    void copyTo(BSplineSurfaceDataContainer& evaluationData, const RangedArray2D<double>* weights, const bool isUFirst,
        const Vector3Dd* origin, const Vector3Dd* direction) const
    {
        constexpr int dimension = (Mode == SurfaceValue::Affine ? 1 : 3) + int(Rational);
        const int uStride = isUFirst ? dimension * (vDegree + 1) : dimension;
        const int vStride = isUFirst ? dimension : dimension * (uDegree + 1);
        visitRows([&](int uPoleIndex, int vPoleIndex, int row, int column, int count) {
            const Vector3Dd* rowPoles = &poles.at(row, column);
            const double* rowWeights = Rational ? &weights->at(row, column) : nullptr;
            for (int offset = 0; offset < count; ++offset) {
                double* target = evaluationData.changePoles() + uPoleIndex * uStride + (vPoleIndex + offset) * vStride;
                double weight = 1.0;
                if (Rational) {
                    weight = std::scalbn(rowWeights[offset], -evaluationData.getWeightExponent());
                    target[dimension - 1] = weight;
                }
                if (Mode == SurfaceValue::Affine) {
                    target[0] = rowPoles[offset].subtract((*origin)).dotProduct(*direction) * weight;
                } else {
                    target[0] = rowPoles[offset].x() * weight;
                    target[1] = rowPoles[offset].y() * weight;
                    target[2] = rowPoles[offset].z() * weight;
                }
            }
        });
    }
};

// Fill the local knots and the local poles in the order of the smaller degree first.
// Rational poles are multiplied by weights scaled by 2^-weightExponent.
// Returns true when U is the first evaluated direction.
template <SurfaceValue Mode = SurfaceValue::Cartesian>
bool
prepareEvaluation(const double uParameter, const double vParameter, const int uIndex, const int vIndex,
    const int uDegree, const int vDegree, const bool uRational, const bool vRational, const bool uPeriodic,
    const bool vPeriodic, const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights,
    const RangedArray<double>& uKnots, const RangedArray<double>& vKnots, const RangedArray<int>* uMultiplicities,
    const RangedArray<int>* vMultiplicities,
    double& firstParameter, // first  parameter to use
    double& secondParameter, // second parameter to use
    int& firstDegree, // first degree
    int& secondDegree, // second degree
    bool& rational, BSplineSurfaceDataContainer& evaluationData, const Vector3Dd* origin = nullptr,
    const Vector3Dd* direction = nullptr)
{
    const bool isUFirst = uDegree <= vDegree;
    firstDegree = isUFirst ? uDegree : vDegree;
    secondDegree = isUFirst ? vDegree : uDegree;

    // Locate the active poles in surface order. Only the evaluation buffers change order.
    int uSpan = uIndex;
    int vSpan = vIndex;
    locateSpan(
        uDegree, uKnots, uMultiplicities, uPeriodic, uParameter, uSpan, isUFirst ? firstParameter : secondParameter);
    locateSpan(
        vDegree, vKnots, vMultiplicities, vPeriodic, vParameter, vSpan, isUFirst ? secondParameter : firstParameter);
    BSplineKnotAlgorithms::buildKnots(uDegree, uSpan, uPeriodic, uKnots, uMultiplicities,
        isUFirst ? *evaluationData.changeFirstKnots() : *evaluationData.changeSecondKnots());
    BSplineKnotAlgorithms::buildKnots(vDegree, vSpan, vPeriodic, vKnots, vMultiplicities,
        isUFirst ? *evaluationData.changeSecondKnots() : *evaluationData.changeFirstKnots());

    const int uOffset = uMultiplicities == nullptr
        ? uSpan - uKnots.getLower() - uDegree
        : BSplineKnotAlgorithms::getPoleIndex(uDegree, uSpan, uPeriodic, *uMultiplicities);
    const int vOffset = vMultiplicities == nullptr
        ? vSpan - vKnots.getLower() - vDegree
        : BSplineKnotAlgorithms::getPoleIndex(vDegree, vSpan, vPeriodic, *vMultiplicities);
    // A periodic span can straddle the last and first poles.
    const int firstRow = uOffset < 0 ? poles.getNumberOfRows() - 1 : uOffset;
    const int firstColumn = vOffset < 0 ? poles.getNumberOfColumns() - 1 : vOffset;
    const ActivePoles activePoles = {poles, firstRow, firstColumn, uDegree, vDegree};

    evaluationData.setWeightExponent(0);
    rational = false;
    if (Mode == SurfaceValue::Homogeneous ? weights != nullptr : uRational || vRational) {
        const double firstWeight = weights->at(firstRow, firstColumn);
        double minimumWeight = firstWeight;
        double maximumWeight = firstWeight;
        activePoles.visitRows([&](int, int, int row, int column, int count) {
            const double* rowWeights = &weights->at(row, column);
            for (int offset = 0; offset < count; ++offset) {
                if (rowWeights[offset] < minimumWeight) {
                    minimumWeight = rowWeights[offset];
                }
                if (rowWeights[offset] > maximumWeight) {
                    maximumWeight = rowWeights[offset];
                }
            }
        });
        // Surface weights are positive. Constant weights cancel in the Cartesian result.
        rational = Mode == SurfaceValue::Homogeneous || minimumWeight != maximumWeight;
        if (rational) {
            evaluationData.setWeightExponent(BSplineBasisRecurrence::weightScaleExponent(minimumWeight, maximumWeight));
        }
    }

    if (rational) {
        activePoles.copyTo<Mode, true>(evaluationData, weights, isUFirst, origin, direction);
    } else {
        activePoles.copyTo<Mode, false>(evaluationData, weights, isUFirst, origin, direction);
    }
    return isUFirst;
}

void
evaluatePrepared(const double uParameter, const double vParameter, const int uDegree, const int vDegree,
    const int dimension, BSplineSurfaceDataContainer& data)
{
    BSplineCurveAlgorithms::evaluate(
        uParameter, uDegree, *data.changeFirstKnots(), dimension * (vDegree + 1), *data.changePoles());
    BSplineCurveAlgorithms::evaluate(vParameter, vDegree, *data.changeSecondKnots(), dimension, *data.changePoles());
}
} // namespace

double
BSplineSurfaceAlgorithms::evaluateAffine(const double uParameter, const double vParameter,
    const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights, const RangedArray<double>& uKnots,
    const RangedArray<double>& vKnots, const int uDegree, const int vDegree, const Vector3Dd& origin,
    const Vector3Dd& direction)
{
    BSplineSurfaceDataContainer data;
    double firstParameter;
    double secondParameter;
    int firstDegree;
    int secondDegree;
    bool isRational;
    prepareEvaluation<SurfaceValue::Affine>(uParameter, vParameter, uKnots.getLower(), vKnots.getLower(), uDegree,
        vDegree, weights != nullptr, false, false, false, poles, weights, uKnots, vKnots, nullptr, nullptr,
        firstParameter, secondParameter, firstDegree, secondDegree, isRational, data, &origin, &direction);
    evaluatePrepared(firstParameter, secondParameter, firstDegree, secondDegree, isRational ? 2 : 1, data);
    return isRational ? data.getPoles()[0] / data.getPoles()[1] : data.getPoles()[0];
}

namespace {
// Restore the input scale of the three numerator coordinates and the denominator.
void
restoreWeightScale(double* values, const int exponent)
{
    if (exponent == 0) {
        return;
    }
    for (int coordinate = 0; coordinate < 4; ++coordinate) {
        values[coordinate] = std::scalbn(values[coordinate], exponent);
    }
}

template <SurfaceValue Mode>
double
evaluateSurfacePoint(const double uParameter, const double vParameter, const int uIndex, const int vIndex,
    const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights, const RangedArray<double>& uKnots,
    const RangedArray<double>& vKnots, const RangedArray<int>* uMultiplicities, const RangedArray<int>* vMultiplicities,
    const int uDegree, const int vDegree, const bool uRational, const bool vRational, const bool uPeriodic,
    const bool vPeriodic, Vector3Dd& point)
{
    bool isRational;
    double firstParameter;
    double secondParameter;
    int firstDegree;
    int secondDegree;

    BSplineSurfaceDataContainer data;
    prepareEvaluation<Mode>(uParameter, vParameter, uIndex, vIndex, uDegree, vDegree, uRational, vRational, uPeriodic,
        vPeriodic, poles, weights, uKnots, vKnots, uMultiplicities, vMultiplicities, firstParameter, secondParameter,
        firstDegree, secondDegree, isRational, data);
    const int dimension = isRational ? 4 : 3;
    evaluatePrepared(firstParameter, secondParameter, firstDegree, secondDegree, dimension, data);
    if (Mode == SurfaceValue::Cartesian) {
        const double weight = isRational ? data.getPoles()[3] : 1.0;
        point = Vector3Dd(data.getPoles()[0] / weight, data.getPoles()[1] / weight, data.getPoles()[2] / weight);
        return 1.0;
    } else {
        restoreWeightScale(data.changePoles(), data.getWeightExponent());
        point = Vector3Dd(data.getPoles()[0], data.getPoles()[1], data.getPoles()[2]);
        return isRational ? data.getPoles()[3] : 1.0;
    }
}
} // namespace

void
BSplineSurfaceAlgorithms::computePoint(const double uParameter, const double vParameter, const int uIndex,
    const int vIndex, const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights,
    const RangedArray<double>& uKnots, const RangedArray<double>& vKnots, const RangedArray<int>* uMultiplicities,
    const RangedArray<int>* vMultiplicities, const int uDegree, const int vDegree, const bool uRational,
    const bool vRational, const bool uPeriodic, const bool vPeriodic, Vector3Dd& point)
{
    evaluateSurfacePoint<SurfaceValue::Cartesian>(uParameter, vParameter, uIndex, vIndex, poles, weights, uKnots,
        vKnots, uMultiplicities, vMultiplicities, uDegree, vDegree, uRational, vRational, uPeriodic, vPeriodic, point);
}

void
BSplineSurfaceAlgorithms::computeUpToFirstDerivative(const double uParameter, const double vParameter, const int uIndex,
    const int vIndex, const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights,
    const RangedArray<double>& uKnots, const RangedArray<double>& vKnots, const RangedArray<int>* uMultiplicities,
    const RangedArray<int>* vMultiplicities, const int uDegree, const int vDegree, const bool uRational,
    const bool vRational, const bool uPeriodic, const bool vPeriodic, Vector3Dd& point, Vector3Dd& firstDerivativeU,
    Vector3Dd& firstDerivativeV)
{
    bool rational;
    int dimension;
    int coordinatesPerRow;
    double firstParameter;
    double secondParameter;
    int firstDegree;
    int secondDegree;
    double* pointCoordinates = nullptr;
    double* firstDerivativeUCoordinates = nullptr;
    double* firstDerivativeVCoordinates = nullptr;
    BSplineSurfaceDataContainer evaluationData;
    if (prepareEvaluation(uParameter, vParameter, uIndex, vIndex, uDegree, vDegree, uRational, vRational, uPeriodic,
            vPeriodic, poles, weights, uKnots, vKnots, uMultiplicities, vMultiplicities, firstParameter,
            secondParameter, firstDegree, secondDegree, rational, evaluationData)) {
        if (rational) {
            dimension = 4;
            coordinatesPerRow = (secondDegree + 1) << 2;
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(firstParameter, firstDegree, 1,
                *evaluationData.changeFirstKnots(), coordinatesPerRow, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 1,
                *evaluationData.changeSecondKnots(), dimension, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluate(secondParameter, secondDegree, *evaluationData.changeSecondKnots(),
                dimension, *(evaluationData.changePoles() + coordinatesPerRow));
            BSplineSurfaceAlgorithms::computeRationalDerivative(
                firstDegree, secondDegree, 1, 1, *evaluationData.changePoles(), *evaluationData.changeDerivatives());
            pointCoordinates = evaluationData.changeDerivatives();
            firstDerivativeUCoordinates = pointCoordinates + 6;
            firstDerivativeVCoordinates = pointCoordinates + 3;
        } else {
            dimension = 3;
            coordinatesPerRow = secondDegree + 1;
            coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(firstParameter, firstDegree, 1,
                *evaluationData.changeFirstKnots(), coordinatesPerRow, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 1,
                *evaluationData.changeSecondKnots(), dimension, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluate(secondParameter, secondDegree, *evaluationData.changeSecondKnots(),
                dimension, *(evaluationData.changePoles() + coordinatesPerRow));
            pointCoordinates = evaluationData.changePoles();
            firstDerivativeUCoordinates = pointCoordinates + coordinatesPerRow;
            firstDerivativeVCoordinates = pointCoordinates + 3;
        }
    } else {
        if (rational) {
            dimension = 4;
            coordinatesPerRow = (secondDegree + 1) << 2;
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(firstParameter, firstDegree, 1,
                *evaluationData.changeFirstKnots(), coordinatesPerRow, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 1,
                *evaluationData.changeSecondKnots(), dimension, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluate(secondParameter, secondDegree, *evaluationData.changeSecondKnots(),
                dimension, *(evaluationData.changePoles() + coordinatesPerRow));
            BSplineSurfaceAlgorithms::computeRationalDerivative(
                firstDegree, secondDegree, 1, 1, *evaluationData.changePoles(), *evaluationData.changeDerivatives());
            pointCoordinates = evaluationData.changeDerivatives();
            firstDerivativeUCoordinates = pointCoordinates + 3;
            firstDerivativeVCoordinates = pointCoordinates + 6;
        } else {
            dimension = 3;
            coordinatesPerRow = secondDegree + 1;
            coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(firstParameter, firstDegree, 1,
                *evaluationData.changeFirstKnots(), coordinatesPerRow, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 1,
                *evaluationData.changeSecondKnots(), dimension, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluate(secondParameter, secondDegree, *evaluationData.changeSecondKnots(),
                dimension, *(evaluationData.changePoles() + coordinatesPerRow));
            pointCoordinates = evaluationData.changePoles();
            firstDerivativeUCoordinates = pointCoordinates + 3;
            firstDerivativeVCoordinates = pointCoordinates + coordinatesPerRow;
        }
    }

    point = point.withX(pointCoordinates[0]);
    firstDerivativeU = firstDerivativeU.withX(firstDerivativeUCoordinates[0]);
    firstDerivativeV = firstDerivativeV.withX(firstDerivativeVCoordinates[0]);

    point = point.withY(pointCoordinates[1]);
    firstDerivativeU = firstDerivativeU.withY(firstDerivativeUCoordinates[1]);
    firstDerivativeV = firstDerivativeV.withY(firstDerivativeVCoordinates[1]);

    point = point.withZ(pointCoordinates[2]);
    firstDerivativeU = firstDerivativeU.withZ(firstDerivativeUCoordinates[2]);
    firstDerivativeV = firstDerivativeV.withZ(firstDerivativeVCoordinates[2]);
}

void
BSplineSurfaceAlgorithms::computeUpToSecondDerivative(const double uParameter, const double vParameter,
    const int uIndex, const int vIndex, const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights,
    const RangedArray<double>& uKnots, const RangedArray<double>& vKnots, const RangedArray<int>* uMultiplicities,
    const RangedArray<int>* vMultiplicities, const int uDegree, const int vDegree, const bool uRational,
    const bool vRational, const bool uPeriodic, const bool vPeriodic, Vector3Dd& point, Vector3Dd& firstDerivativeU,
    Vector3Dd& firstDerivativeV, Vector3Dd& secondDerivativeU, Vector3Dd& secondDerivativeV,
    Vector3Dd& mixedDerivativeUV)
{
    bool rational;
    int dimension;
    int coordinatesPerRow;
    double firstParameter;
    double secondParameter;
    int firstDegree;
    int secondDegree;
    double* pointCoordinates = nullptr;
    const double* firstDerivativeUCoordinates = nullptr;
    const double* firstDerivativeVCoordinates = nullptr;
    const double* secondDerivativeUCoordinates = nullptr;
    const double* secondDerivativeVCoordinates = nullptr;
    const double* mixedDerivativeUVCoordinates = nullptr;
    BSplineSurfaceDataContainer evaluationData;
    if (prepareEvaluation(uParameter, vParameter, uIndex, vIndex, uDegree, vDegree, uRational, vRational, uPeriodic,
            vPeriodic, poles, weights, uKnots, vKnots, uMultiplicities, vMultiplicities, firstParameter,
            secondParameter, firstDegree, secondDegree, rational, evaluationData)) {
        if (rational) {
            dimension = 4;
            coordinatesPerRow = (secondDegree + 1) << 2;
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(firstParameter, firstDegree, 2,
                *evaluationData.changeFirstKnots(), coordinatesPerRow, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 2,
                *evaluationData.changeSecondKnots(), dimension, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 1,
                *evaluationData.changeSecondKnots(), dimension, *(evaluationData.changePoles() + coordinatesPerRow));
            if (firstDegree > 1) {
                BSplineCurveAlgorithms::evaluate(secondParameter, secondDegree, *evaluationData.changeSecondKnots(),
                    dimension, *(evaluationData.changePoles() + (coordinatesPerRow << 1)));
            }
            BSplineSurfaceAlgorithms::computeRationalDerivative(
                firstDegree, secondDegree, 2, 2, *evaluationData.changePoles(), *evaluationData.changeDerivatives());
            pointCoordinates = evaluationData.changeDerivatives();
            firstDerivativeUCoordinates = pointCoordinates + 9;
            firstDerivativeVCoordinates = pointCoordinates + 3;
            secondDerivativeUCoordinates = pointCoordinates + 18;
            secondDerivativeVCoordinates = pointCoordinates + 6;
            mixedDerivativeUVCoordinates = pointCoordinates + 12;
        } else {
            dimension = 3;
            coordinatesPerRow = secondDegree + 1;
            coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(firstParameter, firstDegree, 2,
                *evaluationData.changeFirstKnots(), coordinatesPerRow, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 2,
                *evaluationData.changeSecondKnots(), dimension, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 1,
                *evaluationData.changeSecondKnots(), dimension, *(evaluationData.changePoles() + coordinatesPerRow));
            if (firstDegree > 1) {
                BSplineCurveAlgorithms::evaluate(secondParameter, secondDegree, *evaluationData.changeSecondKnots(),
                    dimension, *(evaluationData.changePoles() + (coordinatesPerRow << 1)));
            }
            pointCoordinates = evaluationData.changePoles();
            firstDerivativeUCoordinates = pointCoordinates + coordinatesPerRow;
            firstDerivativeVCoordinates = pointCoordinates + 3;
            if (uDegree <= 1) {
                secondDerivativeUCoordinates = ZERO_COORDINATES;
            } else {
                secondDerivativeUCoordinates = pointCoordinates + (coordinatesPerRow << 1);
            }
            if (vDegree <= 1) {
                secondDerivativeVCoordinates = ZERO_COORDINATES;
            } else {
                secondDerivativeVCoordinates = pointCoordinates + 6;
            }
            mixedDerivativeUVCoordinates = pointCoordinates + (secondDegree << 1) + secondDegree + 6;
        }
    } else {
        if (rational) {
            dimension = 4;
            coordinatesPerRow = (secondDegree + 1) << 2;
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(firstParameter, firstDegree, 2,
                *evaluationData.changeFirstKnots(), coordinatesPerRow, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 2,
                *evaluationData.changeSecondKnots(), dimension, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 1,
                *evaluationData.changeSecondKnots(), dimension, *(evaluationData.changePoles() + coordinatesPerRow));
            if (firstDegree > 1) {
                BSplineCurveAlgorithms::evaluate(secondParameter, secondDegree, *evaluationData.changeSecondKnots(),
                    dimension, *(evaluationData.changePoles() + (coordinatesPerRow << 1)));
            }
            BSplineSurfaceAlgorithms::computeRationalDerivative(
                firstDegree, secondDegree, 2, 2, *evaluationData.changePoles(), *evaluationData.changeDerivatives());
            pointCoordinates = evaluationData.changeDerivatives();
            firstDerivativeUCoordinates = pointCoordinates + 3;
            firstDerivativeVCoordinates = pointCoordinates + 9;
            secondDerivativeUCoordinates = pointCoordinates + 6;
            secondDerivativeVCoordinates = pointCoordinates + 18;
            mixedDerivativeUVCoordinates = pointCoordinates + 12;
        } else {
            dimension = 3;
            coordinatesPerRow = secondDegree + 1;
            coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(firstParameter, firstDegree, 2,
                *evaluationData.changeFirstKnots(), coordinatesPerRow, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 2,
                *evaluationData.changeSecondKnots(), dimension, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 1,
                *evaluationData.changeSecondKnots(), dimension, *(evaluationData.changePoles() + coordinatesPerRow));
            if (firstDegree > 1) {
                BSplineCurveAlgorithms::evaluate(secondParameter, secondDegree, *evaluationData.changeSecondKnots(),
                    dimension, *(evaluationData.changePoles() + (coordinatesPerRow << 1)));
            }
            pointCoordinates = evaluationData.changePoles();
            firstDerivativeUCoordinates = pointCoordinates + 3;
            firstDerivativeVCoordinates = pointCoordinates + coordinatesPerRow;
            if (uDegree <= 1) {
                secondDerivativeUCoordinates = ZERO_COORDINATES;
            } else {
                secondDerivativeUCoordinates = pointCoordinates + 6;
            }
            if (vDegree <= 1) {
                secondDerivativeVCoordinates = ZERO_COORDINATES;
            } else {
                secondDerivativeVCoordinates = pointCoordinates + (coordinatesPerRow << 1);
            }
            mixedDerivativeUVCoordinates = pointCoordinates + (secondDegree << 1) + secondDegree + 6;
        }
    }

    point = point.withX(pointCoordinates[0]);
    firstDerivativeU = firstDerivativeU.withX(firstDerivativeUCoordinates[0]);
    firstDerivativeV = firstDerivativeV.withX(firstDerivativeVCoordinates[0]);
    secondDerivativeU = secondDerivativeU.withX(secondDerivativeUCoordinates[0]);
    secondDerivativeV = secondDerivativeV.withX(secondDerivativeVCoordinates[0]);
    mixedDerivativeUV = mixedDerivativeUV.withX(mixedDerivativeUVCoordinates[0]);

    point = point.withY(pointCoordinates[1]);
    firstDerivativeU = firstDerivativeU.withY(firstDerivativeUCoordinates[1]);
    firstDerivativeV = firstDerivativeV.withY(firstDerivativeVCoordinates[1]);
    secondDerivativeU = secondDerivativeU.withY(secondDerivativeUCoordinates[1]);
    secondDerivativeV = secondDerivativeV.withY(secondDerivativeVCoordinates[1]);
    mixedDerivativeUV = mixedDerivativeUV.withY(mixedDerivativeUVCoordinates[1]);

    point = point.withZ(pointCoordinates[2]);
    firstDerivativeU = firstDerivativeU.withZ(firstDerivativeUCoordinates[2]);
    firstDerivativeV = firstDerivativeV.withZ(firstDerivativeVCoordinates[2]);
    secondDerivativeU = secondDerivativeU.withZ(secondDerivativeUCoordinates[2]);
    secondDerivativeV = secondDerivativeV.withZ(secondDerivativeVCoordinates[2]);
    mixedDerivativeUV = mixedDerivativeUV.withZ(mixedDerivativeUVCoordinates[2]);
}

void
BSplineSurfaceAlgorithms::computeUpToThirdDerivative(const double uParameter, const double vParameter, const int uIndex,
    const int vIndex, const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights,
    const RangedArray<double>& uKnots, const RangedArray<double>& vKnots, const RangedArray<int>* uMultiplicities,
    const RangedArray<int>* vMultiplicities, const int uDegree, const int vDegree, const bool uRational,
    const bool vRational, const bool uPeriodic, const bool vPeriodic, Vector3Dd& point, Vector3Dd& firstDerivativeU,
    Vector3Dd& firstDerivativeV, Vector3Dd& secondDerivativeU, Vector3Dd& secondDerivativeV,
    Vector3Dd& mixedDerivativeUV, Vector3Dd& thirdDerivativeU, Vector3Dd& thirdDerivativeV,
    Vector3Dd& thirdDerivativeUUV, Vector3Dd& thirdDerivativeUVV)
{
    bool rational;
    int dimension;
    int coordinatesPerRow;
    double firstParameter;
    double secondParameter;
    int firstDegree;
    int secondDegree;
    double* pointCoordinates = nullptr;
    const double* firstDerivativeUCoordinates = nullptr;
    const double* firstDerivativeVCoordinates = nullptr;
    const double* secondDerivativeUCoordinates = nullptr;
    const double* secondDerivativeVCoordinates = nullptr;
    const double* mixedDerivativeUVCoordinates = nullptr;
    const double* thirdDerivativeUCoordinates = nullptr;
    const double* thirdDerivativeVCoordinates = nullptr;
    const double* thirdDerivativeUUVCoordinates = nullptr;
    const double* thirdDerivativeUVVCoordinates = nullptr;
    BSplineSurfaceDataContainer evaluationData;
    if (prepareEvaluation(uParameter, vParameter, uIndex, vIndex, uDegree, vDegree, uRational, vRational, uPeriodic,
            vPeriodic, poles, weights, uKnots, vKnots, uMultiplicities, vMultiplicities, firstParameter,
            secondParameter, firstDegree, secondDegree, rational, evaluationData)) {
        if (rational) {
            dimension = 4;
            coordinatesPerRow = (secondDegree + 1) << 2;
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(firstParameter, firstDegree, 3,
                *evaluationData.changeFirstKnots(), coordinatesPerRow, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 3,
                *evaluationData.changeSecondKnots(), dimension, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 2,
                *evaluationData.changeSecondKnots(), dimension, *(evaluationData.changePoles() + coordinatesPerRow));
            if (firstDegree > 1) {
                BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 1,
                    *evaluationData.changeSecondKnots(), dimension,
                    *(evaluationData.changePoles() + (coordinatesPerRow << 1)));
            }
            if (firstDegree > 2) {
                BSplineCurveAlgorithms::evaluate(secondParameter, secondDegree, *evaluationData.changeSecondKnots(),
                    dimension, *(evaluationData.changePoles() + (coordinatesPerRow << 1) + coordinatesPerRow));
            }
            BSplineSurfaceAlgorithms::computeRationalDerivative(
                firstDegree, secondDegree, 3, 3, *evaluationData.changePoles(), *evaluationData.changeDerivatives());
            pointCoordinates = evaluationData.changeDerivatives();
            firstDerivativeUCoordinates = pointCoordinates + 12;
            firstDerivativeVCoordinates = pointCoordinates + 3;
            secondDerivativeUCoordinates = pointCoordinates + 24;
            secondDerivativeVCoordinates = pointCoordinates + 6;
            mixedDerivativeUVCoordinates = pointCoordinates + 15;
            thirdDerivativeUCoordinates = pointCoordinates + 36;
            thirdDerivativeVCoordinates = pointCoordinates + 9;
            thirdDerivativeUUVCoordinates = pointCoordinates + 27;
            thirdDerivativeUVVCoordinates = pointCoordinates + 18;
        } else {
            dimension = 3;
            coordinatesPerRow = (secondDegree + 1);
            coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(firstParameter, firstDegree, 3,
                *evaluationData.changeFirstKnots(), coordinatesPerRow, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 3,
                *evaluationData.changeSecondKnots(), dimension, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 2,
                *evaluationData.changeSecondKnots(), dimension, *(evaluationData.changePoles() + coordinatesPerRow));
            if (firstDegree > 1) {
                BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 1,
                    *evaluationData.changeSecondKnots(), dimension,
                    *(evaluationData.changePoles() + (coordinatesPerRow << 1)));
            }
            if (firstDegree > 2) {
                BSplineCurveAlgorithms::evaluate(secondParameter, secondDegree, *evaluationData.changeSecondKnots(),
                    dimension, *(evaluationData.changePoles() + (coordinatesPerRow << 1) + coordinatesPerRow));
            }
            pointCoordinates = evaluationData.changePoles();
            firstDerivativeUCoordinates = pointCoordinates + coordinatesPerRow;
            firstDerivativeVCoordinates = pointCoordinates + 3;
            if (uDegree <= 1) {
                secondDerivativeUCoordinates = ZERO_COORDINATES;
                thirdDerivativeUUVCoordinates = ZERO_COORDINATES;
            } else {
                secondDerivativeUCoordinates = pointCoordinates + (coordinatesPerRow << 1);
                thirdDerivativeUUVCoordinates = pointCoordinates + (coordinatesPerRow << 1) + 3;
            }
            if (vDegree <= 1) {
                secondDerivativeVCoordinates = ZERO_COORDINATES;
                thirdDerivativeUVVCoordinates = ZERO_COORDINATES;
            } else {
                secondDerivativeVCoordinates = pointCoordinates + 6;
                thirdDerivativeUVVCoordinates = pointCoordinates + coordinatesPerRow + 6;
            }
            mixedDerivativeUVCoordinates = pointCoordinates + (secondDegree << 1) + secondDegree + 6;
            if (uDegree <= 2) {
                thirdDerivativeUCoordinates = ZERO_COORDINATES;
            } else {
                thirdDerivativeUCoordinates = pointCoordinates + (coordinatesPerRow << 1) + coordinatesPerRow;
            }
            if (vDegree <= 2) {
                thirdDerivativeVCoordinates = ZERO_COORDINATES;
            } else {
                thirdDerivativeVCoordinates = pointCoordinates + 9;
            }
        }
    } else {
        if (rational) {
            dimension = 4;
            coordinatesPerRow = (secondDegree + 1) << 2;
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(firstParameter, firstDegree, 3,
                *evaluationData.changeFirstKnots(), coordinatesPerRow, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 3,
                *evaluationData.changeSecondKnots(), dimension, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 2,
                *evaluationData.changeSecondKnots(), dimension, *(evaluationData.changePoles() + coordinatesPerRow));
            if (firstDegree > 1) {
                BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 1,
                    *evaluationData.changeSecondKnots(), dimension,
                    *(evaluationData.changePoles() + (coordinatesPerRow << 1)));
            }
            if (firstDegree > 2) {
                BSplineCurveAlgorithms::evaluate(secondParameter, secondDegree, *evaluationData.changeSecondKnots(),
                    dimension, *(evaluationData.changePoles() + (coordinatesPerRow << 1) + coordinatesPerRow));
            }
            BSplineSurfaceAlgorithms::computeRationalDerivative(
                firstDegree, secondDegree, 3, 3, *evaluationData.changePoles(), *evaluationData.changeDerivatives());
            pointCoordinates = evaluationData.changeDerivatives();
            firstDerivativeUCoordinates = pointCoordinates + 3;
            firstDerivativeVCoordinates = pointCoordinates + 12;
            secondDerivativeUCoordinates = pointCoordinates + 6;
            secondDerivativeVCoordinates = pointCoordinates + 24;
            mixedDerivativeUVCoordinates = pointCoordinates + 15;
            thirdDerivativeUCoordinates = pointCoordinates + 9;
            thirdDerivativeVCoordinates = pointCoordinates + 36;
            thirdDerivativeUUVCoordinates = pointCoordinates + 18;
            thirdDerivativeUVVCoordinates = pointCoordinates + 27;
        } else {
            dimension = 3;
            coordinatesPerRow = (secondDegree + 1);
            coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(firstParameter, firstDegree, 3,
                *evaluationData.changeFirstKnots(), coordinatesPerRow, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 3,
                *evaluationData.changeSecondKnots(), dimension, *evaluationData.changePoles());
            BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 2,
                *evaluationData.changeSecondKnots(), dimension, *(evaluationData.changePoles() + coordinatesPerRow));
            if (firstDegree > 1) {
                BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree, 1,
                    *evaluationData.changeSecondKnots(), dimension,
                    *(evaluationData.changePoles() + (coordinatesPerRow << 1)));
            }
            if (firstDegree > 2) {
                BSplineCurveAlgorithms::evaluate(secondParameter, secondDegree, *evaluationData.changeSecondKnots(),
                    dimension, *(evaluationData.changePoles() + (coordinatesPerRow << 1) + coordinatesPerRow));
            }
            pointCoordinates = evaluationData.changePoles();
            firstDerivativeUCoordinates = pointCoordinates + 3;
            firstDerivativeVCoordinates = pointCoordinates + coordinatesPerRow;
            if (uDegree <= 1) {
                secondDerivativeUCoordinates = ZERO_COORDINATES;
                thirdDerivativeUUVCoordinates = ZERO_COORDINATES;
            } else {
                secondDerivativeUCoordinates = pointCoordinates + 6;
                thirdDerivativeUUVCoordinates = pointCoordinates + coordinatesPerRow + 6;
            }
            if (vDegree <= 1) {
                secondDerivativeVCoordinates = ZERO_COORDINATES;
                thirdDerivativeUVVCoordinates = ZERO_COORDINATES;
            } else {
                secondDerivativeVCoordinates = pointCoordinates + (coordinatesPerRow << 1);
                thirdDerivativeUVVCoordinates = pointCoordinates + (coordinatesPerRow << 1) + 3;
            }
            mixedDerivativeUVCoordinates = pointCoordinates + (secondDegree << 1) + secondDegree + 6;
            if (uDegree <= 2) {
                thirdDerivativeUCoordinates = ZERO_COORDINATES;
            } else {
                thirdDerivativeUCoordinates = pointCoordinates + 9;
            }
            if (vDegree <= 2) {
                thirdDerivativeVCoordinates = ZERO_COORDINATES;
            } else {
                thirdDerivativeVCoordinates = pointCoordinates + (coordinatesPerRow << 1) + coordinatesPerRow;
            }
        }
    }

    point = point.withX(pointCoordinates[0]);
    firstDerivativeU = firstDerivativeU.withX(firstDerivativeUCoordinates[0]);
    firstDerivativeV = firstDerivativeV.withX(firstDerivativeVCoordinates[0]);
    secondDerivativeU = secondDerivativeU.withX(secondDerivativeUCoordinates[0]);
    secondDerivativeV = secondDerivativeV.withX(secondDerivativeVCoordinates[0]);
    mixedDerivativeUV = mixedDerivativeUV.withX(mixedDerivativeUVCoordinates[0]);
    thirdDerivativeU = thirdDerivativeU.withX(thirdDerivativeUCoordinates[0]);
    thirdDerivativeV = thirdDerivativeV.withX(thirdDerivativeVCoordinates[0]);
    thirdDerivativeUUV = thirdDerivativeUUV.withX(thirdDerivativeUUVCoordinates[0]);
    thirdDerivativeUVV = thirdDerivativeUVV.withX(thirdDerivativeUVVCoordinates[0]);

    point = point.withY(pointCoordinates[1]);
    firstDerivativeU = firstDerivativeU.withY(firstDerivativeUCoordinates[1]);
    firstDerivativeV = firstDerivativeV.withY(firstDerivativeVCoordinates[1]);
    secondDerivativeU = secondDerivativeU.withY(secondDerivativeUCoordinates[1]);
    secondDerivativeV = secondDerivativeV.withY(secondDerivativeVCoordinates[1]);
    mixedDerivativeUV = mixedDerivativeUV.withY(mixedDerivativeUVCoordinates[1]);
    thirdDerivativeU = thirdDerivativeU.withY(thirdDerivativeUCoordinates[1]);
    thirdDerivativeV = thirdDerivativeV.withY(thirdDerivativeVCoordinates[1]);
    thirdDerivativeUUV = thirdDerivativeUUV.withY(thirdDerivativeUUVCoordinates[1]);
    thirdDerivativeUVV = thirdDerivativeUVV.withY(thirdDerivativeUVVCoordinates[1]);

    point = point.withZ(pointCoordinates[2]);
    firstDerivativeU = firstDerivativeU.withZ(firstDerivativeUCoordinates[2]);
    firstDerivativeV = firstDerivativeV.withZ(firstDerivativeVCoordinates[2]);
    secondDerivativeU = secondDerivativeU.withZ(secondDerivativeUCoordinates[2]);
    secondDerivativeV = secondDerivativeV.withZ(secondDerivativeVCoordinates[2]);
    mixedDerivativeUV = mixedDerivativeUV.withZ(mixedDerivativeUVCoordinates[2]);
    thirdDerivativeU = thirdDerivativeU.withZ(thirdDerivativeUCoordinates[2]);
    thirdDerivativeV = thirdDerivativeV.withZ(thirdDerivativeVCoordinates[2]);
    thirdDerivativeUUV = thirdDerivativeUUV.withZ(thirdDerivativeUUVCoordinates[2]);
    thirdDerivativeUVV = thirdDerivativeUVV.withZ(thirdDerivativeUVVCoordinates[2]);
}

void
BSplineSurfaceAlgorithms::computeDerivative(const double uParameter, const double vParameter,
    const int uDerivativeOrder, const int vDerivativeOrder, const int uIndex, const int vIndex,
    const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights, const RangedArray<double>& uKnots,
    const RangedArray<double>& vKnots, const RangedArray<int>* uMultiplicities, const RangedArray<int>* vMultiplicities,
    const int uDegree, const int vDegree, const bool uRational, const bool vRational, const bool uPeriodic,
    const bool vPeriodic, Vector3Dd& derivative)
{
    bool rational;
    double firstParameter;
    double secondParameter;
    int firstDegree;
    int secondDegree;

    BSplineSurfaceDataContainer evaluationData;
    bool isUFirst = prepareEvaluation(uParameter, vParameter, uIndex, vIndex, uDegree, vDegree, uRational, vRational,
        uPeriodic, vPeriodic, poles, weights, uKnots, vKnots, uMultiplicities, vMultiplicities, firstParameter,
        secondParameter, firstDegree, secondDegree, rational, evaluationData);
    int dimension = rational ? 4 : 3;

    if (!rational) {
        if ((uDerivativeOrder > uDegree) || (vDerivativeOrder > vDegree)) {
            derivative = derivative.withX(0.);
            derivative = derivative.withY(0.);
            derivative = derivative.withZ(0.);
            return;
        }
    }

    int firstDerivativeOrder = isUFirst ? uDerivativeOrder : vDerivativeOrder;
    int secondDerivativeOrder = isUFirst ? vDerivativeOrder : uDerivativeOrder;

    BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(firstParameter, firstDegree, firstDerivativeOrder,
        *evaluationData.changeFirstKnots(), dimension * (secondDegree + 1), *evaluationData.changePoles());

    for (int rowIndex = 0; rowIndex <= java::Math::min(firstDerivativeOrder, firstDegree); rowIndex++) {
        BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(secondParameter, secondDegree,
            secondDerivativeOrder, *evaluationData.changeSecondKnots(), dimension,
            *(evaluationData.changePoles() + rowIndex * dimension * (secondDegree + 1)));
    }

    double* derivativeCoordinates = nullptr;
    if (rational) {
        BSplineSurfaceAlgorithms::computeRationalDerivative(firstDegree, secondDegree, firstDerivativeOrder,
            secondDerivativeOrder, *evaluationData.changePoles(), *evaluationData.changeDerivatives(), false);
        derivativeCoordinates = evaluationData.changeDerivatives(); // because false ci-dessus.
    } else {
        derivativeCoordinates = evaluationData.changePoles() +
            (firstDerivativeOrder * (secondDegree + 1) + secondDerivativeOrder) * dimension;
    }

    derivative = derivative.withX(derivativeCoordinates[0]);
    derivative = derivative.withY(derivativeCoordinates[1]);
    derivative = derivative.withZ(derivativeCoordinates[2]);
}

//
// Surface modifications
//
// a surface is processed as a curve of curves.
// i.e : a curve of parameter u where the current point is the set of poles
//       of the iso.
//

void
BSplineSurfaceAlgorithms::computeIsoparametricCurve(const double parameter, const bool isConstantU,
    const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights, const RangedArray<double>& knots,
    const RangedArray<int>* multiplicities, const int degree, const bool periodic, RangedArray<Vector3Dd>& curvePoles,
    RangedArray<double>* curveWeights)
{
    int index = 0;
    double newParameter = parameter;
    bool rational = weights != nullptr;
    int dimension = rational ? 4 : 3;

    // compute local knots

    const size_t numberOfKnots = static_cast<size_t>(2 * degree);
    double stackKnots[2 * MAXIMUM_DEGREE];
    RangedArray<double> localKnotsStorage = numberOfKnots <= 2 * MAXIMUM_DEGREE
        ? RangedArray<double>(stackKnots, numberOfKnots)
        : RangedArray<double>(numberOfKnots);
    double* const localKnots = localKnotsStorage.getData();
    BSplineKnotAlgorithms::locateParameter(degree, knots, multiplicities, newParameter, periodic, index, newParameter);
    BSplineKnotAlgorithms::buildKnots(degree, index, periodic, knots, multiplicities, *localKnots);
    if (multiplicities == nullptr) {
        index -= knots.getLower() + degree;
    } else {
        index = BSplineKnotAlgorithms::getPoleIndex(degree, index, periodic, *multiplicities);
    }

    // copy the local poles

    int firstPoleIndex;
    int lastPoleIndex;
    int firstCurveIndex;
    int lastCurveIndex;

    if (isConstantU) {
        firstPoleIndex = poles.getLowerRow();
        lastPoleIndex = poles.getUpperRow();
        firstCurveIndex = poles.getLowerCol();
        lastCurveIndex = poles.getUpperCol();
    } else {
        firstPoleIndex = poles.getLowerCol();
        lastPoleIndex = poles.getUpperCol();
        firstCurveIndex = poles.getLowerRow();
        lastCurveIndex = poles.getUpperRow();
    }

    RangedArray<double> localPolesStorage(
        static_cast<size_t>(degree + 1) * (lastCurveIndex - firstCurveIndex + 1) * dimension);
    double* const localPoles = localPolesStorage.getData();

    double weight;
    double* localPole = localPoles;
    index += firstPoleIndex;

    for (int functionIndex = 0; functionIndex <= degree; functionIndex++) {
        for (int curveIndex = firstCurveIndex; curveIndex <= lastCurveIndex; curveIndex++) {
            const Vector3Dd& point = isConstantU ? poles(index, curveIndex) : poles(curveIndex, index);
            if (rational) {
                localPole[3] = weight = isConstantU ? (*weights)(index, curveIndex) : (*weights)(curveIndex, index);
                localPole[0] = point.x() * weight;
                localPole[1] = point.y() * weight;
                localPole[2] = point.z() * weight;
            } else {
                localPole[0] = point.x();
                localPole[1] = point.y();
                localPole[2] = point.z();
            }
            localPole += dimension;
        }
        index++;
        if (index > lastPoleIndex) {
            index = firstPoleIndex;
        }
    }

    // compute the iso
    BSplineCurveAlgorithms::evaluate(
        newParameter, degree, *localKnots, (lastCurveIndex - firstCurveIndex + 1) * dimension, *localPoles);

    // get the result
    localPole = localPoles;

    for (int curvePoleIndex = curvePoles.getLower(); curvePoleIndex <= curvePoles.getUpper(); curvePoleIndex++) {
        Vector3Dd& point = curvePoles(curvePoleIndex);
        if (rational) {
            (*curveWeights)(curvePoleIndex) = weight = localPole[3];
            point = point.withX(localPole[0] / weight);
            point = point.withY(localPole[1] / weight);
            point = point.withZ(localPole[2] / weight);
        } else {
            point = point.withX(localPole[0]);
            point = point.withY(localPole[1]);
            point = point.withZ(localPole[2]);
        }
        localPole += dimension;
    }

    // if the input is not rational but weights are wanted
    if (!rational && (curveWeights != nullptr)) {
        for (int curvePoleIndex = curveWeights->getLower(); curvePoleIndex <= curveWeights->getUpper();
             curvePoleIndex++) {
            (*curveWeights)(curvePoleIndex) = 1.;
        }
    }
}

namespace {
template <typename StoreCoefficient>
void
buildCacheCoefficients(const double uParameter, const double vParameter, const double uSpanDomain,
    const double vSpanDomain, const bool uPeriodic, const bool vPeriodic, const int uDegree, const int vDegree,
    const int uIndex, const int vIndex, const RangedArray<double>& uFlatKnots, const RangedArray<double>& vFlatKnots,
    const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights,
    const StoreCoefficient& storeCoefficient)
{
    BSplineSurfaceDataContainer data;
    double firstParameter;
    double secondParameter;
    int firstDegree;
    int secondDegree;
    bool isRational;

    const bool isUFirst = prepareEvaluation(uParameter, vParameter, uIndex, vIndex, uDegree, vDegree,
        weights != nullptr, weights != nullptr, uPeriodic, vPeriodic, poles, weights, uFlatKnots, vFlatKnots, nullptr,
        nullptr, firstParameter, secondParameter, firstDegree, secondDegree, isRational, data);

    const int dimension = isRational ? 4 : 3;
    evaluateCache(firstParameter, secondParameter, firstDegree, secondDegree, dimension, data);
    const double firstSpan = isUFirst ? uSpanDomain : vSpanDomain;
    const double secondSpan = isUFirst ? vSpanDomain : uSpanDomain;
    double secondFactor = 1.0;
    for (int secondOrder = 0; secondOrder <= secondDegree; ++secondOrder) {
        double firstFactor = 1.0;
        for (int firstOrder = 0; firstOrder <= firstDegree; ++firstOrder) {
            // Convert derivatives to coefficients in the normalized span parameters.
            const double* derivative = data.getPoles() + (firstOrder * (secondDegree + 1) + secondOrder) * dimension;
            const double factor = firstFactor * secondFactor;
            double coefficient[4] = {factor * derivative[0], factor * derivative[1], factor * derivative[2],
                isRational ? factor * derivative[3] : double(firstOrder == 0 && secondOrder == 0)};
            storeCoefficient(secondOrder, firstOrder, coefficient, data.changeWeightExponent());
            firstFactor *= firstSpan / (firstOrder + 1);
        }
        secondFactor *= secondSpan / (secondOrder + 1);
    }
}
} // namespace

void
BSplineSurfaceAlgorithms::buildCache(const double uParameter, const double vParameter, const double uSpanDomain,
    const double vSpanDomain, const bool uPeriodic, const bool vPeriodic, const int uDegree, const int vDegree,
    const int uIndex, const int vIndex, const RangedArray<double>& uFlatKnots, const RangedArray<double>& vFlatKnots,
    const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights, RangedArray2D<Vector3Dd>& cachePoles,
    RangedArray2D<double>* cacheWeights)
{
    buildCacheCoefficients(uParameter, vParameter, uSpanDomain, vSpanDomain, uPeriodic, vPeriodic, uDegree, vDegree,
        uIndex, vIndex, uFlatKnots, vFlatKnots, poles, weights,
        [&](int row, int column, double* coefficient, int exponent) {
            restoreWeightScale(coefficient, exponent);
            cachePoles.changeAt(row, column) = Vector3Dd(coefficient[0], coefficient[1], coefficient[2]);
            if (weights != nullptr) {
                cacheWeights->changeAt(row, column) = coefficient[3];
            }
        });
}

void
BSplineSurfaceAlgorithms::buildCache(const double uParameter, const double vParameter, const double uSpanDomain,
    const double vSpanDomain, const bool uPeriodic, const bool vPeriodic, const int uDegree, const int vDegree,
    const int uIndex, const int vIndex, const RangedArray<double>& uFlatKnots, const RangedArray<double>& vFlatKnots,
    const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights, RangedArray2D<double>& cacheArray)
{
    const int stride = weights != nullptr ? 4 : 3;
    double* target = &cacheArray.changeAt(0, 0);
    buildCacheCoefficients(uParameter, vParameter, uSpanDomain, vSpanDomain, uPeriodic, vPeriodic, uDegree, vDegree,
        uIndex, vIndex, uFlatKnots, vFlatKnots, poles, weights, [&](int, int, const double* coefficient, int) {
            std::memcpy(target, coefficient, stride * sizeof(double));
            target += stride;
        });
}

namespace {
void
selectLocalSpan(const int side, const int first, const int last, int& firstSpan, int& lastSpan, const int firstKnot,
    const int lastKnot)
{
    if (first != last) // not a knot
    {
        if (first < firstKnot) {
            firstSpan = firstKnot;
            lastSpan = firstKnot + 1;
        } else if (last > lastKnot) {
            firstSpan = lastKnot - 1;
            lastSpan = lastKnot;
        } else if (first >= (lastKnot - 1)) {
            firstSpan = lastKnot - 1;
            lastSpan = lastKnot;
        } else if (last <= firstKnot + 1) {
            firstSpan = firstKnot;
            lastSpan = firstKnot + 1;
        } else if (first > last) {
            firstSpan = last - 1;
            lastSpan = last;
        } else {
            firstSpan = first;
            lastSpan = last;
        }
    } else {
        if (first <= firstKnot) {
            firstSpan = firstKnot;
            lastSpan = firstKnot + 1;
        } // first knot
        else if (last >= lastKnot) {
            firstSpan = lastKnot - 1;
            lastSpan = lastKnot;
        } // last knot
        else {
            if (side == -1) {
                firstSpan = first - 1;
                lastSpan = last;
            } else {
                firstSpan = first;
                lastSpan = last + 1;
            }
        }
    }
}

} // namespace

BSplineSurfaceAlgorithms::LocalSpan
BSplineSurfaceAlgorithms::selectLocalSpan(const double parameter, const int side, const int locatedFirst,
    const int locatedLast, const int firstKnot, const int lastKnot, const RangedArray<double>& knots,
    const bool isPeriodic)
{
    LocalSpan result{parameter, locatedFirst, locatedLast, locatedFirst == locatedLast};
    if (result.isKnot() && isPeriodic && (locatedFirst == firstKnot || locatedFirst == lastKnot)) {
        if (side < 0) {
            result.setFirst(result.changeLast() = lastKnot);
            result.setParameter(knots.getValue(lastKnot));
        } else if (side > 0) {
            result.setFirst(result.changeLast() = firstKnot);
            result.setParameter(knots.getValue(firstKnot));
        }
    }
    ::selectLocalSpan(
        side, result.getFirst(), result.getLast(), result.changeFirst(), result.changeLast(), firstKnot, lastKnot);
    return result;
}
