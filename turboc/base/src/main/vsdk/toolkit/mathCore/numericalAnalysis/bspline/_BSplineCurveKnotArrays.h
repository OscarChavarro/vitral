// This is a private header file with template implementations for BSplineCurveAlgorithms

#ifndef __B_SPLINE_CURVE_KNOT_ARRAYS__
#define __B_SPLINE_CURVE_KNOT_ARRAYS__

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"

/** The two knots, 0 and 1, of a Bezier curve, with multiplicities degree + 1. */
class _BSplineCurveKnotArrays {
public:
    _BSplineCurveKnotArrays(int degree) : knot(knotBuffer[0], 1, 2), multiplicity(multiplicityBuffer[0], 1, 2)
    {
        knotBuffer[0] = 0.0;
        knotBuffer[1] = 1.0;
        multiplicityBuffer[0] = degree + 1;
        multiplicityBuffer[1] = degree + 1;
    }

private:
    double knotBuffer[2];
    int multiplicityBuffer[2];

    // Views of the buffers
    RangedArray<double> knot;
    RangedArray<int> multiplicity;

    // Not implemented: the copy would have views of the buffers of the other object
    _BSplineCurveKnotArrays(const _BSplineCurveKnotArrays& other);
    _BSplineCurveKnotArrays& operator=(const _BSplineCurveKnotArrays& other);

public:
    const RangedArray<int>& getMultiplicity() const { return multiplicity; }

    RangedArray<int>& changeMultiplicity() { return multiplicity; }

    RangedArray<double>& changeKnot() { return knot; }

    const RangedArray<double>& getKnot() const { return knot; }
};

#endif
