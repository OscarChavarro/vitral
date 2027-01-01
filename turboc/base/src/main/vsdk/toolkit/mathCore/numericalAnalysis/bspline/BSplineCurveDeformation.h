#ifndef __B_SPLINE_CURVE_DEFORMATION__
#define __B_SPLINE_CURVE_DEFORMATION__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * Moves poles of a B-spline curve so that a point of it, or a point and its tangent, reaches a new value. The knots do not change.
 *
 * It was part of the `BSplCLib` of OCCT.
 */
class BSplineCurveDeformation {
public:
    /**
     * Share of a displacement that each pole takes when a point moves, along one direction of a curve or a surface.
     *
     * The functions of the basis that are not zero at the parameter are numbered from 0. Each one multiplies a different
     * pole: on a periodic basis the poles continue after the last one with the first one, and when there are fewer poles
     * than functions, the functions of the same pole are added.
     */
    class PoleShares {
    private:
        RangedArray<double> values;
        int firstFunction;
        int numberOfFunctions;
        int numberOfPoles;
        int firstPole;
        int lastPole;
        int firstMain;
        int lastMain;

    public:
        /** Poles start at 1; only the ones from firstPole to lastPole can move. */
        PoleShares(double parameter, int degree, const RangedArray<double>& flatKnots, int numberOfPoles, int firstPole,
            int lastPole);

        /** Tells if the poles that can move have no influence on the point, or the basis can not be evaluated. */
        BOOLEAN isEmpty() const { return firstMain < 0; }

        int getNumberOfFunctions() const { return numberOfFunctions; }

        double getValue(const int function) const { return values(function); }

        int getPole(const int function) const { return (firstFunction + function - 1) % numberOfPoles + 1; }

        BOOLEAN isMovable(const int function) const
        {
            const int poleIndex = getPole(function);
            return poleIndex >= firstPole && poleIndex <= lastPole;
        }

        /** Number of poles from this one to the ones with the greatest influence. */
        double getDistance(int function) const;

        /** Pole of the first function that can move, or 0. It is greater than the last one if they pass by the end of a period. */
        int getFirstMovedPole() const;

        /** Pole of the last function that can move, or 0. */
        int getLastMovedPole() const;
    };

    /**
     * Find the new poles which allows an old point (with a
     * given <u> as parameter) to reach a new position
     * firstPole and lastPole indicate the range of poles we can move
     * (1, getNumberOfPoles-1) or (2, getNumberOfPoles) -> no constraint for one side
     * don't enter (1,getNumberOfPoles) -> error: rigid move
     * (2, getNumberOfPoles-1) -> the ends are enforced
     * (3, getNumberOfPoles-2) -> the ends and the tangency are enforced
     * if Problem in BSplineBasis calculation, or if the poles of the range
     * have no influence on the point, no change for the curve
     * and firstModifiedPole, lastModifiedPole = 0
     * On a periodic curve firstModifiedPole is greater than lastModifiedPole if the
     * poles that move pass from the last one to the first one
     */
    static void movePoint(const double parameter, const Vector2Dd& displacement, const int firstPole,
        const int lastPole, const int degree, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& flatKnots, int& firstModifiedPole, int& lastModifiedPole,
        RangedArray<Vector2Dd>& newPoles);

    /**
     * Find the new poles which allows an old point (with a
     * given <u> as parameter) to reach a new position
     * firstPole and lastPole indicate the range of poles we can move
     * (1, getNumberOfPoles-1) or (2, getNumberOfPoles) -> no constraint for one side
     * don't enter (1,getNumberOfPoles) -> error: rigid move
     * (2, getNumberOfPoles-1) -> the ends are enforced
     * (3, getNumberOfPoles-2) -> the ends and the tangency are enforced
     * if Problem in BSplineBasis calculation, or if the poles of the range
     * have no influence on the point, no change for the curve
     * and firstModifiedPole, lastModifiedPole = 0
     * On a periodic curve firstModifiedPole is greater than lastModifiedPole if the
     * poles that move pass from the last one to the first one
     */
    static void movePoint(const double parameter, const Vector3Dd& displacement, const int firstPole,
        const int lastPole, const int degree, const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& flatKnots, int& firstModifiedPole, int& lastModifiedPole,
        RangedArray<Vector3Dd>& newPoles);

