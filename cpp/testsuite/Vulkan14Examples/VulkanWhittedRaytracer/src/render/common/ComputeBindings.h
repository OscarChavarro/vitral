#ifndef __COMPUTE_BINDINGS__
#define __COMPUTE_BINDINGS__

/**
Descriptor set 0 of `raytraceCompute.comp` (gpu-compute backend), a push
descriptor set. The `eCas*` bindings are the `CAS_BINDING_*` of
`computeAccelerationStructure.glsl`. Binding 1 held the camera uniform
buffer; the camera now travels in `PushConstantRay`. Binding 10 holds the
traversal counters (`VulkanComputeTraversalCounters`, `CAS_BINDING_COUNTERS`),
written only when the pipeline is created with counters enabled.
*/
enum ComputeBindings {
    eComputeOutImage = 0,
    eComputeVertices = 2,
    eComputeTriangles = 3,
    eComputeMaterials = 4,
    eCasBlasNodes = 5,
    eCasTriangles = 6,
    eCasTlasNodes = 7,
    eCasInstances = 8,
    eComputeMeshes = 9,
    eCasCounters = 10
};

#endif
