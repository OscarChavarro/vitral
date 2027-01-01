#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/UnitWeights.h"

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"

namespace {
class SharedArray {
private:
    double data[UnitWeights::getMaximumSize()];

public:
    SharedArray()
    {
        for (double& weight : data) {
            weight = 1.0;
        }
    }

    const double& getFirst() const { return data[0]; }
};

/** Made in the first use, so the order in which the static objects are built does not matter. */
const double&
getSharedWeights()
{
    static const SharedArray SHARED_ARRAY;
    return SHARED_ARRAY.getFirst();
}
} // namespace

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
    if (numberOfUPoles * numberOfVPoles <= getMaximumSize()) {
        return RangedArray2D<double>(getSharedWeights(), 1, numberOfUPoles, 1, numberOfVPoles);
    }
    RangedArray2D<double> result(1, numberOfUPoles, 1, numberOfVPoles);
    result.init(1.0);
    return result;
}
