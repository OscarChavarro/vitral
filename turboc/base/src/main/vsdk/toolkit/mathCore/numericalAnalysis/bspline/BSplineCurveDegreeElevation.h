#ifndef __B_SPLINE_CURVE_DEGREE_ELEV__
#define __B_SPLINE_CURVE_DEGREE_ELEV__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * Raises the degree of a B-spline or Bezier curve without changing its shape.
 *
 * It was part of the `BSplCLib` of OCCT.
 */
class BSplineCurveDegreeElevation {
public:
    /**
     * Returns the number of knots of a curve with
     * multiplicities <multiplicities> after elevating the degree from
     * <degree> to <newDegree>. See the increaseDegree method
     * for more comments.
     */
    static int increaseDegreeCountKnots(
        const int degree, const int newDegree, const BOOLEAN periodic, const RangedArray<int>& multiplicities);

    static void increaseDegree(const int degree, const int newDegree, const BOOLEAN periodic, const int dimension,
        const RangedArray<double>& poles, const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
        RangedArray<double>& newPoles, RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities);

    static void increaseDegree(const int degree, const int newDegree, const BOOLEAN periodic,
        const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
        const RangedArray<int>& multiplicities, RangedArray<Vector3Dd>& newPoles, RangedArray<double>* newWeights,
        RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities);

    static void increaseDegree(const int degree, const int newDegree, const BOOLEAN periodic,
        const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
        const RangedArray<int>& multiplicities, RangedArray<Vector2Dd>& newPoles, RangedArray<double>* newWeights,
        RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities);

    static void increaseDegree(const int newDegree, const RangedArray<Vector3Dd>& poles,
        const RangedArray<double>* weights, RangedArray<Vector3Dd>& newPoles, RangedArray<double>* newWeights);

    /**
     * Increase the degree of a bspline (or bezier) curve
     * of the given dimension from degree to newDegree.
     *
     * The number of poles in the new curve is:
     * @code
     *   poles.getLength() + (newDegree - degree) * Number of spans
     * @endcode
     * Where the number of spans is:
     * @code
     *   getLastUKnotIndex(multiplicities) - getFirstUKnotIndex(multiplicities) + 1
     * @endcode
     * for a non-periodic curve, and
     * @code
     *   Knots.getLength() - 1
     * @endcode
     * for a periodic curve.
     *
     * The multiplicities of all knots are increased by the degree elevation.
     *
     * The new knots are usually the same knots with the
     * exception of a non-periodic curve with the first
     * and last multiplicity not equal to Degree+1 where
     * knots are removed form the start and the bottom
     * until the sum of the multiplicities is equal to
     * newDegree+1 at the knots corresponding to the
     * first and last parameters of the curve.
     *
     * Example: Suppose a curve of degree 3 starting
     * with following knots and multiplicities:
     * @code
     *   knot : 0.  1.  2.
     *   mult : 1   2   1
     * @endcode
     *
     * The FirstUKnot is 2.0 because the sum of multiplicities is
     * @code
     *   Degree+1 : 1 + 2 + 1 = 4 = 3 + 1
     * @endcode
     * i.e. the first parameter of the curve is 2.0 and
     * will still be 2.0 after degree elevation.
     * Let raise this curve to degree 4.
     * The multiplicities are increased by 2.
     *
     * They become 2 3 2.
     * But we need a sum of multiplicities of 5 at knot 2.
     * So the first knot is removed and the new knots are:
     * @code
     *   knot : 1.  2.
     *   mult : 3   2
     * @endcode
     * The multiplicity of the first knot may also be reduced if the sum is still too big.
     *
     * In the most common situations (periodic curve or curve with first
     * and last multiplicities equals to Degree+1) the knots are knot changes.
     *
     * The method increaseDegreeCountKnots can be used to compute the new number of knots.
     */
    static void increaseDegree(const int newDegree, const RangedArray<Vector2Dd>& poles,
        const RangedArray<double>* weights, RangedArray<Vector2Dd>& newPoles, RangedArray<double>* newWeights);
};

#endif
