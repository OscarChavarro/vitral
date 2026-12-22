#ifndef __OPEN_GL_4_ILLUMINATION_UNIFORMS__
#define __OPEN_GL_4_ILLUMINATION_UNIFORMS__

#include "java/util/ArrayList.h"

class Light;

/**
Sets the uniforms of the lights of a scene in the lit GLSL programs (the
files that include `illumination/sceneLights.glsl` and declare the
`indirectIllumination` slot), with the semantics of the CPU shaders: the
direct lights are sampled by the program, and the ambient lights are the
data of the constant ambient module (`ambientLightsEmission`), never point
lights.
*/
class OpenGL4IlluminationUniforms {
  public:
    /** Size of the light arrays of `illumination/sceneLights.glsl` */
    static const int MAX_LIGHTS = 8;

    /**
    Sets `numberOfLights`, `lightPositionsGlobal` and `lightColorsGlobal`
    with the first `MAX_LIGHTS` direct lights of `lights`, and
    `ambientLightsEmission` with the sum of the emissions of its ambient
    lights. PRE: `programId` is the current program.
    @param lights the lights, or null for none
    @return the number of direct lights of `lights`, which may be more than
    the ones the program receives
    */
    static int setSceneLights(unsigned int programId, const java::ArrayList<Light*>* lights);

  private:
    OpenGL4IlluminationUniforms() {}
};

#endif
