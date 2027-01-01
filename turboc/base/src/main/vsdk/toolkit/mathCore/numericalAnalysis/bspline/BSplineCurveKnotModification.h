#ifndef __B_SPLINE_CURVE_KNOT_MODIF__
#define __B_SPLINE_CURVE_KNOT_MODIF__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * Changes the knots of a B-spline curve, and computes the poles that correspond to the new knots.
 *
 * Inserting knots and making a periodic curve not periodic do not change the shape. Removing a knot changes it by no more than a tolerance,
 * and trimming keeps a part of it. The scheme of de Boor, in both directions, is the common tool.
 *
 * It was part of the `BSplCLib` of OCCT.
 */
class BSplineCurveKnotModification {
public:
    /**
     * Computes the pole and knot counts after inserting insertedKnots with the given multiplicities.
     * Requests are grouped relative to the first knot in each group using epsilon,
     * with machine precision as the minimum tolerance.
     * add selects the sum of matching multiplicities when true and their maximum otherwise.
     * Returns false if insertedKnots is out of order or outside the knot range beyond epsilon.
     */
    static BOOLEAN prepareInsertKnots(const int degree, const BOOLEAN periodic, const RangedArray<double>& knots,
        const RangedArray<int>& multiplicities, const RangedArray<double>& insertedKnots,
        const RangedArray<int>* insertedMultiplicities, int& numberOfPoles, int& numberOfKnots, const double tolerance,
        const BOOLEAN addMultiplicities = TRUE);

    static void insertKnots(const int degree, const BOOLEAN periodic, const int dimension,
        const RangedArray<double>& poles, const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
        const RangedArray<double>& insertedKnots, const RangedArray<int>* insertedMultiplicities,
        RangedArray<double>& newPoles, RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities,
        const double tolerance, const BOOLEAN addMultiplicities = TRUE);

    static void insertKnots(const int degree, const BOOLEAN periodic, const RangedArray<Vector3Dd>& poles,
        const RangedArray<double>* weights, const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
        const RangedArray<double>& insertedKnots, const RangedArray<int>* insertedMultiplicities,
        RangedArray<Vector3Dd>& newPoles, RangedArray<double>* newWeights, RangedArray<double>& newKnots,
        RangedArray<int>& newMultiplicities, const double tolerance, const BOOLEAN addMultiplicities = TRUE);

    /**
     * Insert a sequence of knots <insertedKnots> with
     * multiplicities <insertedMultiplicities>. <insertedKnots> must be a non
     * decreasing sequence and verifies:
     *
     * knots(knots.getLower()) <= insertedKnots(insertedKnots.getLower())
     * knots(knots.getUpper()) >= insertedKnots(insertedKnots.getUpper())
     *
     * The newPoles and newWeights arrays must have a length:
     * poles.getLength() + Sum(insertedMultiplicities())
     *
     * When a knot to insert is identic to an existing knot the
     * multiplicities are added.
     *
     * epsilon is used to test knots for equality.
     *
     * When AddMult is negative or null the knot is not inserted.
     * No multiplicity will becomes higher than the degree.
     *
     * The new knots and Multiplicities are copied in <newKnots>
     * and <newMultiplicities>.
     *
     * All the New arrays should be correctly dimensioned.
     *
     * When all the new knots are existing knots, i.e. only the
     * multiplicities will change it is safe to use the same
     * arrays as input and output.
     */
    static void insertKnots(const int degree, const BOOLEAN periodic, const RangedArray<Vector2Dd>& poles,
        const RangedArray<double>* weights, const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
        const RangedArray<double>& insertedKnots, const RangedArray<int>* insertedMultiplicities,
        RangedArray<Vector2Dd>& newPoles, RangedArray<double>* newWeights, RangedArray<double>& newKnots,
        RangedArray<int>& newMultiplicities, const double tolerance, const BOOLEAN addMultiplicities = TRUE);

    static BOOLEAN removeKnot(const int index, const int multiplicity, const int degree, const BOOLEAN periodic,
        const int dimension, const RangedArray<double>& poles, const RangedArray<double>& knots,
        const RangedArray<int>& multiplicities, RangedArray<double>& newPoles, RangedArray<double>& newKnots,
        RangedArray<int>& newMultiplicities, const double tolerance);

    static BOOLEAN removeKnot(const int index, const int multiplicity, const int degree, const BOOLEAN periodic,
        const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
        const RangedArray<int>& multiplicities, RangedArray<Vector3Dd>& newPoles, RangedArray<double>* newWeights,
        RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities, const double tolerance);

