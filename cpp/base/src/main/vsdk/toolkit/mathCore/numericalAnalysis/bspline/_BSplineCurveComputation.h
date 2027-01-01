// This is a private header file with template implementations for BSplineCurveAlgorithms
// It replaces the deprecated .gxx macro-based approach with modern C++ templates

#ifndef __B_SPLINE_CURVE_COMPUTATION__
#define __B_SPLINE_CURVE_COMPUTATION__

#include <cmath>

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasisRecurrence.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/_BSplineCurveDataContainer.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/_BSplineCurveTraits.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/RationalDerivatives.h"

class _BSplineCurveComputation {
public:
    static int weightScaleExponent(const RangedArray<double>& weights, const size_t first, const size_t count)
    {
        // Common binary exponent for the active cyclic weight range; see the scalar overload.
        // The range must be nonempty and contain finite weights.
        double minimumWeight = java::Double::POSITIVE_INFINITY;
        double maximumWeight = 0.0;
        size_t index = first;
        for (size_t step = 0; step < count; ++step) {
            const double weight = std::abs(weights.at(index));
            if (++index == weights.size()) {
                index = 0;
            }
            if (weight > 0.0) {
                if (weight < minimumWeight) {
                    minimumWeight = weight;
                }
                if (weight > maximumWeight) {
                    maximumWeight = weight;
                }
            }
        }
        return BSplineBasisRecurrence::weightScaleExponent(minimumWeight, maximumWeight);
    }

    // Reverses the order of the elements between two indices, both included.
    template <typename Array>
    static void reverseRange(Array& array, int first, int last)
    {
        for (; first < last; first++, last--) {
            const typename Array::value_type element = array(first);
            array(first) = array(last);
            array(last) = element;
        }
    }

    // Reverses the order of elements in the array.
    // Works with any RangedArray-like container.
    // @param[in,out] array - array to be reversed
    // @param[in] last - length parameter for reversal
    template <typename Array>
    static void reverse(Array& array, const int last)
    {
        const int lowerIndex = array.getLower();
        const int upperIndex = array.getUpper();
        const int reversedLast = lowerIndex + (last - lowerIndex) % array.getLength();

        reverseRange(array, lowerIndex, reversedLast);
        if (reversedLast < upperIndex) {
            reverseRange(array, reversedLast + 1, upperIndex);
        }
    }

    // Builds the local array for B-spline evaluation
    // @param[in] degree - degree of the B-spline
    // @param[in] index - starting index in poles array
    // @param[in] poles - poles array
    // @param[in] weights - optional weights for rational curves
    // @param[out] localPoles - local poles array for evaluation
    // @param[in] normalize - scale internal rational coefficients by a common binary factor
    template <typename Point, typename Vector, typename PointArray, int Dimension>
    static void buildEvaluationPoles(const int degree, const int index, const PointArray& poles,
        const RangedArray<double>* weights, double& localPoles, const bool normalize = false)
    {
        using Traits = _BSplineCurveTraits<Point, Vector, PointArray, Dimension>;

        double* localPole = &localPoles;
        size_t poleIndex = static_cast<size_t>(index);
        if (weights == nullptr) {
            for (int functionIndex = 0; functionIndex <= degree; ++functionIndex) {
                if (poleIndex >= poles.size()) {
                    poleIndex = 0;
                }
                const Point& point = poles.at(poleIndex++);
                Traits::convertPointToCoordinates(localPole, point);
                localPole += Dimension;
            }
        } else {
            const size_t firstPole = poleIndex < poles.size() ? poleIndex : 0;
            const int scaleExponent =
                normalize ? weightScaleExponent(*weights, firstPole, static_cast<size_t>(degree) + 1) : 0;
            for (int functionIndex = 0; functionIndex <= degree; ++functionIndex) {
                if (poleIndex >= poles.size()) {
                    poleIndex = 0;
                }
                const Point& point = poles.at(poleIndex);
                const double weight = std::scalbn(weights->at(poleIndex++), -scaleExponent);
                localPole[Dimension] = weight;
                Traits::convertPointToCoordinatesScaled(localPole, point, weight);
                localPole += Dimension + 1;
            }
        }
    }

