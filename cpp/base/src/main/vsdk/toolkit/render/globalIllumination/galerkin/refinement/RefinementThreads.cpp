#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementThreads.h"

RefinementThreads::RefinementThreads(const int numberOfThreads) : pool(numberOfThreads) {
}

int
RefinementThreads::getNumberOfThreads() const {
    return pool.getNumberOfWorkers();
}

void
RefinementThreads::reportFailure() {
    Logger::reportMessage("RefinementThreads", Logger::FATAL_ERROR, "forBlocks", "A refinement worker failed");
}
