// Module of the indirectIllumination slot: the classical ambient heuristic,
// the ambient coefficient of the material times the sum of the emissions of
// the ambient lights of the scene. CPU counterpart: ConstantAmbientProvider.
#include "illumination/illuminationPoint.glsl"

// Ambient coefficient of the material
uniform vec3 ambientColor;
// Sum of the emissions of the ambient lights of the scene
uniform vec3 ambientLightsEmission;

vec3 evaluateIndirectIllumination_constantAmbient(IlluminationPoint point)
{
    return ambientColor * ambientLightsEmission;
}
