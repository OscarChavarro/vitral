#include <cstdio>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4IlluminationUniforms.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ShaderUniforms.h"

const int OpenGL4IlluminationUniforms::MAX_LIGHTS;

int OpenGL4IlluminationUniforms::setSceneLights(unsigned int programId, const java::ArrayList<Light*>* lights)
{
    int directLights = 0;
    double ambientR = 0.0;
    double ambientG = 0.0;
    double ambientB = 0.0;
    char name[64];
    for ( long int i = 0; lights != nullptr && i < lights->size(); i++ ) {
        const Light* light = lights->get(i);
        if ( light == nullptr ) {
            continue;
        }
        if ( light->isAmbient() ) {
            const ColorRgb& emission = light->getEmission();
            ambientR += emission.r();
            ambientG += emission.g();
            ambientB += emission.b();
            continue;
        }
        if ( directLights < MAX_LIGHTS ) {
            std::snprintf(name, sizeof(name), "lightPositionsGlobal[%d]", directLights);
            OpenGL4ShaderUniforms::setVector3(programId, name, light->getPosition());
            std::snprintf(name, sizeof(name), "lightColorsGlobal[%d]", directLights);
            OpenGL4ShaderUniforms::setVector3(programId, name, light->getEmission());
        }
        directLights++;
    }
    OpenGL4ShaderUniforms::setInt(programId, "numberOfLights",
        directLights < MAX_LIGHTS ? directLights : MAX_LIGHTS);
    OpenGL4ShaderUniforms::setVector3(programId, "ambientLightsEmission", ColorRgb(ambientR, ambientG, ambientB));
    return directLights;
}
