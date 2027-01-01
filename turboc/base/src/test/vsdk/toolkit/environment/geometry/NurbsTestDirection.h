#ifndef __NURBS_TEST_DIRECTION__
#define __NURBS_TEST_DIRECTION__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
Degree and knots of a curve, or of one of the parameters of a surface.

C++ port note: as in `NurbsTestReference.h` of the cpp port, with arrays
instead of `std::vector`.
*/
class NurbsTestDirection {
public:
    enum { MAXIMUM_KNOTS = 10 };

    int degree;
    int numberOfKnots;
    double knotValues[MAXIMUM_KNOTS];
    int multiplicityValues[MAXIMUM_KNOTS];
    BOOLEAN periodic;

    int getNumberOfPoles() const
    {
        int total = periodic ? -multiplicityValues[numberOfKnots - 1] : -degree - 1;
        for ( int i = 0; i < numberOfKnots; i++ ) {
            total += multiplicityValues[i];
        }
        return total;
    }

    RangedArray<double> getKnots() const
    {
        RangedArray<double> result(1, numberOfKnots);
        for ( int i = 0; i < numberOfKnots; i++ ) {
            result.setValue(i + 1, knotValues[i]);
        }
        return result;
    }

    RangedArray<int> getMultiplicities() const
    {
        RangedArray<int> result(1, numberOfKnots);
        for ( int i = 0; i < numberOfKnots; i++ ) {
            result.setValue(i + 1, multiplicityValues[i]);
        }
        return result;
    }
};

/**
Directions of all kinds: one or several intervals, with and without full
multiplicity at the ends, periodic, and of high degree.
*/
static const int NUMBER_OF_NURBS_DIRECTIONS = 8;
static const NurbsTestDirection NURBS_DIRECTIONS[NUMBER_OF_NURBS_DIRECTIONS] = {
    {1, 4, {0, 1, 2, 3}, {2, 1, 1, 2}, FALSE},
    {2, 2, {0, 1}, {3, 3}, FALSE},
    {3, 4, {0, 1, 2.5, 3}, {4, 1, 2, 4}, FALSE},
    {3, 10, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, FALSE},
    {5, 3, {-1, 0.5, 2}, {6, 3, 6}, FALSE},
    {8, 2, {0, 2}, {9, 9}, FALSE},
    {2, 4, {0, 1, 3, 4}, {1, 1, 1, 1}, TRUE},
    {3, 4, {1, 2, 3, 5}, {2, 1, 2, 2}, TRUE}
};

/** Curve whose poles are not in a plane. */
class SampleNurbsCurve : public NurbsCurve {
private:
    static RangedArray<Vector3Dd> getSamplePoles(int numberOfPoles)
    {
        RangedArray<Vector3Dd> poles(1, numberOfPoles);
        for ( int i = 1; i <= numberOfPoles; i++ ) {
            poles.setValue(i, Vector3Dd(1.5 * i, (3 * i * i) % 7, (5 * i) % 4 - 1.0));
        }
        return poles;
    }

    static RangedArray<double> getSampleWeights(int numberOfPoles, BOOLEAN rational)
    {
        RangedArray<double> weights(1, numberOfPoles);
        for ( int i = 1; i <= numberOfPoles; i++ ) {
            weights.setValue(i, rational ? 1.0 + 0.25 * ((3 * i) % 5) : 1.0);
        }
        return weights;
    }

public:
    SampleNurbsCurve(const NurbsTestDirection& direction, BOOLEAN rational)
        : NurbsCurve(getSamplePoles(direction.getNumberOfPoles()),
              getSampleWeights(direction.getNumberOfPoles(), rational), direction.getKnots(),
              direction.getMultiplicities(), direction.degree, direction.periodic)
    {
    }
};

#endif
