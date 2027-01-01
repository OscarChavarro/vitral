#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineSurfaceParametricTolerance.h"

#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"

// function : Resolution
// purpose  : this computes an estimate for the maximum of the
// partial derivatives both in U and in V
//
//
// The calculation resembles at the calculation of curves with
// additional index for the control point. Let Si,j be the
// control points for ls surface  and  Di,j  the weights.
// The checking of upper bounds for the partial derivatives
// will be omitted and Su is the next upper bound in the polynomial case :
//
//
//
//                        |  Si,j - Si-1,j  |
//          d *   Max     |  -------------  |
//                i = 2,n |     ti+d - ti   |
//                i=1.m
//
//
// and in the rational case :
//
//
//
//                         Di,j * (Si,j - Sk,j) - Di-1,j * (Si-1,j - Sk,j)
//   Max   Max       d  *  -----------------------------------------------
// k=1,n  i dans Rj                   ti+d  - ti
// j=1,m
//
//               Min    Di,j
//              i=1,n
//              j=1,m
//
//
//
// with Rj = {j-d, ....,  j+d+d+1}.
//
//

void
BSplineSurfaceParametricTolerance::computeParametricTolerance(const RangedArray2D<Vector3Dd>& poles,
    const RangedArray2D<double>* weights, const RangedArray<double>& uKnots, const RangedArray<double>& vKnots,
    const RangedArray<int>& uMultiplicities, const RangedArray<int>& vMultiplicities, const int uDegree,
    const int vDegree, const BOOLEAN uRational, const BOOLEAN vRational, const BOOLEAN uPeriodic,
    const BOOLEAN vPeriodic, const double tolerance3D, double& uTolerance, double& vTolerance)
{
    double difference;
    double derivativeBound;
    double minimumWeight = 0;
    double inverseKnotDistance;
    double maximumDerivative[2];

    maximumDerivative[0] = maximumDerivative[1] = 0.0e0;

    int mainPoleIndex;
    int crossPoleIndex;
    int firstNeighborPoleIndex;
    int secondNeighborPoleIndex;
    int previousPoleIndex;
    int upper[2];
    int lower[2];
    int polesLength[2];
    int numberOfFunctions[2];
    int numberOfFlatKnots[2];

    numberOfFlatKnots[0] = BSplineKnotAlgorithms::getKnotSequenceLength(uMultiplicities, uDegree, uPeriodic);
    numberOfFlatKnots[1] = BSplineKnotAlgorithms::getKnotSequenceLength(vMultiplicities, vDegree, vPeriodic);
    RangedArray<double> uFlatKnots(1, numberOfFlatKnots[0]);
    RangedArray<double> vFlatKnots(1, numberOfFlatKnots[1]);
    BSplineKnotAlgorithms::computeKnotSequence(uKnots, uMultiplicities, uDegree, uPeriodic, uFlatKnots);
    BSplineKnotAlgorithms::computeKnotSequence(vKnots, vMultiplicities, vDegree, vPeriodic, vFlatKnots);
    int rowLength = poles.getRowLength();
    int columnLength = poles.getColLength();
    if (uRational || vRational) {
        int numberOfWeights = rowLength * columnLength;
        const RangedArray2D<double>& weightGrid = *weights;
        const double* weightArray = &weightGrid(weightGrid.getLowerRow(), weightGrid.getLowerCol());
        minimumWeight = weightArray[0];

        for (int weightIndex = 1; weightIndex < numberOfWeights; weightIndex++) {
            double weight = weightArray[weightIndex];
            if (minimumWeight > weight) {
                minimumWeight = weight;
            }
        }
    }
    int uOrder = uDegree + 1;
    int vOrder = vDegree + 1;
    numberOfFunctions[0] = numberOfFlatKnots[0] - uOrder;
    numberOfFunctions[1] = numberOfFlatKnots[1] - vOrder;
    polesLength[0] = columnLength;
    polesLength[1] = rowLength;
    if (uRational) {
        int doubleUDegree = uDegree << 1;
        int doubleVDegree = vDegree << 1;

        for (int mainIndex = 2; mainIndex <= numberOfFunctions[0]; mainIndex++) {
            mainPoleIndex = (mainIndex - 1) % polesLength[0] + 1;
            previousPoleIndex = (mainIndex - 2) % polesLength[0] + 1;
            inverseKnotDistance = uFlatKnots(mainIndex + uDegree) - uFlatKnots(mainIndex);
            inverseKnotDistance = 1.0e0 / inverseKnotDistance;
            lower[0] = mainIndex - uOrder;
            if (lower[0] < 1) {
                lower[0] = 1;
            }
            upper[0] = mainIndex + doubleUDegree + 1;
            if (upper[0] > numberOfFunctions[0]) {
                upper[0] = numberOfFunctions[0];
            }

            for (int crossIndex = 1; crossIndex <= numberOfFunctions[1]; crossIndex++) {
                crossPoleIndex = (crossIndex - 1) % polesLength[1] + 1;
                lower[1] = crossIndex - vOrder;
                if (lower[1] < 1) {
                    lower[1] = 1;
                }
                upper[1] = crossIndex + doubleVDegree + 1;
                if (upper[1] > numberOfFunctions[1]) {
                    upper[1] = numberOfFunctions[1];
                }
                const Vector3Dd& pole = poles.getValue(mainPoleIndex, crossPoleIndex);
                double weight = weights->getValue(mainPoleIndex, crossPoleIndex);
                const Vector3Dd& previousPole = poles.getValue(previousPoleIndex, crossPoleIndex);
                double previousWeight = weights->getValue(previousPoleIndex, crossPoleIndex);
                double poleX = pole.x();
                double poleY = pole.y();
                double poleZ = pole.z();
                double previousPoleX = previousPole.x();
                double previousPoleY = previousPole.y();
                double previousPoleZ = previousPole.z();

                for (int firstNeighbor = lower[0]; firstNeighbor <= upper[0]; firstNeighbor++) {
                    firstNeighborPoleIndex = (firstNeighbor - 1) % polesLength[0] + 1;

                    for (int secondNeighbor = lower[1]; secondNeighbor <= upper[1]; secondNeighbor++) {
                        derivativeBound = 0.0e0;
                        secondNeighborPoleIndex = (secondNeighbor - 1) % polesLength[1] + 1;
                        const Vector3Dd& neighborPole = poles.getValue(firstNeighborPoleIndex, secondNeighborPoleIndex);
                        double neighborX = neighborPole.x();
                        double neighborY = neighborPole.y();
                        double neighborZ = neighborPole.z();
                        difference = (neighborX - poleX) * weight;
                        difference -= (neighborX - previousPoleX) * previousWeight;
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        difference = (neighborY - poleY) * weight;
                        difference -= (neighborY - previousPoleY) * previousWeight;
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        difference = (neighborZ - poleZ) * weight;
                        difference -= (neighborZ - previousPoleZ) * previousWeight;
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        derivativeBound *= inverseKnotDistance;
                        if (maximumDerivative[0] < derivativeBound) {
                            maximumDerivative[0] = derivativeBound;
                        }
                    }
                }
            }
        }
        maximumDerivative[0] /= minimumWeight;
    } else {
        for (int mainIndex = 2; mainIndex <= numberOfFunctions[0]; mainIndex++) {
            mainPoleIndex = (mainIndex - 1) % polesLength[0] + 1;
            previousPoleIndex = (mainIndex - 2) % polesLength[0] + 1;
            inverseKnotDistance = uFlatKnots(mainIndex + uDegree) - uFlatKnots(mainIndex);
            inverseKnotDistance = 1.0e0 / inverseKnotDistance;

            for (int crossIndex = 1; crossIndex <= numberOfFunctions[1]; crossIndex++) {
                crossPoleIndex = (crossIndex - 1) % polesLength[1] + 1;
                derivativeBound = 0.0e0;
                const Vector3Dd& pole = poles.getValue(mainPoleIndex, crossPoleIndex);
                const Vector3Dd& previousPole = poles.getValue(previousPoleIndex, crossPoleIndex);
                difference = pole.x() - previousPole.x();
                if (difference < 0) {
                    difference = -difference;
                }
                derivativeBound += difference;
                difference = pole.y() - previousPole.y();
                if (difference < 0) {
                    difference = -difference;
                }
                derivativeBound += difference;
                difference = pole.z() - previousPole.z();
                if (difference < 0) {
                    difference = -difference;
                }
                derivativeBound += difference;
                derivativeBound *= inverseKnotDistance;
                if (maximumDerivative[0] < derivativeBound) {
                    maximumDerivative[0] = derivativeBound;
                }
            }
        }
    }
    maximumDerivative[0] *= uDegree;
    if (vRational) {
        int doubleUDegree = uDegree << 1;
        int doubleVDegree = vDegree << 1;

        for (int mainIndex = 2; mainIndex <= numberOfFunctions[1]; mainIndex++) {
            mainPoleIndex = (mainIndex - 1) % polesLength[1] + 1;
            previousPoleIndex = (mainIndex - 2) % polesLength[1] + 1;
            inverseKnotDistance = vFlatKnots(mainIndex + vDegree) - vFlatKnots(mainIndex);
            inverseKnotDistance = 1.0e0 / inverseKnotDistance;
            lower[0] = mainIndex - vOrder;
            if (lower[0] < 1) {
                lower[0] = 1;
            }
            upper[0] = mainIndex + doubleVDegree + 1;
            if (upper[0] > numberOfFunctions[1]) {
                upper[0] = numberOfFunctions[1];
            }

            for (int crossIndex = 1; crossIndex <= numberOfFunctions[0]; crossIndex++) {
                crossPoleIndex = (crossIndex - 1) % polesLength[0] + 1;
                lower[1] = crossIndex - uOrder;
                if (lower[1] < 1) {
                    lower[1] = 1;
                }
                upper[1] = crossIndex + doubleUDegree + 1;
                if (upper[1] > numberOfFunctions[0]) {
                    upper[1] = numberOfFunctions[0];
                }
                const Vector3Dd& pole = poles.getValue(crossPoleIndex, mainPoleIndex);
                double weight = weights->getValue(crossPoleIndex, mainPoleIndex);
                const Vector3Dd& previousPole = poles.getValue(crossPoleIndex, previousPoleIndex);
                double previousWeight = weights->getValue(crossPoleIndex, previousPoleIndex);
                double poleX = pole.x();
                double poleY = pole.y();
                double poleZ = pole.z();
                double previousPoleX = previousPole.x();
                double previousPoleY = previousPole.y();
                double previousPoleZ = previousPole.z();

                for (int firstNeighbor = lower[0]; firstNeighbor <= upper[0]; firstNeighbor++) {
                    firstNeighborPoleIndex = (firstNeighbor - 1) % polesLength[1] + 1;

                    for (int secondNeighbor = lower[1]; secondNeighbor <= upper[1]; secondNeighbor++) {
                        derivativeBound = 0.0e0;
                        secondNeighborPoleIndex = (secondNeighbor - 1) % polesLength[0] + 1;
                        const Vector3Dd& neighborPole = poles.getValue(secondNeighborPoleIndex, firstNeighborPoleIndex);
                        double neighborX = neighborPole.x();
                        double neighborY = neighborPole.y();
                        double neighborZ = neighborPole.z();
                        difference = (neighborX - poleX) * weight;
                        difference -= (neighborX - previousPoleX) * previousWeight;
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        difference = (neighborY - poleY) * weight;
                        difference -= (neighborY - previousPoleY) * previousWeight;
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        difference = (neighborZ - poleZ) * weight;
                        difference -= (neighborZ - previousPoleZ) * previousWeight;
                        if (difference < 0) {
                            difference = -difference;
                        }
                        derivativeBound += difference;
                        derivativeBound *= inverseKnotDistance;
                        if (maximumDerivative[1] < derivativeBound) {
                            maximumDerivative[1] = derivativeBound;
                        }
                    }
                }
            }
        }
        maximumDerivative[1] /= minimumWeight;
    } else {
        for (int mainIndex = 2; mainIndex <= numberOfFunctions[1]; mainIndex++) {
            mainPoleIndex = (mainIndex - 1) % polesLength[1] + 1;
            previousPoleIndex = (mainIndex - 2) % polesLength[1] + 1;
            inverseKnotDistance = vFlatKnots(mainIndex + vDegree) - vFlatKnots(mainIndex);
            inverseKnotDistance = 1.0e0 / inverseKnotDistance;

            for (int crossIndex = 1; crossIndex <= numberOfFunctions[0]; crossIndex++) {
                crossPoleIndex = (crossIndex - 1) % polesLength[0] + 1;
                derivativeBound = 0.0e0;
                const Vector3Dd& pole = poles.getValue(crossPoleIndex, mainPoleIndex);
                const Vector3Dd& previousPole = poles.getValue(crossPoleIndex, previousPoleIndex);
                difference = pole.x() - previousPole.x();
                if (difference < 0) {
                    difference = -difference;
                }
                derivativeBound += difference;
                difference = pole.y() - previousPole.y();
                if (difference < 0) {
                    difference = -difference;
                }
                derivativeBound += difference;
                difference = pole.z() - previousPole.z();
                if (difference < 0) {
                    difference = -difference;
                }
                derivativeBound += difference;
                derivativeBound *= inverseKnotDistance;
                if (maximumDerivative[1] < derivativeBound) {
                    maximumDerivative[1] = derivativeBound;
                }
            }
        }
    }
    maximumDerivative[1] *= vDegree;
    maximumDerivative[0] *= M_SQRT2;
    maximumDerivative[1] *= M_SQRT2;
    if (maximumDerivative[0] && maximumDerivative[1]) {
        uTolerance = tolerance3D / maximumDerivative[0];
        vTolerance = tolerance3D / maximumDerivative[1];
    } else {
        uTolerance = vTolerance = 0.0;
    }
}
