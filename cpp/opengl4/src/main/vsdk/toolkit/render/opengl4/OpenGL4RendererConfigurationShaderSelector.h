#ifndef __OPEN_GL_4_RENDERER_CONFIGURATION_SHADER_SELECTOR__
#define __OPEN_GL_4_RENDERER_CONFIGURATION_SHADER_SELECTOR__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/render/glsl/GlslProgramComposition.h"

class RendererConfiguration;

/**
Selects the GLSL program (from the files of `etc/glslShaders`) that presents
the shading type of a `RendererConfiguration`: constant (no light), flat,
Gouraud, Phong or Cook-Torrance, with texture and bump map variants, and
with the modules of its indirect illumination schemes in the
`indirectIllumination` slot. Each program is built the first time it is
needed, and kept by the key of its `GlslProgramComposition`: only the
combinations that are used are compiled. The files are the same ones the
Java GL4 pipeline uses.

C++ counterpart of Java's `Jogl4RendererConfigurationShaderSelector`.
*/
class OpenGL4RendererConfigurationShaderSelector {
public:
    /**
    @param quality configuration to present, or null for a constant color
    @param hasTexture true if a diffuse texture is available
    @param hasNormalMap true if a normal (bump) map is available
    @return the program, or 0 if its shader files could not be built
    */
    static unsigned int selectSurfaceShaderProgram(
        const RendererConfiguration* quality, bool hasTexture,
        bool hasNormalMap);

    /**
    Uses a program, setting the uniforms common to every program: the
    projection, the diffuse color, the texture and vertex colors switches and
    the texture units of the samplers.
    */
    static void activateShader(unsigned int programId,
                               const Matrix4x4d& modelViewProjection,
                               const RendererConfiguration* quality,
                               float diffuseR, float diffuseG, float diffuseB);

    static void deactivateShader();

    /**
    Releases the programs. PRE: the context that built them is current.
    */
    static void dispose();

    /**
    @return the composition of the two files with the modules of the
    indirect illumination schemes of `quality` (the constant ambient term
    when `quality` is null)
    */
    static GlslProgramComposition compose(const char* vertexFile, const char* pixelFile,
                                          const RendererConfiguration* quality);

    /**
    @return the program of `composition`, built the first time it is asked
    for, or 0 if its shader files could not be built
    */
    static unsigned int obtainProgram(const GlslProgramComposition& composition);

private:
    // The programs built, by the keys of their compositions
    static java::ArrayList<java::String> programKeys;
    static java::ArrayList<unsigned int> programIds;

    OpenGL4RendererConfigurationShaderSelector() {}
};

#endif
