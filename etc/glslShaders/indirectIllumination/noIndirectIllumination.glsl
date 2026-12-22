// Module of the indirectIllumination slot: no indirect illumination, only
// the direct lights. CPU counterpart: NoIndirectIlluminationProvider.
#include "illumination/illuminationPoint.glsl"

vec3 evaluateIndirectIllumination_noIndirectIllumination(IlluminationPoint point)
{
    return vec3(0.0);
}