    // Prepares data for B-spline evaluation by storing poles and knots in local arrays
    // @param[in,out] parameter - parameter value
    // @param[in,out] index - knot span index
    // @param[out] dimension - dimension of the curve
    // @param[out] rational - whether the curve is rational
    // @param[in] degree - degree of the B-spline
    // @param[in] periodic - whether the curve is periodic
    // @param[in] poles - poles array
    // @param[in] weights - optional weights for rational curves
    // @param[in] knots - knot sequence
    // @param[in] multiplicities - multiplicities
    // @param[out] evaluationData - data container for evaluation
    // @param[out] origin - optional Cartesian origin for rational differentiation
    template <typename Point, typename Vector, typename PointArray, int Dimension>
    static void prepareEvaluation(double& parameter, int& index, int& dimension, bool& rational, const int degree,
        const bool periodic, const PointArray& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities,
        _BSplineCurveDataContainer<Dimension>& evaluationData, double* origin = nullptr)
    {
        // Set the Index
        BSplineKnotAlgorithms::locateParameter(degree, knots, multiplicities, parameter, periodic, index, parameter);

        // make the knots
        BSplineKnotAlgorithms::buildKnots(
            degree, index, periodic, knots, multiplicities, *evaluationData.changeKnots());
        if (multiplicities == nullptr) {
            index -= knots.getLower() + degree;
        } else {
            index = BSplineKnotAlgorithms::getPoleIndex(degree, index, periodic, *multiplicities);
        }

        // check truly rational
        rational = (weights != nullptr);
        if (rational) {
            int firstWeight = weights->getLower() + index;
            rational = BSplineCurveAlgorithms::isRational(*weights, firstWeight, firstWeight + degree);
        }

        // make the poles
        if (rational) {
            dimension = Dimension + 1;
            if (origin == nullptr) {
                buildEvaluationPoles<Point, Vector, PointArray, Dimension>(
                    degree, index, poles, weights, *evaluationData.changePoles(), true);
            } else {
                // Differentiate Cartesian differences before applying rational weights.
                // Constant coordinates then have exactly zero derivatives.
                buildEvaluationPoles<Point, Vector, PointArray, Dimension>(
                    degree, index, poles, BSplineCurveAlgorithms::noWeights(), *evaluationData.changePoles());
                BSplineBasisRecurrence::translateControlPolygon(
                    static_cast<size_t>(degree) + 1, static_cast<size_t>(Dimension),
                    [&](size_t poleIndex, size_t coordinate) -> double& {
                        return evaluationData.changePoles()[poleIndex * Dimension + coordinate];
                    },
                    origin);
                const size_t firstPole = static_cast<size_t>(index) < poles.size() ? static_cast<size_t>(index) : 0;
                const int scaleExponent = weightScaleExponent(*weights, firstPole, static_cast<size_t>(degree) + 1);
                // Expand in reverse order to preserve the unread Cartesian coordinates.
                for (int poleIndex = degree; poleIndex >= 0; --poleIndex) {
                    const double weight = std::scalbn(
                        weights->at((firstPole + static_cast<size_t>(poleIndex)) % poles.size()), -scaleExponent);
                    for (int coordinate = Dimension - 1; coordinate >= 0; --coordinate) {
                        evaluationData.changePoles()[poleIndex * (Dimension + 1) + coordinate] =
                            evaluationData.getPoles()[poleIndex * Dimension + coordinate] * weight;
                    }
                    evaluationData.changePoles()[poleIndex * (Dimension + 1) + Dimension] = weight;
                }
            }
        } else {
            dimension = Dimension;
            buildEvaluationPoles<Point, Vector, PointArray, Dimension>(
                degree, index, poles, BSplineCurveAlgorithms::noWeights(), *evaluationData.changePoles());
        }
    }

    // Evaluates the point on the B-spline curve at parameter U
    // @param[in] parameter - parameter value
    // @param[in] knotIndex - knot span index
    // @param[in] degree - degree of the B-spline
    // @param[in] periodic - whether the curve is periodic
    // @param[in] poles - poles array
    // @param[in] weights - optional weights for rational curves
    // @param[in] knots - knot sequence
    // @param[in] multiplicities - multiplicities
    // @param[out] point - resulting point
    template <typename Point, typename Vector, typename PointArray, int Dimension>
    static void computePoint(const double parameter, const int knotIndex, const int degree, const bool periodic,
        const PointArray& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
        const RangedArray<int>* multiplicities, Point& point)
    {
        using Traits = _BSplineCurveTraits<Point, Vector, PointArray, Dimension>;

        int dimension;
        int poleIndex = knotIndex;
        double newParameter = parameter;
        bool rational;
        _BSplineCurveDataContainer<Dimension> evaluationData;
        prepareEvaluation<Point, Vector, PointArray, Dimension>(newParameter, poleIndex, dimension, rational, degree,
            periodic, poles, weights, knots, multiplicities, evaluationData);
        BSplineCurveAlgorithms::evaluate(
            newParameter, degree, *evaluationData.changeKnots(), dimension, *evaluationData.changePoles());

        if (rational) {
            double weight = evaluationData.getPoles()[Dimension];
            Traits::convertCoordinatesToPointScaled(point, evaluationData.getPoles(), weight);
        } else {
            Traits::convertCoordinatesToPoint(point, evaluationData.getPoles());
        }
    }

