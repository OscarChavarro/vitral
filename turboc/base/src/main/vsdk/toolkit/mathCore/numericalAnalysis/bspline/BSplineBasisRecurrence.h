#ifndef __B_SPLINE_BASIS_RECURRENCE__
#define __B_SPLINE_BASIS_RECURRENCE__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"

class BSplineBasisRecurrence {
public:
    // Shift all homogeneous weights by the same binary exponent. Preserve the smallest nonzero weight.
    static int weightScaleExponent(double minimumMagnitude, double maximumMagnitude);

    // Find a common coordinate origin whose subtraction preserves every pole.
    // The coordinates of the poles, whose number is positive, are contiguous.
    /// BORROW: `poles`, `origin`: valid during the call; never deleted here.
    static void controlPolygonOrigin(
        const size_t numberOfPoles, const size_t dimension, const double* poles, double* origin);

    // Subtract the common coordinate origin from the control polygon.
    /// BORROW: `poles`, `origin`: valid during the call; never deleted here.
    static void translateControlPolygon(
        const size_t numberOfPoles, const size_t dimension, double* poles, double* origin);

    // Evaluate the shared basis recurrence. Local knots use exact knot distances for both weights.
    // Local callers request the rows they need and provide a positive middle knot span.
    // This mode stores degree d in row d + 1; it requires derivative request zero.
    // Local evaluation returns 3 when a scalar basis product loses its normal exponent range.
    static int evaluateBSplineBasis(const BOOLEAN localSpanOnly, const int derivativeRequest, const int order,
        const RangedArray<double>& flatKnots, const double parameter, int& firstIndex, RangedArray2D<double>& basis,
        BOOLEAN periodic);
};

#endif
