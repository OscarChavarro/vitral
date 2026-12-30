#ifndef __OPEN_GL_1_CONE_RENDERER__
#define __OPEN_GL_1_CONE_RENDERER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MeshRenderer.h"

class Camera;
class Cone;
class Light;
class RGBImageUncompressed;
class RendererConfiguration;
class SimpleMaterial;

/**
Renders a `Cone` (also cylinders and truncated cones) with the GL4
pipeline: it is tessellated by `GeometryTessellator` into its side and its caps, and
the mesh is cached by `OpenGL1GeometryRenderer`, identified by the parameters
of the cone.

OpenGL 1.2 (fixed function) counterpart of Java's `Jogl4ConeRenderer`, mirroring
`OpenGL1ConeRenderer`.
*/
class OpenGL1ConeRenderer {
public:
    /**
    Draws the cone, with the passes selected by the configuration (see
    `OpenGL1MeshRenderer`).

    @param cone cone to draw
    @param camera camera that views the cone
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the cone
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from cone space to world space
    */
    static void draw(Cone* cone, Camera* camera,
        const java::ArrayList<Light*>* lights, const SimpleMaterial* material,
        const RendererConfiguration* quality, RGBImageUncompressed* textureMap,
        RGBImageUncompressed* normalMap, const Matrix4x4d& localTransform);

private:
    OpenGL1ConeRenderer();
};

#endif
