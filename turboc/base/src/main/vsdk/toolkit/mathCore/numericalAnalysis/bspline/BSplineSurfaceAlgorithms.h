// Created on: 1991-08-26
// Created by: JCV

#ifndef __B_SPLINE_SURFACE_ALGORITHMS__
#define __B_SPLINE_SURFACE_ALGORITHMS__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * Algorithms of the B-spline surfaces. It is the `BSplSLib` of OCCT, and provides an implementation of geometric
 * functions for rational and non rational, periodic and non
 * periodic B-spline surface computation.
 *
 * It uses the methods for any number of dimensions of BSplineCurveAlgorithms.
 *
 * The B-spline surface is defined with:
 * . its control points :  RangedArray2D<Vector3Dd> poles
 * . its weights        :  RangedArray2D<double>    weights
 * . its knots and their multiplicity in the two parametric
 * direction U and V: RangedArray<double> uKnots, vKnots and
 * RangedArray<int> uMultiplicities, vMultiplicities.
 * . the degree of the normalized Spline functions:
 * UDegree, VDegree
 *
 * . the Booleans URational, VRational to know if the weights
 * are constant in the U or V direction.
 *
 * . the Booleans UPeriodic, VRational to know if the surface
 * is periodic in the U or V direction.
 *
 * Warnings: The bounds of UKnots and uMultiplicities should be the
 * same, the bounds of VKnots and vMultiplicities should be the same,
 * the bounds of Poles and Weights should be the same.
 *
 * The Control points representation is:
 * poles(Uorigin,Vorigin) ...................poles(Uorigin,Vend)
 * .                                     .
 * .                                     .
 * poles(Uend, Vorigin) .....................poles(Uend, Vend)
 *
 * For the double array the row indice corresponds to the
 * parametric U direction and the columns indice corresponds
 * to the parametric V direction.
 *
 * Note: weight and multiplicity arrays can be passed by pointer for
 * some functions so that NULL pointer is valid.
 * That means no weights/no multiplicities passed.
 *
 * KeyWords :
 * B-spline surface, Functions, Library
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
class BSplineSurfaceAlgorithms {
public:
    /** Local knot interval and equivalent parameter for one surface direction. */
    class LocalSpan {
    private:
        double parameter;
        int first;
        int last;
        BOOLEAN knot;

    public:
        LocalSpan() : parameter(0.0), first(0), last(0), knot(FALSE) {}

        LocalSpan(double parameter, int first, int last, BOOLEAN knot)
            : parameter(parameter), first(first), last(last), knot(knot)
        {}

        double getParameter() const { return parameter; }

        void setParameter(double value) { parameter = value; }

        int getFirst() const { return first; }

        void setFirst(int value) { first = value; }

        int& changeFirst() { return first; }

        int getLast() const { return last; }

        int& changeLast() { return last; }

        BOOLEAN isKnot() const { return knot; }
    };

    /**
     * Select an interior interval from an already located parameter.
     * Periodic seam parameters are mapped to the requested derivative side.
     * Localization, trim tolerance and input validation belong to the caller.
     * @param[in] parameter before local side selection
     * @param[in] side -1 for left, +1 for right, 0 for default
     * @param[in] locatedFirst lower located distinct-knot index
     * @param[in] locatedLast upper located index; equal to first at a knot
     * @param[in] firstKnot first knot index of the active spline domain
     * @param[in] lastKnot last knot index of the active spline domain
     * @param[in] knots distinct knots
     * @param[in] isPeriodic whether this direction is periodic
     * @return selected nonempty interval and whether localization identified a knot
     */
    static LocalSpan selectLocalSpan(const double parameter, const int side, const int locatedFirst,
        const int locatedLast, const int firstKnot, const int lastKnot, const RangedArray<double>& knots,
        const BOOLEAN isPeriodic);

