// Created on: 1991-08-09
// Created by: Jean Claude VAUTHIER

#ifndef __B_SPLINE_CURVE_ALGORITHMS__
#define __B_SPLINE_CURVE_ALGORITHMS__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialAlgorithms.h"

/**
 * Evaluation of the B-spline curves: points, derivatives and basis functions, over arrays of poles, weights and knots.
 *
 * It is the part of the `BSplCLib` of OCCT that evaluates. The others are BSplineKnotAlgorithms (knots and multiplicities),
 * BSplineCurveKnotModification, BSplineCurveDegreeElevation, BSplineCurveDeformation and
 * BSplineCurveParametricTolerance. All of them have the same conventions, which are described here.
 *
 * * Multi-Dimensions spline methods. BSpline methods where
 * poles have an arbitrary number of dimensions. They divides
 * in two groups:
 *
 * - Global methods modifying the whole set of poles. The
 * poles are described by an array of Reals and a
 * Dimension. Example: Inserting knots.
 *
 * - Local methods computing points and derivatives. The
 * poles are described by a pointer on a local array of
 * Reals and a Dimension. The local array is modified.
 *
 * * 2D and 3D spline curves methods.
 *
 * Methods for 2d and 3d BSplines curves rational or not
 * rational.
 *
 * Those methods have the following structure:
 *
 * - They extract the pole information in a working array.
 *
 * - They process the working array with the multi-
 * dimension methods. (for example a 3d rational curve
 * is processed as a 4 dimension curve).
 *
 * - They get back the result in the original dimension.
 *
 * The methods of surfaces, in BSplineSurfaceAlgorithms, have the same structure and use this class.
 *
 * In the following list of methods the 2d and 3d curve
 * methods will be described with the corresponding
 * multi-dimension method.
 *
 * The 3d or 2d B-spline curve is defined with:
 *
 * . its control points : RangedArray<Vector3Dd>(2d)        Poles
 * . its weights        : RangedArray<double>          Weights
 * . its knots          : RangedArray<double>          Knots
 * . its multiplicities : RangedArray<int>       multiplicities
 * . its degree         : int              Degree
 * . its periodicity    : bool              Periodic
 *
 * Warnings :
 * The bounds of Poles and Weights should be the same.
 * The bounds of Knots and multiplicities should be the same.
 *
 * Note: weight and multiplicity arrays can be passed by pointer for
 * some functions so that NULL pointer is valid.
 * That means no weights/no multiplicities passed.
 *
 * No weights (BSplineCurveAlgorithms::noWeights()) means the curve is non rational.
 * No multiplicities (BSplineKnotAlgorithms::noMultiplicities()) means the knots are "flat" knots.
 *
 * KeyWords :
 * B-spline curve, Functions, Library
 *
 * References:
 * - [BOHM1984] Bohm, W., Farin, G., Kahmann, J. "A survey of curve and surface
 *   methods in CAGD". Computer Aided Geometric Design 1(1), 1984, pp. 1-60.
 * - [BOEH1988] Boehm, W. "On de Boor-like algorithms and blossoming". Computer
 *   Aided Geometric Design 5(1), 1988, pp. 71-79.
 * - [GOLD1990] Goldman, R. "Blossoming and knot insertion algorithms for B-spline
 *   curves". Computer Aided Geometric Design 7(1-4), 1990, pp. 69-81.
 * - [GIAUnd] Giaume, H. "Modelisation des surfaces en CAO". Peugeot SA, no date.
 * - [FARInd] Farin, G. "Curves and Surfaces for Computer Aided Geometric Design: A
 *   Practical Guide". Academic Press (the original comment gives no edition).
 */
class BSplineCurveAlgorithms {
public:
    /**
     * Reverses the array of poles. last is the index of
     * the new first pole. On a non periodic curve last
     * is poles.getUpper(). On a periodic curve last is
     *
     * (number of flat knots - degree - 1)
     *
     * or
     *
     * (sum of multiplicities(but for the last) + degree - 1)
     */
    static void reverse(RangedArray<Vector3Dd>& poles, const int last);

    /** Reverses the array of poles. */
    static void reverse(RangedArray<Vector2Dd>& poles, const int last);

    /** Reverses the array of poles. */
    static void reverse(RangedArray<double>& weights, const int last);

    /**
     * Returns False if all the weights of the array <weights>
     * between I1 an I2 are identic. epsilon is used for
     * comparing weights. If epsilon is 0. the epsilon of the
     * first weight is used.
     */
    static BOOLEAN isRational(
        const RangedArray<double>& weights, const int firstIndex, const int lastIndex, const double epsilon = 0.0);

    /** returns the degree maxima for a BSplineCurve. */
    static int getMaximumDegree();

    /**
     * Perform the De Boor algorithm to evaluate a point at
     * parameter <U>, with <degree> and <dimension>.
     *
     * poles is an array of Reals of size
     *
     * <dimension> * <degree>+1
     *
     * Containing the poles. At the end <poles> contains
     * the current point.
     */
    static void evaluate(const double parameter, const int degree, double& knots, const int dimension, double& poles);

