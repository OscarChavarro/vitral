#include <stddef.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/statistics/SolidTextureStatistics.h"

SolidTextureStatistics::SolidTextureStatistics(
    ArrayList<SolidTextureStatistics *> *partsPerThreadRef)
{
    reset();

    if (partsPerThreadRef == NULL) {
        return;
    }

    for (long i = 0; i < partsPerThreadRef->size(); ++i) {
        /// BORROW: element of `partsPerThreadRef`; valid in this function; never deleted here.
        const SolidTextureStatistics *partRef = partsPerThreadRef->get(i);
        if (partRef == NULL) {
            continue;
        }
        callsToNoise += partRef->callsToNoise;
        callsToDNoise += partRef->callsToDNoise;
    }
}
