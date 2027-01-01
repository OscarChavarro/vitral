#ifndef __B_SPLINE_BASIS__
#define __B_SPLINE_BASIS__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotDistribution.h"
#include "vsdk/toolkit/mathCore/numerics/ContinuityOrder.h"

/**
 * The B-spline functions Ni of one parameter, without any geometry: the degree and the knots define them.
 *
 * Each Ni is a polynomial by pieces, that changes of piece at the knots, and is not zero only in degree + 1 intervals between
 * knots. At each parameter all of them add 1. A curve is the sum of its poles, each one multiplied by its function; a surface
 * has one basis for each parameter.
 *
 * The data are the degree, the different knots with their multiplicities, and if the functions are periodic. The other
 * attributes are computed from them: the flat knots (each knot repeated as many times as its multiplicity), their
 * distribution, and the continuity at the knots. All the arrays start at 1, except the flat knots when they are the knots.
 */
class BSplineBasis {
private:
    RangedArray<double> knots;
    RangedArray<int> multiplicities;
    RangedArray<double> flatKnots;
    int degree;
    BOOLEAN periodic;
    BSplineKnotDistribution knotDistribution;
    ContinuityOrder continuity;

    void update();

public:
    BSplineBasis();

    /** Copies the arrays. Throws InvalidBSplineException if they do not define a basis. */
    BSplineBasis(
        const RangedArray<double>& knots, const RangedArray<int>& multiplicities, int degree, BOOLEAN periodic);

    /** Throws InvalidBSplineException if the arrays do not define a basis. */
    static void validate(const RangedArray<double>& knots, const RangedArray<int>& multiplicities, int degree);

    /** Takes the storage of the arrays, that start at 1 and are left empty, without validation. */
    void assign(RangedArray<double>& knots, RangedArray<int>& multiplicities, int degree, BOOLEAN periodic);

    int getDegree() const { return degree; }

    BOOLEAN isPeriodic() const { return periodic; }

    const RangedArray<double>& getKnots() const { return knots; }

    const RangedArray<int>& getMultiplicities() const { return multiplicities; }

    const RangedArray<double>& getFlatKnots() const { return flatKnots; }

    BSplineKnotDistribution getKnotDistribution() const { return knotDistribution; }

    ContinuityOrder getContinuity() const { return continuity; }

    double getFirstParameter() const { return flatKnots(degree + 1); }

    double getLastParameter() const { return flatKnots(flatKnots.getUpper() - degree); }

    /** Number of functions, that is the number of poles that a curve with this basis has. */
    int getNumberOfFunctions() const;

    /** Index of the knot where the domain starts. */
    int getFirstKnotIndex() const;

    /** Index of the knot where the domain ends. */
    int getLastKnotIndex() const;

    /** Tells if all the functions have a continuous derivative of order n. */
    BOOLEAN hasContinuityOrder(int order) const;

    /** Adds to the parameter the periods that take it inside of the domain; nothing if the functions are not periodic. */
    void normalizeParameter(double& parameter) const;

    /**
     * Finds the knots around a parameter, that is already inside of the domain: knots(first) <= u <= knots(last). They are the
     * same one when u is that knot, within the tolerance. Outside of the knots, first is 0 or last is their number plus 1.
     * @param withRepetition the indices are the ones of the flat knots
     */
    void locate(double parameter, double tolerance, int& firstIndex, int& lastIndex, BOOLEAN withRepetition) const;

    /**
     * Changes the value of a knot, that has to stay between its neighbours; otherwise throws InvalidBSplineException.
     * @return false if it had that value already
     */
    BOOLEAN setKnot(int index, double value);

    /** Changes the values of all the knots. Throws InvalidBSplineException if they are too close. */
    void setKnots(const RangedArray<double>& value);

    /** Changes the values of the knots that are in the range of the array. Throws InvalidBSplineException if they do not increase. */
    void setKnotRange(const RangedArray<double>& value);

    /** Throws IndexOutOfBoundsException if one of the indices is not between getFirstKnotIndex and getLastKnotIndex. */
    void checkKnotIndices(int firstIndex, int lastIndex) const;

    /** Adds a value to all the knots. */
    void translate(double delta);

    /** The function Ni takes the values of the last one minus i, from the end to the start of the domain. */
    void reverse();

    /** Makes the functions periodic; the period is the domain. The number of functions can change. */
    void makePeriodic();

    /**
     * Makes a periodic basis start at another one of its knots.
     * @return index of the function that is now the first one
     */
    int moveOrigin(int knotIndex);
};

#endif
