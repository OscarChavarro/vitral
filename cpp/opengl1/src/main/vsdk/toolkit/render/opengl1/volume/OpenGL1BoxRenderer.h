#ifndef __OPEN_GL_1_BOX_RENDERER__
#define __OPEN_GL_1_BOX_RENDERER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MeshRenderer.h"

class Box;
class Camera;
class Light;
class RGBImageUncompressed;
class RendererConfiguration;
class SimpleMaterial;

/**
Renders a `Box` with the OpenGL 1.2 pipeline: it is tessellated by `GeometryTessellator`
into its six faces, with the texture layout of `Jogl2BoxRenderer`, and the
mesh is cached by `OpenGL1GeometryRenderer`, identified by the size of the
box.

OpenGL 1.2 (fixed function) counterpart of Java's `Jogl4BoxRenderer`, mirroring
`OpenGL1BoxRenderer`.
*/
class OpenGL1BoxRenderer {
public:
    /**
    Draws the box, with the passes selected by the configuration (see
    `OpenGL1MeshRenderer`).

    @param box box to draw
    @param camera camera that views the box
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the box
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from box space to world space
    */
    static void draw(Box* box, Camera* camera,
        const java::ArrayList<Light*>* lights, const SimpleMaterial* material,
        const RendererConfiguration* quality, RGBImageUncompressed* textureMap,
        RGBImageUncompressed* normalMap, const Matrix4x4d& localTransform);

private:
    OpenGL1BoxRenderer();
};

#endif
