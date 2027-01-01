#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineSurfaceDeformation.h"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveDeformation.h"

// function : movePoint
// purpose  : Find the new poles which allows  an old point (with a
//           given  u and v as parameters) to reach a new position

void
BSplineSurfaceDeformation::movePoint(const double uParameter, const double vParameter, const Vector3Dd& displacement,
    const int uFirstPole, const int uLastPole, const int vFirstPole, const int vLastPole, const int uDegree,
    const int vDegree, const BOOLEAN rational, const RangedArray2D<Vector3Dd>& poles,
    const RangedArray2D<double>& weights, const RangedArray<double>& uFlatKnots, const RangedArray<double>& vFlatKnots,
    int& uFirstModifiedPole, int& uLastModifiedPole, int& vFirstModifiedPole, int& vLastModifiedPole,
    RangedArray2D<Vector3Dd>& newPoles)
{
    for (int row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
        for (int column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
            newPoles(row, column) = poles(row, column);
        }
    }

    typedef BSplineCurveDeformation::PoleShares PoleShares;
    const PoleShares uShares(uParameter, uDegree, uFlatKnots, poles.getNumberOfRows(), uFirstPole, uLastPole);
    const PoleShares vShares(vParameter, vDegree, vFlatKnots, poles.getNumberOfColumns(), vFirstPole, vLastPole);
    if (uShares.isEmpty() || vShares.isEmpty()) {
        uFirstModifiedPole = 0;
        uLastModifiedPole = 0;
        vFirstModifiedPole = 0;
        vLastModifiedPole = 0;
        return;
    }
    uFirstModifiedPole = uShares.getFirstMovedPole();
    uLastModifiedPole = uShares.getLastMovedPole();
    vFirstModifiedPole = vShares.getFirstMovedPole();
    vLastModifiedPole = vShares.getLastMovedPole();

    // compute the vector of displacement
    double distributedShare = 0.0;
    double totalWeight = 0.0;
    int uFunctionIndex;
    for (uFunctionIndex = 0; uFunctionIndex < uShares.getNumberOfFunctions(); uFunctionIndex++) {
        for (int vFunctionIndex = 0; vFunctionIndex < vShares.getNumberOfFunctions(); vFunctionIndex++) {
            double functionValue;
            if (rational) {
                functionValue = weights(uShares.getPole(uFunctionIndex), vShares.getPole(vFunctionIndex)) *
                    uShares.getValue(uFunctionIndex) * vShares.getValue(vFunctionIndex);
                totalWeight += functionValue;
            } else {
                functionValue = uShares.getValue(uFunctionIndex) * vShares.getValue(vFunctionIndex);
            }
            if (uShares.isMovable(uFunctionIndex) && vShares.isMovable(vFunctionIndex)) {
                distributedShare += 1. /
                    (uShares.getDistance(uFunctionIndex) + vShares.getDistance(vFunctionIndex) + 1.) * functionValue;
            }
        }
    }
    const double coefficient = rational ? totalWeight / distributedShare : 1. / distributedShare;

    // compute the new poles
    for (uFunctionIndex = 0; uFunctionIndex < uShares.getNumberOfFunctions(); uFunctionIndex++) {
        for (int vFunctionIndex = 0; vFunctionIndex < vShares.getNumberOfFunctions(); vFunctionIndex++) {
            if (uShares.isMovable(uFunctionIndex) && vShares.isMovable(vFunctionIndex)) {
                const double share =
                    coefficient / (uShares.getDistance(uFunctionIndex) + vShares.getDistance(vFunctionIndex) + 1.);
                const int row = uShares.getPole(uFunctionIndex);
                const int column = vShares.getPole(vFunctionIndex);
                newPoles(row, column) = poles(row, column).add(displacement.multiply(share));
            }
        }
    }
}
