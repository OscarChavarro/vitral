#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveDeformation.h"

#include <math.h>

#include "java/lang/Double.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/_BSplineCurveTraits.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/RationalDerivatives.h"

// Deformation of a curve whose points are of the class Point: Vector2Dd or Vector3Dd
template <class Point>
class BSplineCurvePointMove {
public:
    // Moves a point on the B-spline curve by modifying poles
    // @param[in] parameter - parameter value where point is moved
    // @param[in] displacement - displacement vector
    // @param[in] firstPole - first pole index to modify
    // @param[in] lastPole - last pole index to modify
    // @param[in] degree - degree of the B-spline
    // @param[in] poles - original poles
    // @param[in] weights - optional weights for rational curves
    // @param[in] flatKnots - flat knot sequence
    // @param[out] firstModifiedPole - first modified pole index
    // @param[out] lastModifiedPole - last modified pole index
    // @param[out] newPoles - resulting poles
    static void
    movePolesToReachPoint(const double parameter, const Point& displacement, const int firstPole, const int lastPole,
        const int degree, const RangedArray<Point>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& flatKnots, int& firstModifiedPole, int& lastModifiedPole,
        RangedArray<Point>& newPoles)
    {
        for (int poleIndex = poles.getLower(); poleIndex <= poles.getUpper(); poleIndex++) {
            newPoles(poleIndex) = poles(poleIndex);
        }

        const BSplineCurveDeformation::PoleShares shares(
            parameter, degree, flatKnots, poles.getLength(), firstPole, lastPole);
        firstModifiedPole = shares.getFirstMovedPole();
        lastModifiedPole = shares.getLastMovedPole();
        if (shares.isEmpty()) {
            return;
        }

        // compute the vector of displacement
        double distributedShare = 0.0;
        double totalWeight = 0.0;
        int functionIndex;
        for (functionIndex = 0; functionIndex < shares.getNumberOfFunctions(); functionIndex++) {
            double functionValue = shares.getValue(functionIndex);
            if (weights != NULL) {
                functionValue = weights->getValue(shares.getPole(functionIndex)) * shares.getValue(functionIndex);
                totalWeight += functionValue;
            }
            if (shares.isMovable(functionIndex)) {
                distributedShare += 1. / (shares.getDistance(functionIndex) + 1.) * functionValue;
            }
        }
        const double coefficient = weights != NULL ? totalWeight / distributedShare : 1. / distributedShare;

        // compute the new poles
        for (functionIndex = 0; functionIndex < shares.getNumberOfFunctions(); functionIndex++) {
            if (shares.isMovable(functionIndex)) {
                const int poleIndex = shares.getPole(functionIndex);
                newPoles(poleIndex) =
                    poles(poleIndex).add(displacement.multiply(coefficient / (shares.getDistance(functionIndex) + 1.)));
            }
        }
    }

    // Moves a point and tangent on the B-spline curve by modifying poles
    // @param[in] parameter - parameter value where point and tangent are moved
    // @param[in] displacement - displacement vector for point
    // @param[in] derivativeChange - displacement vector for tangent
    // @param[in] tolerance - tolerance for computation
    // @param[in] degree - degree of the B-spline
    // @param[in] startingCondition - starting boundary condition
    // @param[in] endingCondition - ending boundary condition
    // @param[in] poles - original poles
    // @param[in] weights - optional weights for rational curves
    // @param[in] flatKnots - flat knot sequence
    // @param[out] newPoles - resulting poles
    // @param[out] errorStatus - error status of the operation
    static void
    movePolesToReachPointAndTangent(const double parameter, const Point& displacement, const Point& derivativeChange,
        const double tolerance, const int degree, const int startingCondition, const int endingCondition,
        const RangedArray<Point>& poles, const RangedArray<double>* weights, const RangedArray<double>& flatKnots,
        RangedArray<Point>& newPoles, int& errorStatus)
    {

        int numberOfPoles = poles.getLength();

        if (newPoles.getLength() != numberOfPoles) {
            throw InvalidBSplineException("BSplineCurveDeformation: the arrays of poles have different lengths");
        }
        double* displacementArray = (double*)&displacement;
        double* derivativeChangeArray = (double*)&derivativeChange;
        double* polesArray = (double*)&poles(poles.getLower());

        double* newPolesArray = (double*)&newPoles(newPoles.getLower());
        BSplineCurveDeformation::movePointAndTangent(parameter, _BSplineCurveTraits<Point>::getDimension(),
            displacementArray[0], derivativeChangeArray[0], tolerance, degree, startingCondition, endingCondition,
            polesArray[0], weights, flatKnots, newPolesArray[0], errorStatus);
    }
};