    /**
     * this is a one dimensional function
     * typedef  void (*EvaluatorFunction)  (
     * int     // Derivative Request
     * double    *   // StartEnd[2][2]
     * //  [0] = U
     * //  [1] = V
     * //        [0] = start
     * //        [1] = end
     * double        // UParameter
     * double        // VParamerer
     * double    &   // Result
     * int &) ;// Error Code
     * serves to multiply a given vectorial BSpline by a function
     * Computes the derivatives of a ratio of two-variables
     * functions x(u,v) / w(u,v) at orders
     * <N,M>, x(u,v) is a vector in dimension <3>.
     *
     * <ders> is an array containing the values of the
     * input derivatives from 0 to Math::min(<N>,<uDegree>), 0 to
     * Math::min(<M>,<vDegree>). For orders higher than
     * <uDegree,vDegree> the input derivatives are assumed to
     * be 0.
     *
     * The <ders> is a 2d array and the dimension of the
     * lines is always (<vDegree>+1) * (<3>+1), even
     * if <N> is smaller than <uDegree> (the derivatives
     * higher than <N> are not used).
     *
     * Content of <ders>:
     *
     * x(i,j)[k] means: the composant k of x derivated
     * (i) times in u and (j) times in v.
     *
     * ... First line ...
     *
     * x[1],x[2],...,x[3],w
     * x(0,1)[1],...,x(0,1)[3],w(1,0)
     * ...
     * x(0,vDegree)[1],...,x(0,vDegree)[3],w(0,vDegree)
     *
     * ... Then second line ...
     *
     * x(1,0)[1],...,x(1,0)[3],w(1,0)
     * x(1,1)[1],...,x(1,1)[3],w(1,1)
     * ...
     * x(1,vDegree)[1],...,x(1,vDegree)[3],w(1,vDegree)
     *
     * ...
     *
     * ... Last line ...
     *
     * x(uDegree,0)[1],...,x(uDegree,0)[3],w(uDegree,0)
     * x(uDegree,1)[1],...,x(uDegree,1)[3],w(uDegree,1)
     * ...
     * x(uDegree,vDegree)[1],...,x(uDegree,vDegree)[3],w(uDegree,vDegree)
     *
     * If <all> is false, only the derivative at order
     * <N,M> is computed. <rationalDerivatives> is an array of length
     * 3 which will contain the result :
     *
     * x(1)/w , x(2)/w ,  ... derivated <N> <M> times
     *
     * If <all> is true multiples derivatives are
     * computed. all the derivatives (i,j) with 0 <= i+j
     * <= Math::max(N,M) are computed. <rationalDerivatives> is an array of
     * length 3 * (<N>+1) * (<M>+1) which will contains:
     *
     * x(1)/w , x(2)/w ,  ...
     * x(1)/w , x(2)/w ,  ... derivated <0,1> times
     * x(1)/w , x(2)/w ,  ... derivated <0,2> times
     * ...
     * x(1)/w , x(2)/w ,  ... derivated <0,N> times
     *
     * x(1)/w , x(2)/w ,  ... derivated <1,0> times
     * x(1)/w , x(2)/w ,  ... derivated <1,1> times
     * ...
     * x(1)/w , x(2)/w ,  ... derivated <1,N> times
     *
     * x(1)/w , x(2)/w ,  ... derivated <N,0> times
     * ....
     * Warning: <rationalDerivatives> must be dimensioned properly.
     */
    static void computeRationalDerivative(const int uDegree, const int vDegree, const int uDerivativeOrder,
        const int vDerivativeOrder, double& homogeneousDerivatives, double& rationalDerivatives,
        const BOOLEAN all = TRUE);

    /**
     * Evaluates the affine scalar (S(U,V) - origin) dot direction at the active poles.
     * Subtracting the origin before spline interpolation preserves small residuals.
     * @param[in] uParameter U parameter inside the nonperiodic spline domain
     * @param[in] vParameter V parameter inside the nonperiodic spline domain
     * @param[in] poles surface poles in U and V order
     * @param[in] weights positive weights, or null for a polynomial surface
     * @param[in] uKnots flat U knot sequence
     * @param[in] vKnots flat V knot sequence
     * @param[in] uDegree U degree
     * @param[in] vDegree V degree
     * @param[in] origin origin of the affine equation
     * @param[in] direction direction of its linear part
     * @return The scalar value at the given parameters.
     */
    static double evaluateAffine(const double uParameter, const double vParameter,
        const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights, const RangedArray<double>& uKnots,
        const RangedArray<double>& vKnots, const int uDegree, const int vDegree, const Vector3Dd& origin,
        const Vector3Dd& direction);

    static void computePoint(const double uParameter, const double vParameter, const int uIndex, const int vIndex,
        const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights, const RangedArray<double>& uKnots,
        const RangedArray<double>& vKnots, const RangedArray<int>* uMultiplicities,
        const RangedArray<int>* vMultiplicities, const int uDegree, const int vDegree, const BOOLEAN uRational,
        const BOOLEAN vRational, const BOOLEAN uPeriodic, const BOOLEAN vPeriodic, Vector3Dd& point);

    static void computeUpToFirstDerivative(const double uParameter, const double vParameter, const int uIndex,
        const int vIndex, const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights,
        const RangedArray<double>& uKnots, const RangedArray<double>& vKnots, const RangedArray<int>* uMultiplicities,
        const RangedArray<int>* vMultiplicities, const int uDegree, const int vDegree, const BOOLEAN uRational,
        const BOOLEAN vRational, const BOOLEAN uPeriodic, const BOOLEAN vPeriodic, Vector3Dd& point,
        Vector3Dd& firstDerivativeU, Vector3Dd& firstDerivativeV);