    /**
     * Computes the poles of the BSpline giving the
     * derivatives of order <order>.
     *
     * The formula for the first order is
     *
     * newPole(i) = degree * (pole(i+1) - pole(i)) /
     * (knots(i+degree+1) - knots(i+1))
     *
     * This formula is repeated (degree is decremented at
     * each step).
     */
    static void computePolesOfDerivative(
        const int degree, double& knots, const int dimension, const int length, const int order, double& poles);

    /**
     * Evaluates the value and derivatives at U from the local B-spline basis.
     * @param[in] poleIndex parameter on the local knot span
     * @param[in] coordinate polynomial degree
     * @param[in] derivativeRequest highest derivative order; orders above degree are ignored
     * @param[in] knots first element of the local flat knot array of 2 * degree values
     * @param[in] dimension number of coordinates per pole
     * @param[in,out] poles first element of (degree + 1) * dimension coordinates;
     * replaced by the point followed by derivatives up to min(N, degree)
     * @throws InvalidBSplineException if the local knot span cannot be evaluated
     */
    static void evaluateDerivativesWithBohmAlgorithm(const double parameter, const int degree,
        const int derivativeRequest, double& knots, const int dimension, double& poles);

    /** Used as argument for a non rational curve. */
    static RangedArray<double>* noWeights();

    static void buildEvaluationPoles(const int degree, const int index, const RangedArray<double>& poles,
        const RangedArray<double>* weights, double& localPoles);

    static void computePoint(const double parameter, const int index, const int degree, const BOOLEAN periodic,
        const RangedArray<double>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
        const RangedArray<int>* multiplicities, double& point);

    static void computePoint(const double parameter, const int index, const int degree, const BOOLEAN periodic,
        const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
        const RangedArray<int>* multiplicities, Vector3Dd& point);

    static void computePoint(const double parameter, const int index, const int degree, const BOOLEAN periodic,
        const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
        const RangedArray<int>* multiplicities, Vector2Dd& point);

    static void computePoint(const double parameter, const RangedArray<Vector3Dd>& poles,
        const RangedArray<double>* weights, Vector3Dd& point);

    static void computePoint(const double parameter, const RangedArray<Vector2Dd>& poles,
        const RangedArray<double>* weights, Vector2Dd& point);

    static void computeUpToFirstDerivative(const double parameter, const int index, const int degree,
        const BOOLEAN periodic, const RangedArray<double>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, double& point,
        double& firstDerivative);

    static void computeUpToFirstDerivative(const double parameter, const int index, const int degree,
        const BOOLEAN periodic, const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector3Dd& point,
        Vector3Dd& firstDerivative);

    static void computeUpToFirstDerivative(const double parameter, const int index, const int degree,
        const BOOLEAN periodic, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector2Dd& point,
        Vector2Dd& firstDerivative);

    static void computeUpToFirstDerivative(const double parameter, const RangedArray<Vector3Dd>& poles,
        const RangedArray<double>* weights, Vector3Dd& point, Vector3Dd& firstDerivative);

    static void computeUpToFirstDerivative(const double parameter, const RangedArray<Vector2Dd>& poles,
        const RangedArray<double>* weights, Vector2Dd& point, Vector2Dd& firstDerivative);

    static void computeUpToSecondDerivative(const double parameter, const int index, const int degree,
        const BOOLEAN periodic, const RangedArray<double>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, double& point,
        double& firstDerivative, double& secondDerivative);

    static void computeUpToSecondDerivative(const double parameter, const int index, const int degree,
        const BOOLEAN periodic, const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector3Dd& point,
        Vector3Dd& firstDerivative, Vector3Dd& secondDerivative);

    static void computeUpToSecondDerivative(const double parameter, const int index, const int degree,
        const BOOLEAN periodic, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector2Dd& point,
        Vector2Dd& firstDerivative, Vector2Dd& secondDerivative);

    static void computeUpToSecondDerivative(const double parameter, const RangedArray<Vector3Dd>& poles,
        const RangedArray<double>* weights, Vector3Dd& point, Vector3Dd& firstDerivative, Vector3Dd& secondDerivative);

    static void computeUpToSecondDerivative(const double parameter, const RangedArray<Vector2Dd>& poles,
        const RangedArray<double>* weights, Vector2Dd& point, Vector2Dd& firstDerivative, Vector2Dd& secondDerivative);

    static void computeUpToThirdDerivative(const double parameter, const int index, const int degree,
        const BOOLEAN periodic, const RangedArray<double>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, double& point,
        double& firstDerivative, double& secondDerivative, double& thirdDerivative);

    static void computeUpToThirdDerivative(const double parameter, const int index, const int degree,
        const BOOLEAN periodic, const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector3Dd& point,
        Vector3Dd& firstDerivative, Vector3Dd& secondDerivative, Vector3Dd& thirdDerivative);

