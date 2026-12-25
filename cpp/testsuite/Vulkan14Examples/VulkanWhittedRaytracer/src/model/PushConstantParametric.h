#ifndef __PUSH_CONSTANT_PARAMETRIC__
#define __PUSH_CONSTANT_PARAMETRIC__

#include <cstdint>

#include "model/PushConstantRay.h"

/**
Push constants of the parametric mode, byte for byte the
`PushConstantParametric` of `parametricCommon.glsl`: the push constants of
the mesh backends, the queue of the current dispatch, the frame constants,
the primitive count of each type and the tile. 256 bytes, the most that
Vulkan 1.4 guarantees.
*/
class PushConstantParametric {
  public:
    PushConstantRay ray;
    /** Ray of pixel 0 of the queue entries: 0 primary, pixels shadow */
    int32_t firstRay{0};
    /** Queue read by the dispatch (sized by parametricQueueDispatch) */
    int32_t queue{0};
    /** Shadow rays: parametricIntersect stops at the first hit;
    parametricQueueDispatch: bit mask of the queues to empty */
    int32_t anyHitOrResetMask{0};
    /** parametricQueueDispatch: bit mask of the queues to size;
    parametricShade: bounce (0 starts the paths) */
    int32_t sizeMaskOrBounce{0};
    /** Pixels of the tile */
    int32_t pixels{0};
    /** Queue the shading appends the paths that go on to */
    int32_t appendQueue{0};
    int32_t maxWorkGroupCountX{0};
    /** Queue the shading appends the shadow rays to */
    int32_t shadowAppendQueue{0};
    int32_t sphereCount{0};
    int32_t infinitePlaneCount{0};
    int32_t unused2[2]{0, 0};
    /** Image position of the first pixel of the tile, and its width */
    int32_t tileX{0};
    int32_t tileY{0};
    int32_t tileWidth{0};
    int32_t unused3{0};
};

static_assert(sizeof(PushConstantParametric) == 256,
    "PushConstantParametric must match parametricCommon.glsl (std430, 256 bytes)");

#endif
