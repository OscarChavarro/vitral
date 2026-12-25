#ifndef HARDWARE_RAYS_GLSL
#define HARDWARE_RAYS_GLSL

// What the stages of the hardware backend of `SimpleRaytracer` share.
//
// The acceleration structure (`VulkanSceneAccelerationStructure`) has an
// instance for each body that is a triangle mesh, whose custom index is the
// body, and up to two instances of boxes, one box for each other body that
// has bounds: there the primitive index is the body. The bodies without
// bounds are not in it.

// Bits of the masks of the instances, by what they do to a shadow ray
const uint MASK_OPAQUE = 1u;
const uint MASK_TRANSMISSIVE = 2u;

// Offsets of the miss shaders
const int MISS_CLOSEST = 0;
const int MISS_SHADOW = 1;

struct ClosestPayload {
    vec3 parameters; // t, u, v
    int element;
    int body; // -1 without a hit
    int leaf; // As `packLeaf`
};

// The transmissive bodies that a shadow ray has already crossed; when they do
// not fit the ray is traced again in software
const int SHADOW_MAXIMUM_BODIES = 8;

struct ShadowPayload {
    float factor;
    int visible; // No opaque body
    int count;
    int bodies[SHADOW_MAXIMUM_BODIES];
};

struct SolidHit {
    vec2 parameters; // u, v
    int element;
    int leaf;
};

int packLeaf(BodyHit hit)
{
    return 2 * (hit.leaf + 1) + (hit.reversed ? 1 : 0);
}

void unpackLeaf(int value, inout BodyHit hit)
{
    hit.leaf = (value >> 1) - 1;
    hit.reversed = (value & 1) != 0;
}

#endif
