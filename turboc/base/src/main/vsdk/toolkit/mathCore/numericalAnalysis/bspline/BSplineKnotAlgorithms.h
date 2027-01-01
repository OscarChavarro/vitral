#ifndef __B_SPLINE_KNOT_ALGORITHMS__
#define __B_SPLINE_KNOT_ALGORITHMS__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotDistribution.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotSpacing.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineMultiplicityDistribution.h"

/**
 * Algorithms over the knots of a B-spline and their multiplicities. No method needs the poles.
 *
 * They locate the span of a parameter, change between knots with multiplicities and flat knots (each knot repeated as many times as its
 * multiplicity), analyse, reparametrize, reverse and merge knots, and give the intervals of a continuity. A curve and each direction of a
 * surface use them in the same way.
 *
 * No multiplicities (BSplineKnotAlgorithms::noMultiplicities()) means that the knots are flat.
 *
 * It was part of the `BSplCLib` of OCCT.
 */
class BSplineKnotAlgorithms {
public:
    /**
     * This routine searches the position of the real value x
     * in the monotonically increasing set of real values array using bisection algorithm.
     *
     * If the given value is out of range or array values, algorithm returns either
     * array.getLower()-1 or array.getUpper()+1 depending on x position in the ordered set.
     *
     * This routine is used to locate a knot value in a set of knots.
     */
    static void findPosition(const RangedArray<double>& array, const double value, int& position);

    /**
     * Computes the index of the knots value which gives
     * the start point of the curve.
     */
    static int getFirstUKnotIndex(const int degree, const RangedArray<int>& multiplicities);

    /**
     * Computes the index of the knots value which gives
     * the end point of the curve.
     */
    static int getLastUKnotIndex(const int degree, const RangedArray<int>& multiplicities);

    /**
     * Locates the parametric value U in the knots
     * sequence between the knot K1 and the knot K2.
     * The value return in Index verifies.
     *
     * knots(Index) <= U < knots(Index + 1)
     * if U <= knots (K1) then Index = K1
     * if U >= knots (K2) then Index = K2 - 1
     *
     * If Periodic is True U may be modified to fit in
     * the range knots(K1), knots(K2). In any case the
     * correct value is returned in newParameter.
     *
     * Warnings: Index is used as input data to initialize the
     * searching function.
     * Warning: knots have to be "with repetitions"
     */
    static void locateParameter(const int degree, const RangedArray<double>& knots,
        const RangedArray<int>& multiplicities, const double parameter, const BOOLEAN isPeriodic,
        const int firstKnotIndex, const int lastKnotIndex, int& knotIndex, double& newParameter);

    /**
     * Locates the parametric value U in the knots
     * sequence between the knot K1 and the knot K2.
     * The value return in Index verifies.
     *
     * knots(Index) <= U < knots(Index + 1)
     * if U <= knots (K1) then Index = K1
     * if U >= knots (K2) then Index = K2 - 1
     *
     * If Periodic is True U may be modified to fit in
     * the range knots(K1), knots(K2). In any case the
     * correct value is returned in newParameter.
     *
     * Warnings: Index is used as input data to initialize the
     * searching function.
     * Warning: knots have to be "flat"
     */
    static void locateParameter(const int degree, const RangedArray<double>& knots, const double parameter,
        const BOOLEAN isPeriodic, const int firstKnotIndex, const int lastKnotIndex, int& knotIndex,
        double& newParameter);

    /**
     * Locates the knot span for U.
     * For nonperiodic flat knots, extrapolation uses the nearest nonempty end span.
     * @param[in] degree B-spline degree
     * @param[in] knots distinct knots, or the expanded knot sequence when multiplicities is null
     * @param[in] multiplicities multiplicities of distinct knots, or null for flat knots
     * @param[in] parameter to locate
     * @param[in] periodic whether to normalize U into the periodic domain
     * @param[in,out] knotIndex optional span hint on input and selected span on output
     * @param[out] newParameter normalized parameter, or U for a retained hint or nonperiodic curve
     */
    static void locateParameter(const int degree, const RangedArray<double>& knots,
        const RangedArray<int>* multiplicities, const double parameter, const BOOLEAN periodic, int& knotIndex,
        double& newParameter);

    /**
     * Finds the greatest multiplicity in a set of knots
     * between K1 and K2. multiplicities is the multiplicity
     * associated with each knot value.
     */
    static int getMaximumKnotMultiplicity(
        const RangedArray<int>& multiplicities, const int firstKnotIndex, const int lastKnotIndex);

    /**
     * Returns the number of poles of the curve. Returns 0 if
     * one of the multiplicities is incorrect.
     *
     * * Non positive.
     *
     * * Greater than degree, or degree+1 at the first and
     * last knot of a non periodic curve.
     *
     * * The last periodicity on a periodic curve is not
     * equal to the first.
     *
     * * The sum of all of them on a periodic curve is not
     * greater than degree.
     */
    static int getNumberOfPoles(const int degree, const BOOLEAN periodic, const RangedArray<int>& multiplicities);

    /**
     * Returns the length of the sequence of knots with
     * repetition.
     *
     * periodic :
     *
     * Sum(multiplicities(i), i = multiplicities.getLower(); i <= multiplicities.getUpper());
     *
     * Non periodic :
     *
     * Sum(multiplicities(i); i = multiplicities.getLower(); i < multiplicities.getUpper())
     * + 2 * degree
     */
    static int getKnotSequenceLength(const RangedArray<int>& multiplicities, const int degree, const BOOLEAN periodic);

    static void computeKnotSequence(const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
        RangedArray<double>& knotSequence, const BOOLEAN periodic = FALSE);

