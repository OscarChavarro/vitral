// The direct lights of the scene (point lights), in world coordinates. The
// ambient lights are not among them: they are the data of the
// indirectIllumination/constantAmbient.glsl module.
uniform int numberOfLights;
uniform vec3 lightColorsGlobal[8];
uniform vec3 lightPositionsGlobal[8];
