#ifndef __OPEN_GL_4_QUADRIC_SURFACE_RENDERER__
#define __OPEN_GL_4_QUADRIC_SURFACE_RENDERER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MeshRenderer.h"

class Camera;
class Light;
class QuadricSurface;
class RGBImageUncompressed;
class RendererConfiguration;
class SimpleMaterial;

/**
Renders a `QuadricSurface` with the GL4 pipeline, from the
`SolidBoundaryTessellator` mesh of its bounds (see
`GeometryTessellator::tessellateSolidBoundary`), cached by `OpenGL4GeometryRenderer`,
identified by the coefficients of the quadric.

C++ counterpart of Java's `Jogl4QuadricSurfaceRenderer`.
*/
class OpenGL4QuadricSurfaceRenderer {
public:
    /**
    Draws the quadric, with the passes selected by the configuration (see
    `OpenGL4MeshRenderer`).

    @param quadric quadric to draw
    @param camera camera that views the quadric
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the quadric
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from quadric space to world space
    */
    static void draw(QuadricSurface* quadric, Camera* camera,
        const java::ArrayList<Light*>* lights, const SimpleMaterial* material,
        const RendererConfiguration* quality, RGBImageUncompressed* textureMap,
        RGBImageUncompressed* normalMap, const Matrix4x4d& localTransform);

private:
    OpenGL4QuadricSurfaceRenderer();
};

#endif