    static void computeUpToThirdDerivative(const double parameter, const int index, const int degree,
        const BOOLEAN periodic, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector2Dd& point,
        Vector2Dd& firstDerivative, Vector2Dd& secondDerivative, Vector2Dd& thirdDerivative);

    static void computeUpToThirdDerivative(const double parameter, const RangedArray<Vector3Dd>& poles,
        const RangedArray<double>* weights, Vector3Dd& point, Vector3Dd& firstDerivative, Vector3Dd& secondDerivative,
        Vector3Dd& thirdDerivative);

    static void computeUpToThirdDerivative(const double parameter, const RangedArray<Vector2Dd>& poles,
        const RangedArray<double>* weights, Vector2Dd& point, Vector2Dd& firstDerivative, Vector2Dd& secondDerivative,
        Vector2Dd& thirdDerivative);

    static void computeDerivative(const double parameter, const int derivativeOrder, const int index, const int degree,
        const BOOLEAN periodic, const RangedArray<double>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, double& derivative);

    static void computeDerivative(const double parameter, const int derivativeOrder, const int index, const int degree,
        const BOOLEAN periodic, const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector3Dd& derivative);

    static void computeDerivative(const double parameter, const int derivativeOrder, const int index, const int degree,
        const BOOLEAN periodic, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
        const RangedArray<double>& knots, const RangedArray<int>* multiplicities, Vector2Dd& derivative);

    /**
     * The above functions compute values and
     * derivatives in the following situations:
     *
     * * 3D, 2D and 1D
     *
     * * Rational or not Rational.
     *
     * * Knots and multiplicities or "flat knots" without
     * multiplicities.
     *
     * * The <Index> is the localization of the
     * parameter in the knot sequence. If <Index> is out
     * of range the correct value will be searched.
     *
     * VERY IMPORTANT!!!
     * USE BSplineCurveAlgorithms::noWeights() as Weights argument for non
     * rational curves computations.
     */

    /**
     * This evaluates the Bspline Basis at a
     * given parameter up to the
     * requested derivativeRequest and store the
     * result in the array basis in the
     * following fashion
     * BSplineBasis(1,1)   =
     * value of first non vanishing
     * Bspline function which has Index firstIndex
     * basis(1,2)   =
     * value of second non vanishing
     * Bspline function which has Index
     * firstIndex + 1
     * basis(1,n)   =
     * value of second non vanishing non vanishing
     * Bspline function which has Index
     * firstIndex + n (n <= order)
     * BSplineBasis(2,1)   =
     * value of derivative of first non vanishing
     * Bspline function which has Index firstIndex
     * BSplineBasis(N,1)   =
     * value of Nth derivative of first non vanishing
     * Bspline function which has Index firstIndex
     * if N <= derivativeRequest + 1
     */
    static int evaluateBSplineBasis(const int derivativeRequest, const int order, const RangedArray<double>& flatKnots,
        const double parameter, int& firstIndex, RangedArray2D<double>& basis, const BOOLEAN periodic = FALSE);

    /**
     * Perform the De Boor algorithm to evaluate a point at
     * parameter <U>, with <degree> and <Dimension>.
     *
     * poles is an array of Reals of size
     *
     * <Dimension> * <degree>+1
     *
     * Containing the poles. At the end <poles> contains
     * the current point. poles Contain all the poles of
     * the BsplineCurve, Knots also Contains all the knots
     * of the BsplineCurve. extrapolationMode has two slots [0] =
     * degree used to extrapolate before the first knot [1]
     * = Degre used to extrapolate after the last knot has
     * to be between 1 and degree
     */
    static void evaluate(const double parameter, const BOOLEAN periodic, const int derivativeRequest,
        int& extrapolationMode, const int degree, const RangedArray<double>& flatKnots, const int dimension,
        double& poles, double& results);

    /**
     * Perform the De Boor algorithm to evaluate a point at
     * parameter <U>, with <degree> and <Dimension>.
     * Evaluates by multiplying the poles by the weights and
     * gives the homogeneous result in polesResults that is
     * the results of the evaluation of the numerator once it
     * has been multiplied by the weights and in
     * weightsResults one has the result of the evaluation of
     * the denominator
     *
     * Warning: <polesResults> and <weightsResults> must be
     * dimensioned properly.
     */
    static void evaluate(const double parameter, const BOOLEAN periodic, const int derivativeRequest,
        int& extrapolationMode, const int degree, const RangedArray<double>& flatKnots, const int dimension,
        double& poles, double& weights, double& polesResults, double& weightsResults);
};

inline int
BSplineCurveAlgorithms::getMaximumDegree()
{
    return PolynomialAlgorithms::MAXIMUM_DEGREE;
}

inline RangedArray<double>*
BSplineCurveAlgorithms::noWeights()
{
    return NULL;
}

#endif
