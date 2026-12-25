#ifndef __PARAMETRIC_BINDINGS__
#define __PARAMETRIC_BINDINGS__

/**
Descriptor set 0 of the parametric mode shaders (`computeShaders/parametric`),
a push descriptor set shared by all of them: the `PARAMETRIC_BINDING_*` of
`parametricCommon.glsl`. Each primitive type has its own buffer.
*/
enum ParametricBindings {
    eParametricOutImage = 0,
    eParametricRays = 1,
    eParametricHits = 2,
    eParametricPaths = 3,
    eParametricMaterials = 4,
    eParametricSpheres = 5,
    eParametricInfinitePlanes = 6,
    eParametricQueues = 7,
    eParametricQueueCounters = 8,
    eParametricPendingLight = 9
};

#endif