    static void computeUpToSecondDerivative(const double uParameter, const double vParameter, const int uIndex,
        const int vIndex, const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights,
        const RangedArray<double>& uKnots, const RangedArray<double>& vKnots, const RangedArray<int>* uMultiplicities,
        const RangedArray<int>* vMultiplicities, const int uDegree, const int vDegree, const BOOLEAN uRational,
        const BOOLEAN vRational, const BOOLEAN uPeriodic, const BOOLEAN vPeriodic, Vector3Dd& point,
        Vector3Dd& firstDerivativeU, Vector3Dd& firstDerivativeV, Vector3Dd& secondDerivativeU,
        Vector3Dd& secondDerivativeV, Vector3Dd& mixedDerivativeUV);

    static void computeUpToThirdDerivative(const double uParameter, const double vParameter, const int uIndex,
        const int vIndex, const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights,
        const RangedArray<double>& uKnots, const RangedArray<double>& vKnots, const RangedArray<int>* uMultiplicities,
        const RangedArray<int>* vMultiplicities, const int uDegree, const int vDegree, const BOOLEAN uRational,
        const BOOLEAN vRational, const BOOLEAN uPeriodic, const BOOLEAN vPeriodic, Vector3Dd& point,
        Vector3Dd& firstDerivativeU, Vector3Dd& firstDerivativeV, Vector3Dd& secondDerivativeU,
        Vector3Dd& secondDerivativeV, Vector3Dd& mixedDerivativeUV, Vector3Dd& thirdDerivativeU,
        Vector3Dd& thirdDerivativeV, Vector3Dd& thirdDerivativeUUV, Vector3Dd& thirdDerivativeUVV);

    static void computeDerivative(const double uParameter, const double vParameter, const int uDerivativeOrder,
        const int vDerivativeOrder, const int uIndex, const int vIndex, const RangedArray2D<Vector3Dd>& poles,
        const RangedArray2D<double>* weights, const RangedArray<double>& uKnots, const RangedArray<double>& vKnots,
        const RangedArray<int>* uMultiplicities, const RangedArray<int>* vMultiplicities, const int uDegree,
        const int vDegree, const BOOLEAN uRational, const BOOLEAN vRational, const BOOLEAN uPeriodic,
        const BOOLEAN vPeriodic, Vector3Dd& derivative);

    /**
     * Computes the poles and weights of an isoparametric
     * curve at parameter <param> (UIso if <isConstantU> is True,
     * VIso else).
     */
    static void computeIsoparametricCurve(const double parameter, const BOOLEAN isConstantU,
        const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights, const RangedArray<double>& knots,
        const RangedArray<int>* multiplicities, const int degree, const BOOLEAN periodic,
        RangedArray<Vector3Dd>& curvePoles, RangedArray<double>* curveWeights);

    /** Used as argument for a non rational curve. */
    static RangedArray2D<double>* noWeights();

    /**
     * Perform the evaluation of the Taylor expansion
     * of the Bspline normalized between 0 and 1.
     * If rational computes the homogeneous Taylor expansion
     * for the numerator and stores it in cachePoles
     */
    static void buildCache(const double uParameter, const double vParameter, const double uSpanDomain,
        const double vSpanDomain, const BOOLEAN uPeriodic, const BOOLEAN vPeriodic, const int uDegree,
        const int vDegree, const int uIndex, const int vIndex, const RangedArray<double>& uFlatKnots,
        const RangedArray<double>& vFlatKnots, const RangedArray2D<Vector3Dd>& poles,
        const RangedArray2D<double>* weights, RangedArray2D<Vector3Dd>& cachePoles,
        RangedArray2D<double>* cacheWeights);

    /**
     * Perform the evaluation of the Taylor expansion
     * of the Bspline normalized between 0 and 1.
     * Stores the coefficients in an array. Rational numerator and denominator
     * coefficients share a binary scale to keep their ratio representable.
     */
    static void buildCache(const double uParameter, const double vParameter, const double uSpanDomain,
        const double vSpanDomain, const BOOLEAN uPeriodic, const BOOLEAN vPeriodic, const int uDegree,
        const int vDegree, const int uIndex, const int vIndex, const RangedArray<double>& uFlatKnots,
        const RangedArray<double>& vFlatKnots, const RangedArray2D<Vector3Dd>& poles,
        const RangedArray2D<double>* weights, RangedArray2D<double>& cacheArray);
};

inline RangedArray2D<double>*
BSplineSurfaceAlgorithms::noWeights()
{
    return NULL;
}

#endif