    /**
     * Decrement the multiplicity of <knots(index)>
     * to <mult>. If <mult> is null the knot is
     * removed.
     *
     * As there are two ways to compute the new poles
     * the midlle will be used as long as the
     * distance is lower than tolerance.
     *
     * If a distance is bigger than tolerance the
     * methods returns False and the new arrays are
     * not modified.
     *
     * It also returns False if a periodic curve has not
     * enough knots for its degree without this one.
     *
     * A low tolerance can be used to test if the
     * knot can be removed without modifying the
     * curve.
     *
     * A high tolerance can be used to "smooth" the
     * curve.
     */
    static BOOLEAN removeKnot(const int index, const int multiplicity, const int degree, const BOOLEAN periodic,
        const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights, const RangedArray<double>& knots,
        const RangedArray<int>& multiplicities, RangedArray<Vector2Dd>& newPoles, RangedArray<double>* newWeights,
        RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities, const double tolerance);

    /**
     * Set in <numberOfKnots> and <numberOfPoles> the number of Knots and
     * Poles of the NotPeriodic Curve identical at the
     * periodic curve with a degree <degree>, a
     * knots-distribution with Multiplicities <multiplicities>.
     */
    static void prepareUnperiodize(
        const int degree, const RangedArray<int>& multiplicities, int& numberOfKnots, int& numberOfPoles);

    static void unperiodize(const int degree, const int dimension, const RangedArray<int>& multiplicities,
        const RangedArray<double>& knots, const RangedArray<double>& poles, RangedArray<int>& newMultiplicities,
        RangedArray<double>& newKnots, RangedArray<double>& newPoles);

    static void unperiodize(const int degree, const RangedArray<int>& multiplicities, const RangedArray<double>& knots,
        const RangedArray<Vector3Dd>& poles, const RangedArray<double>* weights, RangedArray<int>& newMultiplicities,
        RangedArray<double>& newKnots, RangedArray<Vector3Dd>& newPoles, RangedArray<double>* newWeights);

    static void unperiodize(const int degree, const RangedArray<int>& multiplicities, const RangedArray<double>& knots,
        const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights, RangedArray<int>& newMultiplicities,
        RangedArray<double>& newKnots, RangedArray<Vector2Dd>& newPoles, RangedArray<double>* newWeights);

    static void trim(const int degree, const BOOLEAN periodic, const int dimension, const RangedArray<double>& knots,
        const RangedArray<int>& multiplicities, const RangedArray<double>& poles, const double firstParameter,
        const double lastParameter, RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities,
        RangedArray<double>& newPoles);

    static void trim(const int degree, const BOOLEAN periodic, const RangedArray<double>& knots,
        const RangedArray<int>& multiplicities, const RangedArray<Vector2Dd>& poles, const RangedArray<double>* weights,
        const double firstParameter, const double lastParameter, RangedArray<double>& newKnots,
        RangedArray<int>& newMultiplicities, RangedArray<Vector2Dd>& newPoles, RangedArray<double>* newWeights);

    // The next five functions are steps of the ones above.

    /**
     * Performs the De Boor algorithm at parameter <U> with
     * the given <degree> and the array of <knots> on the
     * poles <poles> of dimension <dimension>. The schema
     * is computed until level <depth> on a basis of
     * <length+1> poles.
     *
     * * knots is an array of reals of length:
     *
     * <length> + <degree>
     *
     * * poles is an array of reals of length:
     *
     * (2 * <length> + 1) * <dimension>
     *
     * The poles values must be set in the array at the
     * positions.
     *
     * 0..dimension,
     *
     * 2 * dimension ..
     * 3 * dimension
     *
     * 4 * dimension ..
     * 5 * dimension
     *
     * ...
     *
     * The results are found in the array poles depending
     * on the depth. (See the method copyPole).
     */
    static void applyDeBoorScheme(const double parameter, const int degree, double& knots, const int dimension,
        double& poles, const int depth, const int length);

    /**
     * Compute the content of Pole before the applyDeBoorScheme.
     * This method is used to remove poles.
     *
     * U is the poles to remove, knots should contains the
     * knots of the curve after knot removal.
     *
     * The first and last poles do not change, the other
     * poles are computed by averaging two possible values.
     * The distance between the two possible poles is
     * computed, if it is higher than <tolerance> False is
     * returned.
     */
    static BOOLEAN applyInverseDeBoorScheme(const double parameter, const int degree, double& knots,
        const int dimension, double& poles, const int depth, const int length, const double tolerance);

    /**
     * Copy in <localPoles> poles for the De Boor scheme of <dimension>.
     * Starting from <index> * <dimension>, copy
     * <length+1> poles.
     */
    static void buildDeBoorPoles(
        const int index, const int length, const int dimension, const RangedArray<double>& poles, double& localPoles);

    /**
     * Returns the index in the De Boor result array of the
     * poles <index>. If the De Boor algorithm was perform
     * with <length> and <depth>.
     */
    static int getDeBoorIndex(const int index, const int length, const int depth);

    /**
     * Copy the pole at position <index> in the De Boor
     * scheme of dimension <dimension> to <position> in
     * the array <poles>. <position> is updated.
     */
    static void copyPole(const int index, const int length, const int depth, const int dimension, double& localPoles,
        int& targetIndex, RangedArray<double>& poles);
};

#endif