BSplineCurveDeformation::PoleShares::PoleShares(const double parameter, const int degree,
    const RangedArray<double>& flatKnots, const int numberOfPoles, const int firstPole, const int lastPole)
    : values(0, degree),
      firstFunction(0),
      numberOfFunctions(0),
      numberOfPoles(numberOfPoles),
      firstPole(firstPole),
      lastPole(lastPole),
      firstMain(-1),
      lastMain(-1)
{
    const int order = degree + 1;
    RangedArray2D<double> basis(values(0), 1, 1, 1, order);
    if (BSplineCurveAlgorithms::evaluateBSplineBasis(0, order, flatKnots, parameter, firstFunction, basis) != 0) {
        return;
    }
    numberOfFunctions = Math::min(order, numberOfPoles);
    int functionIndex;
    for (functionIndex = numberOfFunctions; functionIndex < order; functionIndex++) {
        values(functionIndex % numberOfPoles) += values(functionIndex);
    }

    double maximumValue = 0.0;
    for (functionIndex = 0; functionIndex < numberOfFunctions; functionIndex++) {
        if (isMovable(functionIndex) && values(functionIndex) > maximumValue) {
            firstMain = functionIndex;
            maximumValue = values(functionIndex);
        }
    }

    // two poles have the same influence if there is a symmetry
    lastMain = firstMain;
    const int nextFunction = firstMain + 1;
    if (!isEmpty() && nextFunction < numberOfFunctions && isMovable(nextFunction) &&
        fabs(values(nextFunction) - maximumValue) < 1.e-10) {
        lastMain = nextFunction;
    }
}

double
BSplineCurveDeformation::PoleShares::getDistance(const int function) const
{
    if (function < firstMain) {
        return firstMain - function;
    }
    return function > lastMain ? function - lastMain : 0.0;
}

int
BSplineCurveDeformation::PoleShares::getFirstMovedPole() const
{
    for (int functionIndex = 0; functionIndex < numberOfFunctions && !isEmpty(); functionIndex++) {
        if (isMovable(functionIndex)) {
            return getPole(functionIndex);
        }
    }
    return 0;
}

int
BSplineCurveDeformation::PoleShares::getLastMovedPole() const
{
    for (int functionIndex = numberOfFunctions - 1; functionIndex >= 0 && !isEmpty(); functionIndex--) {
        if (isMovable(functionIndex)) {
            return getPole(functionIndex);
        }
    }
    return 0;
}

void
BSplineCurveDeformation::movePoint(const double parameter, const Vector2Dd& displacement, const int firstPole,
    const int lastPole, const int degree, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& flatKnots, int& firstModifiedPole, int& lastModifiedPole,
    RangedArray<Vector2Dd>& newPoles)
{
    BSplineCurvePointMove<Vector2Dd>::movePolesToReachPoint(parameter, displacement, firstPole, lastPole,
        degree, poles, weights, flatKnots, firstModifiedPole, lastModifiedPole, newPoles);
}

void
BSplineCurveDeformation::movePointAndTangent(const double parameter, const Vector2Dd& displacement,
    const Vector2Dd& derivativeChange, const double tolerance, const int degree, const int startingCondition,
    const int endingCondition, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& flatKnots, RangedArray<Vector2Dd>& newPoles, int& errorStatus)
{
    BSplineCurvePointMove<Vector2Dd>::movePolesToReachPointAndTangent(parameter, displacement,
        derivativeChange, tolerance, degree, startingCondition, endingCondition, poles, weights, flatKnots, newPoles,
        errorStatus);
}

