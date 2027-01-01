#ifndef __RATIONAL_DERIVATIVES__
#define __RATIONAL_DERIVATIVES__

#include "vsdk/toolkit/common/VSDK.h"

/**
 * Computes the derivatives of a quotient of functions from the ones of its numerator and its denominator. It is what a rational
 * curve needs after the evaluation of its homogeneous coordinates.
 *
 * It was part of the `PLib` of OCCT.
 */
class RationalDerivatives {
public:
    /**
     * Computes derivativeRequest derivatives of a ratio at
     * of a BSpline function of degree <Degree>
     * dimension <dimension>.
     *
     * <polesDerivatives> is an array containing the values
     * of the input derivatives from 0 to <derivativeRequest>
     * For orders higher than <Degree> the input
     * derivatives are assumed to be 0.
     *
     * Content of <PoleasDerivatives> :
     *
     * x(1),x(2),...,x(dimension)
     * x'(1),x'(2),...,x'(dimension)
     * x''(1),x''(2),...,x''(dimension)
     *
     * weightsDerivatives is an array that contains derivatives
     * from 0 to <derivativeRequest>
     * After returning from the routine the array
     * computeRationalDerivatives contains the following
     * x(1)/w , x(2)/w ,  ...
     * x(1)/w , x(2)/w ,  ... derivated once
     * x(1)/w , x(2)/w ,  ... twice
     * x(1)/w , x(2)/w ,  ... derivated <derivativeRequest> times
     *
     * The array computeRationalDerivatives and polesDerivatives
     * can be same since the overwrite is non destructive within
     * the algorithm
     *
     * Warning: <rationalDerivatives> must be dimensioned properly.
     */
    static void computeRationalDerivatives(const int derivativeRequest, const int dimension, double& polesDerivatives,
        double& weightsDerivatives, double& rationalDerivatives);

    /**
     * Computes the derivatives of a ratio at order
     * <N> in dimension <dimension>.
     *
     * <ders> is an array containing the values of the
     * input derivatives from 0 to Math::min(<N>,<degree>).
     * For orders higher than <degree> the inputcd /s2d1/BMDL/
     * derivatives are assumed to be 0.
     *
     * Content of <ders>:
     *
     * x(1),x(2),...,x(dimension),w
     * x'(1),x'(2),...,x'(dimension),w'
     * x''(1),x''(2),...,x''(dimension),w''
     *
     * If <all> is false, only the derivative at order
     * <N> is computed. <rationalDerivatives> is an array of length
     * dimension which will contain the result:
     *
     * x(1)/w , x(2)/w ,  ... derivated <N> times
     *
     * If <all> is true all the derivatives up to order
     * <N> are computed. <rationalDerivatives> is an array of length
     * dimension * (N+1) which will contains:
     *
     * x(1)/w , x(2)/w ,  ...
     * x(1)/w , x(2)/w ,  ... derivated <1> times
     * x(1)/w , x(2)/w ,  ... derivated <2> times
     * ...
     * x(1)/w , x(2)/w ,  ... derivated <N> times
     *
     * Warning: <rationalDerivatives> must be dimensioned properly.
     */
    static void computeRationalDerivative(const int degree, const int derivativeRequest, const int dimension,
        double& homogeneousDerivatives, double& rationalDerivatives, const BOOLEAN all = TRUE);
};

#endif
