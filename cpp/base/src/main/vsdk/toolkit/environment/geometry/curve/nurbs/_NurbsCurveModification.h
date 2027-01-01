#ifndef __NURBS_CURVE_MODIFICATION__
#define __NURBS_CURVE_MODIFICATION__

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveData.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * Changes the data of a NURBS curve: other knots, other degree, another origin or a part of the curve, without changing the shape
 * of what remains; and moves poles so that the curve goes through a point.
 *
 * The functions that can leave the curve as it was return false in that case.
 */
class _NurbsCurveModification {
public:
    /** Throws InvalidBSplineException if the degree is lower than the one of the curve, or too high. */
    static bool increaseDegree(_NurbsCurveData& curve, int degree);

    /**
     * Inserts knots, or increases the multiplicity of the ones that the curve has within the tolerance.
     * @param addMultiplicities the multiplicities are added to the ones that the knots have; otherwise they are the final ones
     */
    static bool insertKnots(_NurbsCurveData& curve, const RangedArray<double>& newKnots,
        const RangedArray<int>& newMultiplicities, double tolerance, bool addMultiplicities);

    /**
     * Reduces the multiplicity of a knot, and removes it if it is 0, when the curve moves less than the tolerance.
     * @param changed tells if the curve is another one
     * @return false if it was not possible
     */
    static bool removeKnot(_NurbsCurveData& curve, int knotIndex, int multiplicity, double tolerance, bool& changed);

    static void reverse(_NurbsCurveData& curve);

    /** Leaves only the part of the curve between two parameters, not periodic. */
    static void segment(_NurbsCurveData& curve, double firstParameter, double lastParameter, double tolerance);

    static void setPeriodic(_NurbsCurveData& curve);

    static bool setNotPeriodic(_NurbsCurveData& curve);

    /** Makes a periodic curve start at another one of its knots. */
    static void setOrigin(_NurbsCurveData& firstCopiedPole, int lastCopiedPole);

    /** Makes a periodic curve start at a parameter, where it inserts a knot if there is none within the tolerance. */
    static bool setOrigin(_NurbsCurveData& curve, double parameter, double tolerance);

    /**
     * Moves the point at u by a displacement, changing only the poles between two of them. The indices of the first and the last
     * poles that change are 0 if it was not possible.
     */
    static bool movePoint(_NurbsCurveData& curve, double parameter, const Vector3Dd& displacement, int firstPole,
        int lastPole, int& firstModifiedPole, int& lastModifiedPole);

    /**
     * Moves the point at u by a displacement, and changes the derivative there. The conditions are the number of derivatives that
     * do not change at each end, from -1.
     */
    static bool movePointAndTangent(_NurbsCurveData& curve, double parameter, const Vector3Dd& displacement,
        const Vector3Dd& derivativeChange, double tolerance, int startingCondition, int endingCondition,
        int& errorStatus);
};

#endif
