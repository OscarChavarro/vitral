package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import vsdk.toolkit.common.dataStructures.RangedArray2D;
import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineCurveDeformation.PoleShares;

/**
 * Moves poles of a B-spline surface so that one of its points reaches a given position.
 *
 * It was part of the `BSplSLib` of OCCT.
 */
public class BSplineSurfaceDeformation
{
    /**
     * Find the new poles which allows an old point (with a
     * given u,v as parameters) to reach a new position
     * uFirstPole,uLastPole indicate the range of poles we can
     * move for U
     * (1, UNbPoles-1) or (2, UNbPoles) -> no constraint
     * for one side in U
     * (2, UNbPoles-1) -> the ends are enforced for U
     * don't enter (1,getNumberOfPoles) and (1,VNbPoles)
     * -> error: rigid move
     * if problem in BSplineBasis calculation, or if the poles
     * of the ranges have no influence on the point, no change
     * for the surface and
     * uFirstModifiedPole, vLastModifiedPole = 0
     * vFirstModifiedPole, vLastModifiedPole = 0
     * In a periodic direction the first index is greater than
     * the last one if the poles that move pass from the last
     * one to the first one
     */
    public static void movePoint(double uParameter, double vParameter, Vector3Dd displacement, int uFirstPole,
        int uLastPole, int vFirstPole, int vLastPole, int uDegree, int vDegree, boolean rational,
        RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights, RangedArrayOfDoubles uFlatKnots,
        RangedArrayOfDoubles vFlatKnots, int[] uFirstModifiedPole, int[] uLastModifiedPole, int[] vFirstModifiedPole,
        int[] vLastModifiedPole, RangedArray2D<Vector3Dd> newPoles)
    {
        for (int row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
            for (int column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                newPoles.setValue(row, column, poles.getValue(row, column));
            }
        }

        PoleShares uShares = new PoleShares(uParameter, uDegree, uFlatKnots, poles.getNumberOfRows(), uFirstPole,
            uLastPole);
        PoleShares vShares = new PoleShares(vParameter, vDegree, vFlatKnots, poles.getNumberOfColumns(), vFirstPole,
            vLastPole);
        if (uShares.isEmpty() || vShares.isEmpty()) {
            uFirstModifiedPole[0] = 0;
            uLastModifiedPole[0] = 0;
            vFirstModifiedPole[0] = 0;
            vLastModifiedPole[0] = 0;
            return;
        }
        uFirstModifiedPole[0] = uShares.getFirstMovedPole();
        uLastModifiedPole[0] = uShares.getLastMovedPole();
        vFirstModifiedPole[0] = vShares.getFirstMovedPole();
        vLastModifiedPole[0] = vShares.getLastMovedPole();

        // compute the vector of displacement
        double distributedShare = 0.0;
        double totalWeight = 0.0;
        for (int uFunctionIndex = 0; uFunctionIndex < uShares.getNumberOfFunctions(); uFunctionIndex++) {
            for (int vFunctionIndex = 0; vFunctionIndex < vShares.getNumberOfFunctions(); vFunctionIndex++) {
                double functionValue;
                if (rational) {
                    functionValue = weights.getValue(uShares.getPole(uFunctionIndex),
                        vShares.getPole(vFunctionIndex)) * uShares.getValue(uFunctionIndex) * vShares.getValue(
                        vFunctionIndex);
                    totalWeight += functionValue;
                } else {
                    functionValue = uShares.getValue(uFunctionIndex) * vShares.getValue(vFunctionIndex);
                }
                if (uShares.isMovable(uFunctionIndex) && vShares.isMovable(vFunctionIndex)) {
                    distributedShare += 1. / (uShares.getDistance(uFunctionIndex) + vShares.getDistance(
                        vFunctionIndex) + 1.) * functionValue;
                }
            }
        }
        double coefficient = rational ? totalWeight / distributedShare : 1. / distributedShare;

        // compute the new poles
        for (int uFunctionIndex = 0; uFunctionIndex < uShares.getNumberOfFunctions(); uFunctionIndex++) {
            for (int vFunctionIndex = 0; vFunctionIndex < vShares.getNumberOfFunctions(); vFunctionIndex++) {
                if (uShares.isMovable(uFunctionIndex) && vShares.isMovable(vFunctionIndex)) {
                    double share = coefficient / (uShares.getDistance(uFunctionIndex) + vShares.getDistance(
                        vFunctionIndex) + 1.);
                    int row = uShares.getPole(uFunctionIndex);
                    int column = vShares.getPole(vFunctionIndex);
                    newPoles.setValue(row, column, poles.getValue(row, column).add(displacement.multiply(share)));
                }
            }
        }
    }
}
