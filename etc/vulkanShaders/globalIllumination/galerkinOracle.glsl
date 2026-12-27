#ifndef GALERKIN_ORACLE_GLSL
#define GALERKIN_ORACLE_GLSL

#include "common/real.glsl"

// The oracle of the Galerkin refinement, with the operations of
// HierarchicalRefinementStrategy::hierarchicRefinementEvaluateInteraction in
// their order, for isotropic clusters and without importance.

// `options` of the settings of the iteration
const uint GALERKIN_OPTION_POWER = 4u;

// InteractionEvaluationCode
const uint ACCURATE_ENOUGH = 0u;
const uint REGULAR_SUBDIVIDE_SOURCE = 1u;
const uint REGULAR_SUBDIVIDE_RECEIVER = 2u;
const uint SUBDIVIDE_SOURCE_CLUSTER = 3u;
const uint SUBDIVIDE_RECEIVER_CLUSTER = 4u;

struct OracleElement {
    bool isCluster;
    bool isLightSource;
    real area;
    uvec2 areaBits; // High and low halves of its double precision number
};

struct OracleSettings {
    real threshold;
    uint options;
    uvec2 minimumArea; // As the areas of the elements
};

real maximumComponent(rvec3 color)
{
    return max(color.x, max(color.y, color.z));
}

// Whether an area is larger than other, by the bits of their double precision
// numbers, which are not negative. The areas of the elements of a symmetric scene
// only differ in their last bits, and a decision by their single precision
// numbers would subdivide the other element
bool isLargerArea(uvec2 a, uvec2 b)
{
    return a.x > b.x || (a.x == b.x && a.y > b.y);
}

// `reflectivity` of the receiver, one for a cluster. `radiance` of the source:
// of a cluster the maximum below it, but for a link to itself, its own
uint askOracle(OracleElement receiver, OracleElement source, rvec3 reflectivity, rvec3 radiance, real error,
    OracleSettings oracle)
{
    precise real threshold = oracle.threshold;
    if ( (oracle.options & GALERKIN_OPTION_POWER) != 0u ) {
        threshold = threshold / (REAL_PI * receiver.area);
    }
    precise rvec3 radianceError = reflectivity * error * radiance;
    if ( !(maximumComponent(abs(radianceError)) > threshold) ) {
        return ACCURATE_ENOUGH;
    }
    if ( !(source.isCluster && source.isLightSource) && isLargerArea(receiver.areaBits, source.areaBits) ) {
        if ( isLargerArea(receiver.areaBits, oracle.minimumArea) ) {
            return receiver.isCluster ? SUBDIVIDE_RECEIVER_CLUSTER : REGULAR_SUBDIVIDE_RECEIVER;
        }
    }
    else if ( source.isCluster ) {
        return SUBDIVIDE_SOURCE_CLUSTER;
    }
    else if ( isLargerArea(source.areaBits, oracle.minimumArea) ) {
        return REGULAR_SUBDIVIDE_SOURCE;
    }
    return ACCURATE_ENOUGH;
}

#endif