    // Evaluates the point and first derivative on the B-spline curve at parameter U
    // @param[in] parameter - parameter value
    // @param[in] knotIndex - knot span index
    // @param[in] degree - degree of the B-spline
    // @param[in] periodic - whether the curve is periodic
    // @param[in] poles - poles array
    // @param[in] weights - optional weights for rational curves
    // @param[in] knots - knot sequence
    // @param[in] multiplicities - multiplicities
    // @param[out] point - resulting point
    // @param[out] firstDerivative - first derivative vector
    template <typename Point, typename Vector, typename PointArray, int Dimension>
    static void computeUpToFirstDerivative(const double parameter, const int knotIndex, const int degree,
        const bool periodic, const PointArray& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Point& point, Vector& firstDerivative)
    {
        using Traits = _BSplineCurveTraits<Point, Vector, PointArray, Dimension>;

        int dimension;
        int poleIndex = knotIndex;
        double newParameter = parameter;
        bool rational;
        _BSplineCurveDataContainer<Dimension> evaluationData;
        double origin[Dimension] = {};
        prepareEvaluation<Point, Vector, PointArray, Dimension>(newParameter, poleIndex, dimension, rational, degree,
            periodic, poles, weights, knots, multiplicities, evaluationData, origin);
        BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(
            newParameter, degree, 1, *evaluationData.changeKnots(), dimension, *evaluationData.changePoles());
        double* result = evaluationData.changePoles();
        if (rational) {
            RationalDerivatives::computeRationalDerivative(
                degree, 1, Dimension, *evaluationData.changePoles(), *evaluationData.changeDerivatives());
            result = evaluationData.changeDerivatives();
            for (int coordinate = 0; coordinate < Dimension; ++coordinate) {
                result[coordinate] += origin[coordinate];
            }
        }

        Traits::convertCoordinatesToPoint(point, result);
        Traits::convertCoordinatesToVector(firstDerivative, result + Dimension);
    }

    // Evaluates the point and first two derivatives on the B-spline curve at parameter U
    // @param[in] parameter - parameter value
    // @param[in] knotIndex - knot span index
    // @param[in] degree - degree of the B-spline
    // @param[in] periodic - whether the curve is periodic
    // @param[in] poles - poles array
    // @param[in] weights - optional weights for rational curves
    // @param[in] knots - knot sequence
    // @param[in] multiplicities - multiplicities
    // @param[out] point - resulting point
    // @param[out] firstDerivative - first derivative vector
    // @param[out] secondDerivative - second derivative vector
    template <typename Point, typename Vector, typename PointArray, int Dimension>
    static void computeUpToSecondDerivative(const double parameter, const int knotIndex, const int degree,
        const bool periodic, const PointArray& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Point& point, Vector& firstDerivative,
        Vector& secondDerivative)
    {
        using Traits = _BSplineCurveTraits<Point, Vector, PointArray, Dimension>;

        int dimension;
        int poleIndex = knotIndex;
        double newParameter = parameter;
        bool rational;
        _BSplineCurveDataContainer<Dimension> evaluationData;
        double origin[Dimension] = {};
        prepareEvaluation<Point, Vector, PointArray, Dimension>(newParameter, poleIndex, dimension, rational, degree,
            periodic, poles, weights, knots, multiplicities, evaluationData, origin);
        BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(
            newParameter, degree, 2, *evaluationData.changeKnots(), dimension, *evaluationData.changePoles());
        double* result = evaluationData.changePoles();
        if (rational) {
            RationalDerivatives::computeRationalDerivative(
                degree, 2, Dimension, *evaluationData.changePoles(), *evaluationData.changeDerivatives());
            result = evaluationData.changeDerivatives();
            for (int coordinate = 0; coordinate < Dimension; ++coordinate) {
                result[coordinate] += origin[coordinate];
            }
        }

        Traits::convertCoordinatesToPoint(point, result);
        Traits::convertCoordinatesToVector(firstDerivative, result + Dimension);
        if (!rational && (degree < 2)) {
            Traits::nullifyVector(secondDerivative);
        } else {
            Traits::convertCoordinatesToVector(secondDerivative, result + 2 * Dimension);
        }
    }

