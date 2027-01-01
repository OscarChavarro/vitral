#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveParametricTolerance.h"

#include "java/lang/Double.h"

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

namespace {
// Computes the parametric tolerance corresponding to a 3D tolerance
// @param[in] poles - poles array
// @param[in] weights - optional weights for rational curves
// @param[in] numberOfPoles - number of poles
// @param[in] flatKnots - flat knot sequence
// @param[in] degree - degree of the B-spline
// @param[in] tolerance3D - 3D tolerance
// @param[out] uTolerance - computed parametric tolerance
template <typename Point, typename Vector, typename PointArray, int Dimension>
void
computeParametricToleranceOfPoints(const PointArray& poles, const RangedArray<double>* weights, const int numberOfPoles,
    const RangedArray<double>& flatKnots, const int degree, const double tolerance3D, double& uTolerance)
{
    double* polesArray = (double*)&poles(poles.getLower());
    BSplineCurveParametricTolerance::computeParametricTolerance(
        polesArray[0], Dimension, numberOfPoles, weights, flatKnots, degree, tolerance3D, uTolerance);
}
} // namespace

// Mathematical basis:
//                           d
//  Let C(t) = SUM      Ci Bi(t)  a Bspline curve of degree d
//	      i = 1,n
//  with nodes tj for j = 1,n+d+1
//
//
//         '                    C1 - Ci-1   d-1
//  Then C (t) = SUM     d *  ---------  Bi (t)
//   	          i = 2,n      ti+d - ti
//
//		            d-1
//  for the base of BSpline  Bi  (t) of degree d-1.
//
//  Consequently the upper bound of the norm of the derivative from C is :
//
//
//                        |  Ci - Ci-1  |
//          d *   Max     |  ---------  |
//	        i = 2,n |  ti+d - ti  |
//
//					N(t)
//  In the rational case set    C(t) = -----
//					D(t)
//
//
//  D(t) =  SUM    Di Bi(t)
//	  i=1,n
//
//  N(t) =  SUM   Di * Ci Bi(t)
//          i =1,n
//
//	    N'(t)  -    D'(t) C(t)
//   C'(t) = -----------------------
//	             D(t)
//
//
//   N'(t) - D'(t) C(t) =
//
//                     Di * (Ci - C(t)) - Di-1 * (Ci-1 - C(t))    d-1
//	SUM   d *   ---------------------------------------- * Bi  (t)  =
//        i=2,n                   ti+d   - ti
//
//
//                   Di * (Ci - Cj) - Di-1 * (Ci-1 - Cj)                d-1
// SUM   SUM     d * -----------------------------------  * Betaj(t) * Bi  (t)
// i=2,n j=1,n               ti+d  - ti
//
//
//
//                 Dj Bj(t)
//    Betaj(t) =   --------
//	           D(t)
//
//  Betaj(t) form a partition >= 0 of the entity with support
//  tj, tj+d+1. Consequently if Rj = {j-d, ....,  j+d+d+1}
//  obtain an upper bound of the derivative of C by taking :
//
//
//
//
//
//
//                         Di * (Ci - Cj) - Di-1 * (Ci-1 - Cj)
//   Max   Max       d  *  -----------------------------------
// j=1,n  i dans Rj                   ti+d  - ti
//
//
//               Min    Di
//              i =1,n
//
//
void
BSplineCurveParametricTolerance::computeParametricTolerance(const double& poles, const int dimension,
    const int numberOfPoles, const RangedArray<double>* weights, const RangedArray<double>& flatKnots, const int degree,
    const double tolerance3D, double& uTolerance)
{
    int poleIndex;
    int neighborCoordinateIndex;
    int coordinateIndex;
    int lower;
    int upper;
    int previousPoleIndex;
    int previousCoordinateIndex;
    int order = degree + 1;
    int neighborSpan = (degree << 1) + 1;
    double derivativeBound;
    double difference;
    double weight;
    double minimumWeight;
    double inverseKnotDistance;
    double poleX;
    double poleY;
    double poleZ;
    double previousPoleX;
    double previousPoleY;
    double previousPoleZ;
    double poleWeight;
    double previousPoleWeight;
    const double* knotArray = &flatKnots(flatKnots.getLower());
    const double* poleArray = &poles;
    double maximumDerivative = 0.0e0;
    int numberOfFunctions = flatKnots.getLength() - order;
    switch (dimension) {
        case 2: {
            if (weights != nullptr) {
                const double* weightArray = &(*weights)(weights->getLower());
                minimumWeight = weightArray[0];

                for (int weightIndex = 1; weightIndex < numberOfPoles; weightIndex++) {
                    weight = weightArray[weightIndex];
                    if (weight < minimumWeight) {
                        minimumWeight = weight;
                    }
                }

                for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                    poleIndex = functionIndex % numberOfPoles;
                    coordinateIndex = poleIndex << 1;
                    previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                    previousCoordinateIndex = previousPoleIndex << 1;
                    poleX = poleArray[coordinateIndex];
                    coordinateIndex++;
                    poleY = poleArray[coordinateIndex];
                    previousPoleX = poleArray[previousCoordinateIndex];
                    previousCoordinateIndex++;
                    previousPoleY = poleArray[previousCoordinateIndex];
                    poleWeight = weightArray[poleIndex];
                    previousPoleWeight = weightArray[previousPoleIndex];
                    inverseKnotDistance = knotArray[functionIndex + degree] - knotArray[functionIndex];
                    inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                    lower = functionIndex - order;
                    if (lower < 0) {
                        lower = 0;
                    }
                    upper = neighborSpan + functionIndex;
                    if (upper > numberOfFunctions) {
                        upper = numberOfFunctions;
                    }

                    for (int neighbor = lower; neighbor < upper; neighbor++) {
                        neighborCoordinateIndex = neighbor % numberOfPoles;
                        neighborCoordinateIndex = neighborCoordinateIndex << 1;
                        derivativeBound = 0.0e0;
                        difference = (((poleArray[neighborCoordinateIndex] - poleX) * poleWeight) -
                            ((poleArray[neighborCoordinateIndex] - previousPoleX) * previousPoleWeight));
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        neighborCoordinateIndex++;
                        difference = (((poleArray[neighborCoordinateIndex] - poleY) * poleWeight) -
                            ((poleArray[neighborCoordinateIndex] - previousPoleY) * previousPoleWeight));
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        derivativeBound *= inverseKnotDistance;
                        if (maximumDerivative < derivativeBound) {
                            maximumDerivative = derivativeBound;
                        }
                    }
                }
                maximumDerivative /= minimumWeight;
            } else {
                for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                    poleIndex = functionIndex % numberOfPoles;
                    poleIndex = poleIndex << 1;
                    previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                    previousPoleIndex = previousPoleIndex << 1;
                    inverseKnotDistance = knotArray[functionIndex + degree] - knotArray[functionIndex];
                    inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                    derivativeBound = 0.0e0;
                    difference = poleArray[poleIndex] - poleArray[previousPoleIndex];
                    if (difference < 0) {
                        difference = -difference;
                    }
                    derivativeBound += difference;
                    poleIndex++;
                    previousPoleIndex++;
                    difference = poleArray[poleIndex] - poleArray[previousPoleIndex];
                    if (difference < 0) {
                        difference = -difference;
                    }
                    derivativeBound += difference;
                    derivativeBound *= inverseKnotDistance;
                    if (maximumDerivative < derivativeBound) {
                        maximumDerivative = derivativeBound;
                    }
                }
            }
            break;
        }
        case 3: {
            if (weights != nullptr) {
                const double* weightArray = &(*weights)(weights->getLower());
                minimumWeight = weightArray[0];

                for (int weightIndex = 1; weightIndex < numberOfPoles; weightIndex++) {
                    weight = weightArray[weightIndex];
                    if (weight < minimumWeight) {
                        minimumWeight = weight;
                    }
                }

                for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                    poleIndex = functionIndex % numberOfPoles;
                    coordinateIndex = (poleIndex << 1) + poleIndex;
                    previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                    previousCoordinateIndex = (previousPoleIndex << 1) + previousPoleIndex;
                    poleX = poleArray[coordinateIndex];
                    coordinateIndex++;
                    poleY = poleArray[coordinateIndex];
                    coordinateIndex++;
                    poleZ = poleArray[coordinateIndex];
                    previousPoleX = poleArray[previousCoordinateIndex];
                    previousCoordinateIndex++;
                    previousPoleY = poleArray[previousCoordinateIndex];
                    previousCoordinateIndex++;
                    previousPoleZ = poleArray[previousCoordinateIndex];
                    poleWeight = weightArray[poleIndex];
                    previousPoleWeight = weightArray[previousPoleIndex];
                    inverseKnotDistance = knotArray[functionIndex + degree] - knotArray[functionIndex];
                    inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                    lower = functionIndex - order;
                    if (lower < 0) {
                        lower = 0;
                    }
                    upper = neighborSpan + functionIndex;
                    if (upper > numberOfFunctions) {
                        upper = numberOfFunctions;
                    }

                    for (int neighbor = lower; neighbor < upper; neighbor++) {
                        neighborCoordinateIndex = neighbor % numberOfPoles;
                        neighborCoordinateIndex = (neighborCoordinateIndex << 1) + neighborCoordinateIndex;
                        derivativeBound = 0.0e0;
                        difference = (((poleArray[neighborCoordinateIndex] - poleX) * poleWeight) -
                            ((poleArray[neighborCoordinateIndex] - previousPoleX) * previousPoleWeight));
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        neighborCoordinateIndex++;
                        difference = (((poleArray[neighborCoordinateIndex] - poleY) * poleWeight) -
                            ((poleArray[neighborCoordinateIndex] - previousPoleY) * previousPoleWeight));
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        neighborCoordinateIndex++;
                        difference = (((poleArray[neighborCoordinateIndex] - poleZ) * poleWeight) -
                            ((poleArray[neighborCoordinateIndex] - previousPoleZ) * previousPoleWeight));
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        derivativeBound *= inverseKnotDistance;
                        if (maximumDerivative < derivativeBound) {
                            maximumDerivative = derivativeBound;
                        }
                    }
                }
                maximumDerivative /= minimumWeight;
            } else {
                for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                    poleIndex = functionIndex % numberOfPoles;
                    poleIndex = (poleIndex << 1) + poleIndex;
                    previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                    previousPoleIndex = (previousPoleIndex << 1) + previousPoleIndex;
                    inverseKnotDistance = knotArray[functionIndex + degree] - knotArray[functionIndex];
                    inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                    derivativeBound = 0.0e0;
                    difference = poleArray[poleIndex] - poleArray[previousPoleIndex];
                    if (difference < 0) {
                        difference = -difference;
                    }
                    derivativeBound += difference;
                    poleIndex++;
                    previousPoleIndex++;
                    difference = poleArray[poleIndex] - poleArray[previousPoleIndex];
                    if (difference < 0) {
                        difference = -difference;
                    }
                    derivativeBound += difference;
                    poleIndex++;
                    previousPoleIndex++;
                    difference = poleArray[poleIndex] - poleArray[previousPoleIndex];
                    if (difference < 0) {
                        difference = -difference;
                    }
                    derivativeBound += difference;
                    derivativeBound *= inverseKnotDistance;
                    if (maximumDerivative < derivativeBound) {
                        maximumDerivative = derivativeBound;
                    }
                }
            }
            break;
        }
        case 4: {
            if (weights != nullptr) {
                const double* weightArray = &(*weights)(weights->getLower());
                minimumWeight = weightArray[0];

                for (int weightIndex = 1; weightIndex < numberOfPoles; weightIndex++) {
                    weight = weightArray[weightIndex];
                    if (weight < minimumWeight) {
                        minimumWeight = weight;
                    }
                }

                for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                    poleIndex = functionIndex % numberOfPoles;
                    coordinateIndex = poleIndex << 2;
                    previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                    previousCoordinateIndex = previousPoleIndex << 2;
                    poleX = poleArray[coordinateIndex];
                    coordinateIndex++;
                    poleY = poleArray[coordinateIndex];
                    coordinateIndex++;
                    poleZ = poleArray[coordinateIndex];
                    coordinateIndex++;
                    double poleW = poleArray[coordinateIndex];
                    previousPoleX = poleArray[previousCoordinateIndex];
                    previousCoordinateIndex++;
                    previousPoleY = poleArray[previousCoordinateIndex];
                    previousCoordinateIndex++;
                    previousPoleZ = poleArray[previousCoordinateIndex];
                    previousCoordinateIndex++;
                    double previousPoleW = poleArray[previousCoordinateIndex];
                    poleWeight = weightArray[poleIndex];
                    previousPoleWeight = weightArray[previousPoleIndex];
                    inverseKnotDistance = knotArray[functionIndex + degree] - knotArray[functionIndex];
                    inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                    lower = functionIndex - order;
                    if (lower < 0) {
                        lower = 0;
                    }
                    upper = neighborSpan + functionIndex;
                    if (upper > numberOfFunctions) {
                        upper = numberOfFunctions;
                    }

                    for (int neighbor = lower; neighbor < upper; neighbor++) {
                        neighborCoordinateIndex = neighbor % numberOfPoles;
                        neighborCoordinateIndex = neighborCoordinateIndex << 2;
                        derivativeBound = 0.0e0;
                        difference = (((poleArray[neighborCoordinateIndex] - poleX) * poleWeight) -
                            ((poleArray[neighborCoordinateIndex] - previousPoleX) * previousPoleWeight));
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        neighborCoordinateIndex++;
                        difference = (((poleArray[neighborCoordinateIndex] - poleY) * poleWeight) -
                            ((poleArray[neighborCoordinateIndex] - previousPoleY) * previousPoleWeight));
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        neighborCoordinateIndex++;
                        difference = (((poleArray[neighborCoordinateIndex] - poleZ) * poleWeight) -
                            ((poleArray[neighborCoordinateIndex] - previousPoleZ) * previousPoleWeight));
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        neighborCoordinateIndex++;
                        difference = (((poleArray[neighborCoordinateIndex] - poleW) * poleWeight) -
                            ((poleArray[neighborCoordinateIndex] - previousPoleW) * previousPoleWeight));
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        derivativeBound *= inverseKnotDistance;
                        if (maximumDerivative < derivativeBound) {
                            maximumDerivative = derivativeBound;
                        }
                    }
                }
                maximumDerivative /= minimumWeight;
            } else {
                for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                    poleIndex = functionIndex % numberOfPoles;
                    poleIndex = poleIndex << 2;
                    previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                    previousPoleIndex = previousPoleIndex << 2;
                    inverseKnotDistance = knotArray[functionIndex + degree] - knotArray[functionIndex];
                    inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                    derivativeBound = 0.0e0;
                    difference = poleArray[poleIndex] - poleArray[previousPoleIndex];
                    if (difference < 0) {
                        difference = -difference;
                    }
                    derivativeBound += difference;
                    poleIndex++;
                    previousPoleIndex++;
                    difference = poleArray[poleIndex] - poleArray[previousPoleIndex];
                    if (difference < 0) {
                        difference = -difference;
                    }
                    derivativeBound += difference;
                    poleIndex++;
                    previousPoleIndex++;
                    difference = poleArray[poleIndex] - poleArray[previousPoleIndex];
                    if (difference < 0) {
                        difference = -difference;
                    }
                    derivativeBound += difference;
                    poleIndex++;
                    previousPoleIndex++;
                    difference = poleArray[poleIndex] - poleArray[previousPoleIndex];
                    if (difference < 0) {
                        difference = -difference;
                    }
                    derivativeBound += difference;
                    derivativeBound *= inverseKnotDistance;
                    if (maximumDerivative < derivativeBound) {
                        maximumDerivative = derivativeBound;
                    }
                }
            }
            break;
        }
        default: {
            if (weights != nullptr) {
                const double* weightArray = &(*weights)(weights->getLower());
                minimumWeight = weightArray[0];

                for (int weightIndex = 1; weightIndex < numberOfPoles; weightIndex++) {
                    weight = weightArray[weightIndex];
                    if (weight < minimumWeight) {
                        minimumWeight = weight;
                    }
                }

                for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                    poleIndex = functionIndex % numberOfPoles;
                    coordinateIndex = poleIndex * dimension;
                    previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                    previousCoordinateIndex = previousPoleIndex * dimension;
                    poleWeight = weightArray[poleIndex];
                    previousPoleWeight = weightArray[previousPoleIndex];
                    inverseKnotDistance = knotArray[functionIndex + degree] - knotArray[functionIndex];
                    inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                    lower = functionIndex - order;
                    if (lower < 0) {
                        lower = 0;
                    }
                    upper = neighborSpan + functionIndex;
                    if (upper > numberOfFunctions) {
                        upper = numberOfFunctions;
                    }

                    for (int neighbor = lower; neighbor < upper; neighbor++) {
                        neighborCoordinateIndex = neighbor % numberOfPoles;
                        neighborCoordinateIndex *= dimension;
                        derivativeBound = 0.0e0;

                        for (int coordinate = 0; coordinate < dimension; coordinate++) {
                            difference = (((poleArray[neighborCoordinateIndex + coordinate] -
                                               poleArray[coordinateIndex + coordinate]) *
                                              poleWeight) -
                                ((poleArray[neighborCoordinateIndex + coordinate] -
                                     poleArray[previousCoordinateIndex + coordinate]) *
                                    previousPoleWeight));
                            if (difference < 0) {
                                difference = -difference;
                            }
                            derivativeBound += difference;
                        }
                        derivativeBound *= inverseKnotDistance;
                        if (maximumDerivative < derivativeBound) {
                            maximumDerivative = derivativeBound;
                        }
                    }
                }
                maximumDerivative /= minimumWeight;
            } else {
                for (int functionIndex = 1; functionIndex < numberOfFunctions; functionIndex++) {
                    poleIndex = functionIndex % numberOfPoles;
                    poleIndex *= dimension;
                    previousPoleIndex = (functionIndex - 1) % numberOfPoles;
                    previousPoleIndex *= dimension;
                    inverseKnotDistance = knotArray[functionIndex + degree] - knotArray[functionIndex];
                    inverseKnotDistance = 1.0e0 / inverseKnotDistance;
                    derivativeBound = 0.0e0;

                    for (int coordinate = 0; coordinate < dimension; coordinate++) {
                        difference = poleArray[poleIndex + coordinate] - poleArray[previousPoleIndex + coordinate];
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                    }
                    derivativeBound *= inverseKnotDistance;
                    if (maximumDerivative < derivativeBound) {
                        maximumDerivative = derivativeBound;
                    }
                }
            }
        }
    }
    maximumDerivative *= degree;
    if (maximumDerivative > java::Double::MIN_NORMAL) {
        uTolerance = tolerance3D / maximumDerivative;
    } else {
        uTolerance = tolerance3D / java::Double::MIN_NORMAL;
    }
}

void
BSplineCurveParametricTolerance::computeParametricTolerance(const RangedArray<Vector2Dd>& poles,
    const RangedArray<double>* weights, const int numberOfPoles, const RangedArray<double>& flatKnots, const int degree,
    const double tolerance3D, double& uTolerance)
{
    computeParametricToleranceOfPoints<Vector2Dd, Vector2Dd, RangedArray<Vector2Dd>, 2>(
        poles, weights, numberOfPoles, flatKnots, degree, tolerance3D, uTolerance);
}

void
BSplineCurveParametricTolerance::computeParametricTolerance(const RangedArray<Vector3Dd>& poles,
    const RangedArray<double>* weights, const int numberOfPoles, const RangedArray<double>& flatKnots, const int degree,
    const double tolerance3D, double& uTolerance)
{
    computeParametricToleranceOfPoints<Vector3Dd, Vector3Dd, RangedArray<Vector3Dd>, 3>(
        poles, weights, numberOfPoles, flatKnots, degree, tolerance3D, uTolerance);
}
