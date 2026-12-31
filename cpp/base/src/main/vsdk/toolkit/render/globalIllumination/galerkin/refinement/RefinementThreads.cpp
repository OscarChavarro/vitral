#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementThreads.h"

RefinementThreads::RefinementThreads(const int inNumberOfThreads) :
    numberOfThreads(inNumberOfThreads < 1 ? 1 : inNumberOfThreads)
{
}

int
RefinementThreads::getNumberOfThreads() const {
    return numberOfThreads;
}

void
RefinementThreads::reportFailure() {
    Logger::reportMessage("RefinementThreads", Logger::FATAL_ERROR, "forBlocks", "A refinement worker failed");
}
