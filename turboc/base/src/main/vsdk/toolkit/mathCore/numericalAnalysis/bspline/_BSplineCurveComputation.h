// This is a private header file with template implementations for BSplineCurveAlgorithms

#ifndef __B_SPLINE_CURVE_COMPUTATION__
#define __B_SPLINE_CURVE_COMPUTATION__

#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasisRecurrence.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/_BSplineCurveDataContainer.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/_BSplineCurveTraits.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/RationalDerivatives.h"

// Evaluation of the curves whose points are of the class Point: double, Vector2Dd or Vector3Dd
template <class Point>
class _BSplineCurveComputation {
public:
    static int weightScaleExponent(const RangedArray<double>& weights, const size_t first, const size_t count)
    {
        // Common binary exponent for the active cyclic weight range; see the scalar overload.
        // The range must be nonempty and contain finite weights.
        double minimumWeight = Double::POSITIVE_INFINITY;
        double maximumWeight = 0.0;
        size_t index = first;
        for (size_t step = 0; step < count; ++step) {
            const double weight = fabs(weights.at(index));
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
    static void reverseRange(RangedArray<Point>& array, int first, int last)
    {
        for (; first < last; first++, last--) {
            const Point element = array(first);
            array(first) = array(last);
            array(last) = element;
        }
    }

    // Reverses the order of elements in the array.
    // @param[in,out] array - array to be reversed
    // @param[in] last - length parameter for reversal
    static void reverse(RangedArray<Point>& array, const int last)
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
    static void buildEvaluationPoles(const int degree, const int index, const RangedArray<Point>& poles,
        const RangedArray<double>* weights, double& localPoles, const BOOLEAN normalize = FALSE)
    {
        const int pointDimension = _BSplineCurveTraits<Point>::getDimension();

        double* localPole = &localPoles;
        size_t poleIndex = (size_t)index;
        if (weights == NULL) {
            for (int functionIndex = 0; functionIndex <= degree; ++functionIndex) {
                if (poleIndex >= poles.size()) {
                    poleIndex = 0;
                }
                const Point& point = poles.at(poleIndex++);
                _BSplineCurveTraits<Point>::convertPointToCoordinates(localPole, point);
                localPole += pointDimension;
            }
        } else {
            const size_t firstPole = poleIndex < poles.size() ? poleIndex : 0;
            const int scaleExponent =
                normalize ? weightScaleExponent(*weights, firstPole, (size_t)degree + 1) : 0;
            for (int functionIndex = 0; functionIndex <= degree; ++functionIndex) {
                if (poleIndex >= poles.size()) {
                    poleIndex = 0;
                }
                const Point& point = poles.at(poleIndex);
                const double weight = ldexp(weights->at(poleIndex++), -scaleExponent);
                localPole[pointDimension] = weight;
                _BSplineCurveTraits<Point>::convertPointToCoordinatesScaled(localPole, point, weight);
                localPole += pointDimension + 1;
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
    static void prepareEvaluation(double& parameter, int& index, int& dimension, BOOLEAN& rational, const int degree,
        const BOOLEAN periodic, const RangedArray<Point>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities,
        _BSplineCurveDataContainer& evaluationData, double* origin = NULL)
    {
        const int pointDimension = _BSplineCurveTraits<Point>::getDimension();

        // Set the Index
        BSplineKnotAlgorithms::locateParameter(degree, knots, multiplicities, parameter, periodic, index, parameter);

        // make the knots
        BSplineKnotAlgorithms::buildKnots(
            degree, index, periodic, knots, multiplicities, *evaluationData.changeKnots());
        if (multiplicities == NULL) {
            index -= knots.getLower() + degree;
        } else {
            index = BSplineKnotAlgorithms::getPoleIndex(degree, index, periodic, *multiplicities);
        }

        // check truly rational
        rational = (weights != NULL);
        if (rational) {
            int firstWeight = weights->getLower() + index;
            rational = BSplineCurveAlgorithms::isRational(*weights, firstWeight, firstWeight + degree);
        }

        // make the poles
        if (rational) {
            dimension = pointDimension + 1;
            if (origin == NULL) {
                buildEvaluationPoles(
                    degree, index, poles, weights, *evaluationData.changePoles(), TRUE);
            } else {
                // Differentiate Cartesian differences before applying rational weights.
                // Constant coordinates then have exactly zero derivatives.
                buildEvaluationPoles(
                    degree, index, poles, BSplineCurveAlgorithms::noWeights(), *evaluationData.changePoles());
                BSplineBasisRecurrence::translateControlPolygon(
                    (size_t)degree + 1, (size_t)pointDimension, evaluationData.changePoles(),
                    origin);
                const size_t firstPole = (size_t)index < poles.size() ? (size_t)index : 0;
                const int scaleExponent = weightScaleExponent(*weights, firstPole, (size_t)degree + 1);
                // Expand in reverse order to preserve the unread Cartesian coordinates.
                for (int poleIndex = degree; poleIndex >= 0; --poleIndex) {
                    const double weight = ldexp(
                        weights->at((firstPole + (size_t)poleIndex) % poles.size()), -scaleExponent);
                    for (int coordinate = pointDimension - 1; coordinate >= 0; --coordinate) {
                        evaluationData.changePoles()[poleIndex * (pointDimension + 1) + coordinate] =
                            evaluationData.getPoles()[poleIndex * pointDimension + coordinate] * weight;
                    }
                    evaluationData.changePoles()[poleIndex * (pointDimension + 1) + pointDimension] = weight;
                }
            }
        } else {
            dimension = pointDimension;
            buildEvaluationPoles(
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
    static void computePoint(const double parameter, const int knotIndex, const int degree, const BOOLEAN periodic,
        const RangedArray<Point>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
        const RangedArray<int>* multiplicities, Point& point)
    {
        const int pointDimension = _BSplineCurveTraits<Point>::getDimension();

        int dimension;
        int poleIndex = knotIndex;
        double newParameter = parameter;
        BOOLEAN rational;
        _BSplineCurveDataContainer evaluationData;
        prepareEvaluation(newParameter, poleIndex, dimension, rational, degree,
            periodic, poles, weights, knots, multiplicities, evaluationData);
        BSplineCurveAlgorithms::evaluate(
            newParameter, degree, *evaluationData.changeKnots(), dimension, *evaluationData.changePoles());

        if (rational) {
            double weight = evaluationData.getPoles()[pointDimension];
            _BSplineCurveTraits<Point>::convertCoordinatesToPointScaled(point, evaluationData.getPoles(), weight);
        } else {
            _BSplineCurveTraits<Point>::convertCoordinatesToPoint(point, evaluationData.getPoles());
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
    static void computeUpToFirstDerivative(const double parameter, const int knotIndex, const int degree,
        const BOOLEAN periodic, const RangedArray<Point>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Point& point, Point& firstDerivative)
    {
        const int pointDimension = _BSplineCurveTraits<Point>::getDimension();

        int dimension;
        int poleIndex = knotIndex;
        double newParameter = parameter;
        BOOLEAN rational;
        _BSplineCurveDataContainer evaluationData;
        double origin[3] = {0.0, 0.0, 0.0};
        prepareEvaluation(newParameter, poleIndex, dimension, rational, degree,
            periodic, poles, weights, knots, multiplicities, evaluationData, origin);
        BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(
            newParameter, degree, 1, *evaluationData.changeKnots(), dimension, *evaluationData.changePoles());
        double* result = evaluationData.changePoles();
        if (rational) {
            RationalDerivatives::computeRationalDerivative(
                degree, 1, pointDimension, *evaluationData.changePoles(), *evaluationData.changeDerivatives());
            result = evaluationData.changeDerivatives();
            for (int coordinate = 0; coordinate < pointDimension; ++coordinate) {
                result[coordinate] += origin[coordinate];
            }
        }

        _BSplineCurveTraits<Point>::convertCoordinatesToPoint(point, result);
        _BSplineCurveTraits<Point>::convertCoordinatesToVector(firstDerivative, result + pointDimension);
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
    static void computeUpToSecondDerivative(const double parameter, const int knotIndex, const int degree,
        const BOOLEAN periodic, const RangedArray<Point>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Point& point, Point& firstDerivative,
        Point& secondDerivative)
    {
        const int pointDimension = _BSplineCurveTraits<Point>::getDimension();

        int dimension;
        int poleIndex = knotIndex;
        double newParameter = parameter;
        BOOLEAN rational;
        _BSplineCurveDataContainer evaluationData;
        double origin[3] = {0.0, 0.0, 0.0};
        prepareEvaluation(newParameter, poleIndex, dimension, rational, degree,
            periodic, poles, weights, knots, multiplicities, evaluationData, origin);
        BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(
            newParameter, degree, 2, *evaluationData.changeKnots(), dimension, *evaluationData.changePoles());
        double* result = evaluationData.changePoles();
        if (rational) {
            RationalDerivatives::computeRationalDerivative(
                degree, 2, pointDimension, *evaluationData.changePoles(), *evaluationData.changeDerivatives());
            result = evaluationData.changeDerivatives();
            for (int coordinate = 0; coordinate < pointDimension; ++coordinate) {
                result[coordinate] += origin[coordinate];
            }
        }

        _BSplineCurveTraits<Point>::convertCoordinatesToPoint(point, result);
        _BSplineCurveTraits<Point>::convertCoordinatesToVector(firstDerivative, result + pointDimension);
        if (!rational && (degree < 2)) {
            _BSplineCurveTraits<Point>::nullifyVector(secondDerivative);
        } else {
            _BSplineCurveTraits<Point>::convertCoordinatesToVector(secondDerivative, result + 2 * pointDimension);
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
    static void computeUpToThirdDerivative(const double parameter, const int knotIndex, const int degree,
        const BOOLEAN periodic, const RangedArray<Point>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Point& point, Point& firstDerivative,
        Point& secondDerivative, Point& thirdDerivative)
    {
        const int pointDimension = _BSplineCurveTraits<Point>::getDimension();

        int dimension;
        int poleIndex = knotIndex;
        double newParameter = parameter;
        BOOLEAN rational;
        _BSplineCurveDataContainer evaluationData;
        double origin[3] = {0.0, 0.0, 0.0};
        prepareEvaluation(newParameter, poleIndex, dimension, rational, degree,
            periodic, poles, weights, knots, multiplicities, evaluationData, origin);
        BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(
            newParameter, degree, 3, *evaluationData.changeKnots(), dimension, *evaluationData.changePoles());
        double* result = evaluationData.changePoles();
        if (rational) {
            RationalDerivatives::computeRationalDerivative(
                degree, 3, pointDimension, *evaluationData.changePoles(), *evaluationData.changeDerivatives());
            result = evaluationData.changeDerivatives();
            for (int coordinate = 0; coordinate < pointDimension; ++coordinate) {
                result[coordinate] += origin[coordinate];
            }
        }

        _BSplineCurveTraits<Point>::convertCoordinatesToPoint(point, result);
        _BSplineCurveTraits<Point>::convertCoordinatesToVector(firstDerivative, result + pointDimension);
        if (!rational && (degree < 2)) {
            _BSplineCurveTraits<Point>::nullifyVector(secondDerivative);
        } else {
            _BSplineCurveTraits<Point>::convertCoordinatesToVector(secondDerivative, result + 2 * pointDimension);
        }
        if (!rational && (degree < 3)) {
            _BSplineCurveTraits<Point>::nullifyVector(thirdDerivative);
        } else {
            _BSplineCurveTraits<Point>::convertCoordinatesToVector(thirdDerivative, result + 3 * pointDimension);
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
    static void computeDerivative(const double parameter, const int derivativeOrder, const int knotIndex,
        const int degree, const BOOLEAN periodic, const RangedArray<Point>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Point& derivative)
    {
        const int pointDimension = _BSplineCurveTraits<Point>::getDimension();

        int dimension;
        int poleIndex = knotIndex;
        double newParameter = parameter;
        BOOLEAN rational;
        _BSplineCurveDataContainer evaluationData;
        double origin[3] = {0.0, 0.0, 0.0};
        prepareEvaluation(newParameter, poleIndex, dimension, rational, degree, periodic, poles, weights, knots,
            multiplicities, evaluationData, derivativeOrder > 0 ? origin : (double*)NULL);
        BSplineCurveAlgorithms::evaluateDerivativesWithBohmAlgorithm(newParameter, degree, derivativeOrder,
            *evaluationData.changeKnots(), dimension, *evaluationData.changePoles());

        if (rational) {
            double derivativeCoordinates[3];
            RationalDerivatives::computeRationalDerivative(degree, derivativeOrder, pointDimension,
                *evaluationData.changePoles(), derivativeCoordinates[0], FALSE);
            _BSplineCurveTraits<Point>::convertCoordinatesToVector(derivative, derivativeCoordinates);
        } else {
            if (derivativeOrder > degree) {
                _BSplineCurveTraits<Point>::nullifyVector(derivative);
            } else {
                double* derivativeCoordinates = evaluationData.changePoles() + derivativeOrder * pointDimension;
                _BSplineCurveTraits<Point>::convertCoordinatesToVector(derivative, derivativeCoordinates);
            }
        }
    }
};

#endif
