#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/FormFactorWorkspace.h"

// Definition of the constant, needed when it is bound to a reference (C++11)
constexpr int FormFactorWorkspace::MAXIMUM_CUBATURE_NODES;

FormFactorWorkspace::FormFactorWorkspace(RenderRayStatistics *inShadowStatisticsRef):
    lastReceiverRef(nullptr),
    lastSourceRef(nullptr),
    receiverCubatureRuleRef(nullptr),
    sourceCubatureRuleRef(nullptr),
    receiverNodes(),
    sourceNodes(),
    kernel(),
    maximumKernelValue(0.0),
    visibilityCount(0),
    shadowStatisticsRef(inShadowStatisticsRef),
    deferredNodesTooCloseRef(nullptr)
{
    for ( int i = 0; i < FormFactorWorkspace::MAXIMUM_CUBATURE_NODES; i++ ) {
        for ( int j = 0; j < FormFactorWorkspace::MAXIMUM_CUBATURE_NODES; j++ ) {
            kernel[i][j] = 0.0;
        }
    }
}