    // Evaluates the point and first three derivatives on the B-spline curve at parameter U
    // @param[in] parameter - parameter value
    // @param[in] knotIndex - knot span index
    // @param[in] degree - degree of the B-spline
    // @param[in] periodic - whether the curve is periodic
    // @param[in] poles - poles array
    // @param[in] weights - optional weights for rational curves
    // @param[in] knots - knot sequence
    // @param[in] multiplicities - multiplicities
    // @param[out] point - resulting point
    // @param[out] firstDerivative - first derivative vector
    // @param[out] secondDerivative - second derivative vector
    // @param[out] thirdDerivative - third derivative vector
    template <typename Point, typename Vector, typename PointArray, int Dimension>
    static void computeUpToThirdDerivative(const double parameter, const int knotIndex, const int degree,
        const bool periodic, const PointArray& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Point& point, Vector& firstDerivative,
        Vector& secondDerivative, Vector& thirdDerivative)
    {
        using Traits = _BSplineCurveTraits<Point, Vector, PointArray, Dimension>;

        int dimension;
        int poleIndex = knotIndex;
        double newParameter = parameter;
        bool rational;
        _BSplineCurveDataContainer<Dimension> evaluationData;
        double origin[Dimension] = {};
        prepareEvaluation<Point, Vector, PointArray, Dimension>(newParameter, poleIndex, dimension, rational, degree,
            periodic, poles, weights, knots, multiplicities, evaluationData, origin);
        BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(
            newParameter, degree, 3, *evaluationData.changeKnots(), dimension, *evaluationData.changePoles());
        double* result = evaluationData.changePoles();
        if (rational) {
            RationalDerivatives::computeRationalDerivative(
                degree, 3, Dimension, *evaluationData.changePoles(), *evaluationData.changeDerivatives());
            result = evaluationData.changeDerivatives();
            for (int coordinate = 0; coordinate < Dimension; ++coordinate) {
                result[coordinate] += origin[coordinate];
            }
        }

        Traits::convertCoordinatesToPoint(point, result);
        Traits::convertCoordinatesToVector(firstDerivative, result + Dimension);
        if (!rational && (degree < 2)) {
            Traits::nullifyVector(secondDerivative);
        } else {
            Traits::convertCoordinatesToVector(secondDerivative, result + 2 * Dimension);
        }
        if (!rational && (degree < 3)) {
            Traits::nullifyVector(thirdDerivative);
        } else {
            Traits::convertCoordinatesToVector(thirdDerivative, result + 3 * Dimension);
        }
    }

    // Evaluates the Nth derivative on the B-spline curve at parameter U
    // @param[in] parameter - parameter value
    // @param[in] derivativeOrder - order of derivative
    // @param[in] knotIndex - knot span index
    // @param[in] degree - degree of the B-spline
    // @param[in] periodic - whether the curve is periodic
    // @param[in] poles - poles array
    // @param[in] weights - optional weights for rational curves
    // @param[in] knots - knot sequence
    // @param[in] multiplicities - multiplicities
    // @param[out] derivative - Nth derivative vector
    template <typename Point, typename Vector, typename PointArray, int Dimension>
    static void computeDerivative(const double parameter, const int derivativeOrder, const int knotIndex,
        const int degree, const bool periodic, const PointArray& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector& derivative)
    {
        using Traits = _BSplineCurveTraits<Point, Vector, PointArray, Dimension>;

        int dimension;
        int poleIndex = knotIndex;
        double newParameter = parameter;
        bool rational;
        _BSplineCurveDataContainer<Dimension> evaluationData;
        double origin[Dimension] = {};
        prepareEvaluation<Point, Vector, PointArray, Dimension>(newParameter, poleIndex, dimension, rational, degree,
            periodic, poles, weights, knots, multiplicities, evaluationData, derivativeOrder > 0 ? origin : nullptr);
        BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(newParameter, degree, derivativeOrder,
            *evaluationData.changeKnots(), dimension, *evaluationData.changePoles());

        if (rational) {
            double derivativeCoordinates[Dimension];
            RationalDerivatives::computeRationalDerivative(
                degree, derivativeOrder, Dimension, *evaluationData.changePoles(), derivativeCoordinates[0], false);
            Traits::convertCoordinatesToVector(derivative, derivativeCoordinates);
        } else {
            if (derivativeOrder > degree) {
                Traits::nullifyVector(derivative);
            } else {
                double* derivativeCoordinates = evaluationData.changePoles() + derivativeOrder * Dimension;
                Traits::convertCoordinatesToVector(derivative, derivativeCoordinates);
            }
        }
    }
};

#endif