void
BSplineCurveDeformation::movePointAndTangent(const double parameter, const int poleDimension, double& displacement,
    double& derivativeChange, const double tolerance, const int degree, const int startingCondition,
    const int endingCondition, double& poles, const RangedArray<double>* weights, const RangedArray<double>& flatKnots,
    double& newPoles, int& errorStatus)
{
    int index;
    int otherIndex;

    double newParameter;
    double relativePosition;
    double endValue;
    double startValue;

    errorStatus = 0;
    double* weightsArray = NULL;
    if (weights != NULL) {
        weightsArray = (double*)(&weights->getFirst());
    }

    double* polesArray = &poles;
    double* newPolesArray = &newPoles;
    double* displacementArray = &displacement;
    double* derivativeChangeArray = &derivativeChange;
    int order = degree + 1;
    int numberOfKnots = flatKnots.getLength();
    int numberOfPoles = numberOfKnots - order;
    int conditions = startingCondition + endingCondition + 4;
    //
    // check validity of input data
    //
    if (startingCondition >= -1 && startingCondition <= degree && endingCondition >= -1 && endingCondition <= degree &&
        conditions <= numberOfPoles) {
        //
        // check the parameter is within bounds
        //
        int startIndex = flatKnots.getLower() + degree;
        int endIndex = flatKnots.getUpper() - degree;
        //
        //  check if there is enough room to move the poles
        //
        conditions = 1;
        if (startingCondition == -1) {
            conditions = conditions && (flatKnots(startIndex) <= parameter);
        } else {
            conditions = conditions && (flatKnots(startIndex) + tolerance < parameter);
        }
        if (endingCondition == -1) {
            conditions = conditions && (flatKnots(endIndex) >= parameter);
        } else {
            conditions = conditions && (flatKnots(endIndex) - tolerance > parameter);
        }

        if (conditions) {
            //
            // build 2 auxiliary functions
            //
            RangedArray<double> schoenbergPoints(1, numberOfPoles);
            RangedArray<double> firstFunction(1, numberOfPoles);
            RangedArray<double> secondFunction(1, numberOfPoles);

            BSplineKnotAlgorithms::buildSchoenbergPoints(degree, flatKnots, schoenbergPoints);
            startIndex = startingCondition + 2;
            endIndex = numberOfPoles - endingCondition - 1;
            BSplineKnotAlgorithms::locateParameter(
                schoenbergPoints, parameter, FALSE, startIndex, endIndex, index, newParameter, 0, 1);

            if (index == startIndex) {
                otherIndex = index + 1;
            } else if (index == endIndex) {
                otherIndex = index - 1;
            } else if (parameter - flatKnots(index) < flatKnots(index + 1) - parameter) {
                otherIndex = index - 1;
            } else {
                otherIndex = index + 1;
            }
            int exponent = 3;

            int firstMovablePole = startingCondition + 2;
            int lastMovablePole = numberOfPoles - endingCondition - 1;
            if (firstMovablePole == 1) {
                startValue = schoenbergPoints(numberOfPoles) - schoenbergPoints(1);
                startValue = schoenbergPoints(1) - startValue;
            } else {
                startValue = schoenbergPoints(firstMovablePole - 1);
            }
            if (lastMovablePole == numberOfPoles) {
                endValue = schoenbergPoints(numberOfPoles) - schoenbergPoints(1);
                endValue = schoenbergPoints(numberOfPoles) + endValue;
            } else {
                endValue = schoenbergPoints(lastMovablePole + 1);
            }

            int poleIndex;
            for (poleIndex = 1; poleIndex < firstMovablePole; poleIndex++) {
                firstFunction(poleIndex) = 0.e0;
                secondFunction(poleIndex) = 0.0e0;
            }

            for (poleIndex = lastMovablePole + 1; poleIndex <= numberOfPoles; poleIndex++) {
                firstFunction(poleIndex) = 0.e0;
                secondFunction(poleIndex) = 0.0e0;
            }
            double inverseDistance = 1.0e0 / (schoenbergPoints(index) - startValue);

            for (poleIndex = firstMovablePole; poleIndex <= index; poleIndex++) {
                relativePosition = schoenbergPoints(poleIndex) - startValue;
                relativePosition *= inverseDistance;
                firstFunction(poleIndex) = 1.0e0;

                for (int power = 0; power < exponent; power++) {
                    firstFunction(poleIndex) *= relativePosition;
                }
            }
            inverseDistance = 1.0e0 / (endValue - schoenbergPoints(index));

            for (poleIndex = index; poleIndex <= lastMovablePole; poleIndex++) {
                relativePosition = endValue - schoenbergPoints(poleIndex);
                relativePosition *= inverseDistance;
                firstFunction(poleIndex) = 1.0e0;

                for (int power = 0; power < exponent; power++) {
                    firstFunction(poleIndex) *= relativePosition;
                }
            }

            inverseDistance = 1.0e0 / (schoenbergPoints(otherIndex) - startValue);

            for (poleIndex = firstMovablePole; poleIndex <= otherIndex; poleIndex++) {
                relativePosition = schoenbergPoints(poleIndex) - startValue;
                relativePosition *= inverseDistance;
                secondFunction(poleIndex) = 1.0e0;

                for (int power = 0; power < exponent; power++) {
                    secondFunction(poleIndex) *= relativePosition;
                }
            }
            inverseDistance = 1.0e0 / (endValue - schoenbergPoints(otherIndex));

            for (poleIndex = otherIndex; poleIndex <= lastMovablePole; poleIndex++) {
                relativePosition = endValue - schoenbergPoints(poleIndex);
                relativePosition *= inverseDistance;
                secondFunction(poleIndex) = 1.0e0;

                for (int power = 0; power < exponent; power++) {
                    secondFunction(poleIndex) *= relativePosition;
                }
            }

            //
            //  compute the point and derivatives of both functions
            //
            double results[2][2];
            double weightsResults[2][2];
            int extrapolationModes[2];
            int derivativeRequest = 1;
            int dimension = 1;
            BOOLEAN periodic = FALSE;

            extrapolationModes[0] = degree;
            extrapolationModes[1] = degree;
            if (weights != NULL) {
                //
                // evaluate in homogenised form
                //
                BSplineCurveAlgorithms::evaluate(parameter, periodic, derivativeRequest, extrapolationModes[0], degree,
                    flatKnots, dimension, firstFunction(1), weightsArray[0], results[0][0], weightsResults[0][0]);

                BSplineCurveAlgorithms::evaluate(parameter, periodic, derivativeRequest, extrapolationModes[0], degree,
                    flatKnots, dimension, secondFunction(1), weightsArray[0], results[1][0], weightsResults[1][0]);
                //
                //  compute the rational derivatives values
                //

                for (int functionIndex = 0; functionIndex < 2; functionIndex++) {
                    RationalDerivatives::computeRationalDerivatives(
                        1, 1, results[functionIndex][0], weightsResults[functionIndex][0], results[functionIndex][0]);
                }
            } else {
                BSplineCurveAlgorithms::evaluate(
                    parameter, FALSE, 1, extrapolationModes[0], degree, flatKnots, 1, firstFunction(1), results[0][0]);

                BSplineCurveAlgorithms::evaluate(
                    parameter, FALSE, 1, extrapolationModes[0], degree, flatKnots, 1, secondFunction(1), results[1][0]);
            }
            // the inverse of the matrix of the results
            const double determinant = results[1][1] * results[0][0] - results[0][1] * results[1][0];
            if (fabs(determinant) <= Double::MIN_NORMAL) {
                throw InvalidBSplineException(
                    "BSplineCurveDeformation::movePointAndTangent() - matrix has zero determinant");
            }
            const double inverse = 1.0 / determinant;
            const double inverse00 = results[1][1] * inverse;
            const double inverse01 = -results[0][1] * inverse;
            const double inverse10 = -results[1][0] * inverse;
            const double inverse11 = results[0][0] * inverse;
            // Use RangedArray<double> for stack allocation (poleDimension is typically 2-4)
            RangedArray<double> firstCoefficients(0, poleDimension - 1);
            RangedArray<double> secondCoefficients(0, poleDimension - 1);

            for (int coordinate = 0; coordinate < poleDimension; coordinate++) {
                firstCoefficients(coordinate) =
                    inverse00 * displacementArray[coordinate] + inverse10 * derivativeChangeArray[coordinate];
                secondCoefficients(coordinate) =
                    inverse01 * displacementArray[coordinate] + inverse11 * derivativeChangeArray[coordinate];
            }
            index = 0;

            for (poleIndex = 0; poleIndex < numberOfPoles; poleIndex++) {

                for (int coordinate = 0; coordinate < poleDimension; coordinate++) {
                    newPolesArray[index] = polesArray[index];
                    newPolesArray[index] += firstFunction(poleIndex + 1) * firstCoefficients(coordinate);
                    newPolesArray[index] += secondFunction(poleIndex + 1) * secondCoefficients(coordinate);
                    index += 1;
                }
            }
        } else {
            errorStatus = 1;
        }
    } else {
        errorStatus = 2;
    }
}

void
BSplineCurveDeformation::movePoint(const double parameter, const Vector3Dd& displacement, const int firstPole,
    const int lastPole, const int degree, const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& flatKnots, int& firstModifiedPole, int& lastModifiedPole,
    RangedArray<Vector3Dd>& newPoles)
{
    BSplineCurvePointMove<Vector3Dd>::movePolesToReachPoint(parameter, displacement, firstPole, lastPole,
        degree, poles, weights, flatKnots, firstModifiedPole, lastModifiedPole, newPoles);
}

void
BSplineCurveDeformation::movePointAndTangent(const double parameter, const Vector3Dd& displacement,
    const Vector3Dd& derivativeChange, const double tolerance, const int degree, const int startingCondition,
    const int endingCondition, const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights,
    const RangedArray<double>& flatKnots, RangedArray<Vector3Dd>& newPoles, int& errorStatus)
{
    BSplineCurvePointMove<Vector3Dd>::movePolesToReachPointAndTangent(parameter, displacement,
        derivativeChange, tolerance, degree, startingCondition, endingCondition, poles, weights, flatKnots, newPoles,
        errorStatus);
}