    /**
     * This is the dimension free version of the utility
     * U is the parameter must be within the first flatKnots and the
     * last flatKnots displacement is the amount the curve has to be moved
     * derivativeChange is the amount the derivative has to be moved.
     * displacement and derivativeChange must be array of dimension
     * poleDimension degree is the degree of the BSpline and the
     * flatKnots are the knots of the BSpline Starting Condition if =
     * -1 means the starting point of the curve can move
     * = 0 means the
     * starting point of the curve cannot move but tangent starting
     * point of the curve cannot move
     * = 1 means the starting point and tangents cannot move
     * = 2 means the starting point tangent and curvature cannot move
     * = ...
     * Same holds for endingCondition
     * poles are the poles of the curve
     * weights are the weights of the curve if not NULL
     * newPoles are the poles of the deformed curve
     * errorStatus will be 0 if no error happened
     * 1 if there are not enough knots/poles
     * the imposed conditions
     * The way to solve this problem is to add knots to the BSpline
     * If StartCondition = 1 and EndCondition = 1 then you need at least
     * 4 + 2 = 6 poles so for example to have a C1 cubic you will need
     * have at least 2 internal knots.
     */
    static void movePointAndTangent(const double parameter, const int poleDimension, double& displacement,
        double& derivativeChange, const double tolerance, const int degree, const int startingCondition,
        const int endingCondition, double& poles, const RangedArray<double>* weights,
        const RangedArray<double>& flatKnots, double& newPoles, int& errorStatus);

    /**
     * This is the dimension free version of the utility
     * U is the parameter must be within the first flatKnots and the
     * last flatKnots displacement is the amount the curve has to be moved
     * derivativeChange is the amount the derivative has to be moved.
     * displacement and derivativeChange must be array of dimension
     * poleDimension degree is the degree of the BSpline and the
     * flatKnots are the knots of the BSpline Starting Condition if =
     * -1 means the starting point of the curve can move
     * = 0 means the
     * starting point of the curve cannot move but tangent starting
     * point of the curve cannot move
     * = 1 means the starting point and tangents cannot move
     * = 2 means the starting point tangent and curvature cannot move
     * = ...
     * Same holds for endingCondition
     * poles are the poles of the curve
     * weights are the weights of the curve if not NULL
     * newPoles are the poles of the deformed curve
     * errorStatus will be 0 if no error happened
     * 1 if there are not enough knots/poles
     * the imposed conditions
     * The way to solve this problem is to add knots to the BSpline
     * If StartCondition = 1 and EndCondition = 1 then you need at least
     * 4 + 2 = 6 poles so for example to have a C1 cubic you will need
     * have at least 2 internal knots.
     */
    static void movePointAndTangent(const double parameter, const Vector3Dd& displacement,
        const Vector3Dd& derivativeChange, const double tolerance, const int degree, const int startingCondition,
        const int endingCondition, const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& flatKnots, RangedArray<Vector3Dd>& newPoles, int& errorStatus);

    /**
     * This is the dimension free version of the utility
     * U is the parameter must be within the first flatKnots and the
     * last flatKnots displacement is the amount the curve has to be moved
     * derivativeChange is the amount the derivative has to be moved.
     * displacement and derivativeChange must be array of dimension
     * poleDimension degree is the degree of the BSpline and the
     * flatKnots are the knots of the BSpline Starting Condition if =
     * -1 means the starting point of the curve can move
     * = 0 means the
     * starting point of the curve cannot move but tangent starting
     * point of the curve cannot move
     * = 1 means the starting point and tangents cannot move
     * = 2 means the starting point tangent and curvature cannot move
     * = ...
     * Same holds for endingCondition
     * poles are the poles of the curve
     * weights are the weights of the curve if not NULL
     * newPoles are the poles of the deformed curve
     * errorStatus will be 0 if no error happened
     * 1 if there are not enough knots/poles
     * the imposed conditions
     * The way to solve this problem is to add knots to the BSpline
     * If StartCondition = 1 and EndCondition = 1 then you need at least
     * 4 + 2 = 6 poles so for example to have a C1 cubic you will need
     * have at least 2 internal knots.
     */
    static void movePointAndTangent(const double parameter, const Vector2Dd& displacement,
        const Vector2Dd& derivativeChange, const double tolerance, const int degree, const int startingCondition,
        const int endingCondition, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& flatKnots, RangedArray<Vector2Dd>& newPoles, int& errorStatus);
};

#endif
