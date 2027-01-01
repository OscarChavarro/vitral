#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/UnitWeights.h"

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"

/**
 * The shared array. It is made in the first use, so the order in which the static objects are built does not matter, and in dynamic
 * memory, so it does not take the near data segment of Turbo C++ 3.0. It lives until the end of the program.
 */
static const double&
getSharedWeights()
{
    /// OWN: never deleted: it lives until the end of the program.
    static double* sharedArray = NULL;
    if (sharedArray == NULL) {
        double* weights = new double[UnitWeights::getMaximumSize()];
        for (int weightIndex = 0; weightIndex < UnitWeights::getMaximumSize(); weightIndex++) {
            weights[weightIndex] = 1.0;
        }
        sharedArray = weights;
    }
    return sharedArray[0];
}

RangedArray<double>
UnitWeights::forCurve(const int numberOfPoles)
{
    if (numberOfPoles <= getMaximumSize()) {
        return RangedArray<double>(getSharedWeights(), 1, numberOfPoles);
    }
    RangedArray<double> result(1, numberOfPoles);
    result.init(1.0);
    return result;
}

RangedArray2D<double>
UnitWeights::forSurface(const int numberOfUPoles, const int numberOfVPoles)
{
    if ((long)numberOfUPoles * numberOfVPoles <= (long)getMaximumSize()) {
        return RangedArray2D<double>(getSharedWeights(), 1, numberOfUPoles, 1, numberOfVPoles);
    }
    RangedArray2D<double> result(1, numberOfUPoles, 1, numberOfVPoles);
    result.init(1.0);
    return result;
}
