#ifndef __UNIT_WEIGHTS__
#define __UNIT_WEIGHTS__

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"

/**
 * Weights of the poles of a curve or a surface that is not rational: all of them are 1.
 *
 * The arrays are views of a constant one that all the curves and surfaces share, so they take no memory; only one that is
 * larger than getMaximumSize has its own memory. Do not modify their elements.
 */
class UnitWeights {
public:
    /** Number of elements of the shared array. */
    static constexpr int getMaximumSize() { return 2049; }

    /** Weights with indices from 1 to numberOfPoles. */
    static RangedArray<double> forCurve(int numberOfPoles);

    /** Weights with indices from 1 to numberOfUPoles and from 1 to numberOfVPoles. */
    static RangedArray2D<double> forSurface(int numberOfUPoles, int numberOfVPoles);
};

#endif
