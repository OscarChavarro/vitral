// Created on: 1995-08-28
// Created by: Laurent BOURESCHE

#ifndef __POLYNOMIAL_ALGORITHMS__
#define __POLYNOMIAL_ALGORITHMS__

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * Basic operations with polynomials of one and two variables, and with the poles, weights and coefficients that define
 * them. It is the `PLib` of OCCT.
 * Note: weight arrays can be passed by pointer for
 * some functions so that NULL pointer is valid.
 * That means no weights passed.
 */
class PolynomialAlgorithms {
public:
    /** Greatest degree of the polynomials, and so of the B-spline curves and surfaces. */
    static constexpr int MAXIMUM_DEGREE = 25;

    /** Used as argument for a non rational functions */
    inline static RangedArray<double>* noWeights() { return nullptr; }

    /** Used as argument for a non rational functions */
    inline static RangedArray2D<double>* noSurfaceWeights() { return nullptr; }

    /** Copies in poleCoordinates the coordinates of the poles. */
    static void copyPolesToCoordinates(const RangedArray<Vector3Dd>& poles, RangedArray<double>& poleCoordinates);

    /** Copies in poleCoordinates the coordinates of the poles. */
    static void copyPolesToCoordinates(
        const RangedArray<Vector3Dd>& poles, const RangedArray<double>& weights, RangedArray<double>& poleCoordinates);

    /** Copies from poleCoordinates the coordinates of the poles. */
    static void copyCoordinatesToPoles(const RangedArray<double>& poleCoordinates, RangedArray<Vector3Dd>& poles);

    /** Copies from poleCoordinates the coordinates of the poles. */
    static void copyCoordinatesToPoles(
        const RangedArray<double>& poleCoordinates, RangedArray<Vector3Dd>& poles, RangedArray<double>& weights);

    /** Copies in poleCoordinates the coordinates of the poles. */
    static void copyPolesToCoordinates(const RangedArray<Vector2Dd>& poles, RangedArray<double>& poleCoordinates);

    /** Copies in poleCoordinates the coordinates of the poles. */
    static void copyPolesToCoordinates(
        const RangedArray<Vector2Dd>& poles, const RangedArray<double>& weights, RangedArray<double>& poleCoordinates);

    /** Copies from poleCoordinates the coordinates of the poles. */
    static void copyCoordinatesToPoles(const RangedArray<double>& poleCoordinates, RangedArray<Vector2Dd>& poles);

    /** Copies from poleCoordinates the coordinates of the poles. */
    static void copyCoordinatesToPoles(
        const RangedArray<double>& poleCoordinates, RangedArray<Vector2Dd>& poles, RangedArray<double>& weights);

    /** Returns the number of combinations of chosen elements from total ones. total should be <= MAXIMUM_DEGREE. */
    static double getBinomialCoefficient(const int total, const int chosen);

    /**
     * Performs Horner method with synthetic division for derivatives
     * parameter <U>, with <degree> and <dimension>.
     * polynomialCoefficients are stored in the following fashion
     * @code
     * c0(1)      c0(2) ....       c0(dimension)
     * c1(1)      c1(2) ....       c1(dimension)
     *
     * cDegree(1) cDegree(2) ....  cDegree(dimension)
     * @endcode
     * where the polynomial is defined as :
     * @code
     * 2                     degree
     * c0 + c1 X + c2 X  +  ....   cDegree X
     * @endcode
     * results stores the result in the following format
     * @code
     * f(1)             f(2)  ....     f(dimension)
     * (1)           (1)              (1)
     * f  (1)        f   (2) ....     f   (dimension)
     *
     * (derivativeRequest)            (derivativeRequest)
     * f  (1)                         f   (dimension)
     * @endcode
     * this just evaluates the point at parameter U
     *
     * Warning: <results> and <polynomialCoefficients> must be dimensioned properly
     */
    static void evaluatePolynomial(const double parameter, const int derivativeRequest, const int degree,
        const int dimension, const double& polynomialCoefficients, double& results);

    /** Same as above with DerivativeOrder = 0; */
    static void evaluatePolynomialWithoutDerivatives(const double parameter, const int degree, const int dimension,
        const int degreeDimension, const double& polynomialCoefficients, double& results);

    /**
     * Applies evalPolynomial twice to evaluate the derivative
     * of orders uDerivativeRequest in U, vDerivativeRequest in V
     * at parameters U,V
     *
     * polynomialCoefficients are stored in the following fashion
     * @code
     * c00(1)  ....       c00(dimension)
     * c10(1)  ....       c10(dimension)
     * ....
     * cm0(1)  ....       cm0(dimension)
     * ....
     * c01(1)  ....       c01(dimension)
     * c11(1)  ....       c11(dimension)
     * ....
     * cm1(1)  ....       cm1(dimension)
     * ....
     * c0n(1)  ....       c0n(dimension)
     * c1n(1)  ....       c1n(dimension)
     * ....
     * cmn(1)  ....       cmn(dimension)
     * @endcode
     * where the polynomial is defined as :
     * @code
     * 2                 m
     * c00 + c10 U + c20 U  +  ....  + cm0 U
     * 2                   m
     * + c01 V + c11 UV + c21 U V  +  ....  + cm1 U  V
     * n               m n
     * + .... + c0n V +  ....  + cmn U V
     * @endcode
     * with m = uDegree and n = vDegree
     *
     * results stores the result in the following format
     * @code
     * f(1)             f(2)  ....     f(dimension)
     * @endcode
     * Warning: <results> and <polynomialCoefficients> must be dimensioned properly
     */
    static void evaluateTwoVariablePolynomial(const double uParameter, const double vParameter,
        const int uDerivativeRequest, const int vDerivativeRequest, const int uDegree, const int vDegree,
        const int dimension, double& polynomialCoefficients, double& results);

    /**
     * Performs the Lagrange Interpolation of
     * given series of points with given parameters
     * with the requested derivative order
     * results will store things in the following format
     * with d = derivativeRequest
     * @code
     * [0],             [dimension-1]              : value
     * [dimension],     [dimension  + dimension-1] : first derivative
     *
     * [d *dimension],  [d*dimension + dimension-1]: dth   derivative
     * @endcode
     */
    static int evaluateLagrange(const double parameter, const int derivativeRequest, const int degree,
        const int dimension, double& values, double& parameters, double& results);
};

#endif
