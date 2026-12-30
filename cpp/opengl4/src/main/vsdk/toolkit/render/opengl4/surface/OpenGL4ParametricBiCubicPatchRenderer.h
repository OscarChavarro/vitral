#ifndef __OPEN_GL_4_PARAMETRIC_BI_CUBIC_PATCH_RENDERER__
#define __OPEN_GL_4_PARAMETRIC_BI_CUBIC_PATCH_RENDERER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MeshRenderer.h"

class Camera;
class Light;
class ParametricBiCubicPatch;
class RGBImageUncompressed;
class RendererConfiguration;
class SimpleMaterial;

/**
Renders a `ParametricBiCubicPatch` with the GL4 pipeline: the patch is
sampled in a grid of its approximation steps, visible from both sides, and
the mesh is cached by `OpenGL4GeometryRenderer`.

C++ counterpart of Java's `Jogl4ParametricBiCubicPatchRenderer`.
*/
class OpenGL4ParametricBiCubicPatchRenderer {
public:
    /**
    Draws the patch, with the passes selected by the configuration (see
    `OpenGL4MeshRenderer`).

    @param patch patch to draw
    @param camera camera that views the patch
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the patch
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from patch space to world space
    */
    static void draw(ParametricBiCubicPatch* patch, Camera* camera,
        const java::ArrayList<Light*>* lights, const SimpleMaterial* material,
        const RendererConfiguration* quality, RGBImageUncompressed* textureMap,
        RGBImageUncompressed* normalMap, const Matrix4x4d& localTransform);

private:
    OpenGL4ParametricBiCubicPatchRenderer();
};

#endif
