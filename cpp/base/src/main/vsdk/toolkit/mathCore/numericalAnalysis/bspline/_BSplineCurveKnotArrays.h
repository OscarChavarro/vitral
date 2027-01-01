// This is a private header file with template implementations for BSplineCurveAlgorithms
// It replaces the deprecated .gxx macro-based approach with modern C++ templates

#ifndef __B_SPLINE_CURVE_KNOT_ARRAYS__
#define __B_SPLINE_CURVE_KNOT_ARRAYS__

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"

/**
 * Stack-allocated arrays for knot/multiplicity pairs.
 * Size=1: single knot constructor (knotValue, multiplicity)
 * Size=2: Bezier constructor (degree) with knots {0,1} and multiplicities {degree+1, degree+1}
 * @tparam Size number of knots in the array (1 or 2)
 */
template <int Size>
class _BSplineCurveKnotArrays {
public:
    static_assert(Size == 1 || Size == 2, "_BSplineCurveKnotArrays: Size must be 1 or 2");

    /** Constructor for Bezier knots (Size=2) */
    explicit _BSplineCurveKnotArrays(int degree)
        : knotBuffer{0.0, 1.0},
          multiplicityBuffer{degree + 1, degree + 1},
          knot(knotBuffer[0], 1, Size),
          multiplicity(multiplicityBuffer[0], 1, Size)
    {
        static_assert(Size == 2, "_BSplineCurveKnotArrays: the knots of a Bezier curve are 2");
    }

private:
    double knotBuffer[Size];
    int multiplicityBuffer[Size];

    RangedArray<double> knot;
    RangedArray<int> multiplicity;

public:
    const RangedArray<int>& getMultiplicity() const { return multiplicity; }

    RangedArray<int>& changeMultiplicity() { return multiplicity; }

    RangedArray<double>& changeKnot() { return knot; }

    const RangedArray<double>& getKnot() const { return knot; }
};

#endif