    /**
     * Computes the sequence of knots knotSequence with
     * repetition of the knots of multiplicity greater
     * than 1.
     *
     * Length of knotSequence must be getKnotSequenceLength(multiplicities,degree,periodic)
     */
    static void computeKnotSequence(const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
        const int degree, const BOOLEAN periodic, RangedArray<double>& knotSequence);

    /**
     * Computes the sequence of knots knots without
     * repetition of the knots of multiplicity greater
     * than 1.
     *
     * Length of <knots> and <multiplicities> must be
     * the number of different knots of knotSequence
     */
    static void computeKnots(const RangedArray<double>& knotSequence, RangedArray<double>& knots,
        RangedArray<int>& multiplicity, const BOOLEAN periodic = FALSE);

    /**
     * Analyses if the knots distribution is "Uniform"
     * or "NonUniform" between the knot firstKnotIndex and the
     * knot lastKnotIndex. There is no repetition of knot in the
     * knots'sequence <knots>.
     */
    static BSplineKnotSpacing getKnotSpacing(
        const RangedArray<double>& knots, const int firstKnotIndex, const int lastKnotIndex);

    /**
     * Analyses the distribution of multiplicities between
     * the knot firstKnotIndex and the Knot lastKnotIndex.
     */
    static BSplineMultiplicityDistribution getMultiplicityDistribution(
        const RangedArray<int>& multiplicities, const int firstKnotIndex, const int lastKnotIndex);

    /**
     * Analyzes the array of knots.
     * Returns the form and the maximum knot multiplicity.
     */
    static void analyzeKnots(const int degree, const BOOLEAN periodic, const RangedArray<double>& knots,
        const RangedArray<int>& multiplicities, BSplineKnotDistribution& knotDistribution, int& maximumMultiplicity);

    /**
     * Reparametrizes a B-spline curve to [U1, U2].
     * The knot values are recomputed such that knots (lower) = U1
     * and knots (upper) = U2 but the knot form is not modified.
     * Warnings:
     * In the array knots the values must be in ascending order.
     * U1 must not be equal to U2 to avoid division by zero.
     */
    static void reparametrize(const double startParameter, const double endParameter, RangedArray<double>& knots);

    /**
     * Reverses the array knots to become the knots
     * sequence of the reversed curve.
     */
    static void reverse(RangedArray<double>& knots);

    /** Reverses the array of multiplicities. */
    static void reverse(RangedArray<int>& multiplicities);

    /** Used as argument for a flatknots evaluation. */
    static RangedArray<int>* noMultiplicities();

    /**
     * Stores in localKnots the useful knots for the scheme of de Boor
     * on the span knots(index) - knots(index+1)
     */
    static void buildKnots(const int degree, const int index, const BOOLEAN periodic, const RangedArray<double>& knots,
        const RangedArray<int>* multiplicities, double& localKnots);

    /**
     * Return the index of the first Pole to use on the
     * span multiplicities(index) - multiplicities(index+1). This index
     * must be added to Poles.getLower().
     */
    static int getPoleIndex(
        const int degree, const int index, const BOOLEAN periodic, const RangedArray<int>& multiplicities);

    /**
     * Merges two knot vector by setting the starting and
     * ending values to startValue and endValue
     */
    static void mergeBSplineKnots(const double tolerance, const double startValue, const double endValue,
        const int firstDegree, const RangedArray<double>& firstKnots, const RangedArray<int>& firstMultiplicities,
        const int secondDegree, const RangedArray<double>& secondKnots, const RangedArray<int>& secondMultiplicities,
        int& numberOfPoles, RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities);

    /**
     * Returns pointer to statically allocated array representing
     * flat knots for bezier curve of the specified degree.
     * Raises OutOfRange if degree > getMaximumDegree()
     */
    static const double& getFlatBezierKnots(const int degree);

    /**
     * builds the Schoenberg points from the flat knot
     * used to interpolate a BSpline since the
     * BSpline matrix is invertible.
     */
    static void buildSchoenbergPoints(
        const int degree, const RangedArray<double>& flatKnots, RangedArray<double>& parameters);

    /**
     * Splits the given range to BSpline intervals of given continuity.
     * A periodic seam is always an interval boundary.
     * @param[in] parameter the knots of BSpline
     * @param[in] endParameter the knots' multiplicities
     * @param[in] degree the degree of BSpline
     * @param[in] isPeriodic the periodicity of BSpline
     * @param[in] continuity the target interval's continuity
     * @param[in] firstParameter the begin of the target range
     * @param[in] lastParameter the end of the target range
     * @param[in] tolerance the tolerance
     * @param[in,out] intervals the array to store intervals if isn't nullptr;
     *                an empty array is allocated with bounds [1, count+1]
     * @return the number of intervals
     */
    static int getIntervals(const RangedArray<double>& knots, const RangedArray<int>& multiplicities, int degree,
        BOOLEAN isPeriodic, int continuity, double firstParameter, double lastParameter, double tolerance,
        RangedArray<double>* intervals);

    /**
     * Locates u between the knots firstKnotIndex and lastKnotIndex, in a domain that goes from uf to ue. The other forms take that domain from the knots or from the
     * multiplicities.
     */
    static void locateParameter(const RangedArray<double>& knots, const double parameter, const BOOLEAN isPeriodic,
        const int firstKnotIndex, const int lastKnotIndex, int& knotIndex, double& newParameter,
        const double firstParameter, const double lastParameter);
};

inline RangedArray<int>*
BSplineKnotAlgorithms::noMultiplicities()
{
    return NULL;
}

#endif
