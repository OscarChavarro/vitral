#ifndef __RAY_TRACING_STAGE_INDICES__
#define __RAY_TRACING_STAGE_INDICES__

enum RayTracingStageIndices {
    eRaygen,
    eMiss,
    eMiss2,
    eClosestHitOpaque,
    eClosestHitGlass,
    eShaderGroupCount
};

#endif
