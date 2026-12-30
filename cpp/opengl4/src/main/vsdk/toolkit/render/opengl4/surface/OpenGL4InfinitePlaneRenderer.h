#ifndef __OPEN_GL_4_INFINITE_PLANE_RENDERER__
#define __OPEN_GL_4_INFINITE_PLANE_RENDERER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MeshRenderer.h"

class Camera;
class InfinitePlane;
class Light;
class RGBImageUncompressed;
class RendererConfiguration;
class SimpleMaterial;

/**
Renders an `InfinitePlane` with the GL4 pipeline. As in
`Jogl2InfinitePlaneRenderer`, a finite part of the plane is shown: a square
of `GeometryTessellator::INFINITE_PLANE_SIZE` units centered at the point of the plane closest to the origin,
divided into `GeometryTessellator::INFINITE_PLANE_TILES` squared cells. The square is visible from both sides.
The bounding volume of an infinite plane is infinite, so the bounding volume
and the selection corners are drawn around the square shown.

C++ counterpart of Java's `Jogl4InfinitePlaneRenderer`.
*/
class OpenGL4InfinitePlaneRenderer {
public:
    /**
    Draws the plane, with the passes selected by the configuration (see
    `OpenGL4MeshRenderer`).

    @param plane plane to draw
    @param camera camera that views the plane
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the plane
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from plane space to world space
    */
    static void draw(InfinitePlane* plane, Camera* camera,
        const java::ArrayList<Light*>* lights, const SimpleMaterial* material,
        const RendererConfiguration* quality, RGBImageUncompressed* textureMap,
        RGBImageUncompressed* normalMap, const Matrix4x4d& localTransform);

    /**
    Draws the mesh of the square shown for a plane. Its bounding volume is
    infinite, so the bounding volume and the selection corners are drawn
    around the square instead.

    @param mesh mesh of the plane, built by `GeometryTessellator`
    @param plane plane to draw
    @param camera camera that views the plane
    @param lights lights of the scene, or null or empty to use a light at the camera
    @param material material of the plane
    @param quality bits of rendering configuration
    @param textureMap texture, or null
    @param normalMap normal (bump) map, or null
    @param localTransform transformation from plane space to world space
    */
    static void drawMesh(OpenGL4MeshRenderer::Mesh* mesh, InfinitePlane* plane,
        Camera* camera, const java::ArrayList<Light*>* lights,
        const SimpleMaterial* material, const RendererConfiguration* quality,
        RGBImageUncompressed* textureMap, RGBImageUncompressed* normalMap,
        const Matrix4x4d& localTransform);

    /**
    @param plane a plane
    @param outMinMax the bounding box of the square shown for the plane, as
    given by `Geometry::getMinMax()`
    */
    static void calculateShownMinMax(const InfinitePlane& plane,
                                     double outMinMax[6]);

private:
    OpenGL4InfinitePlaneRenderer();
};

#endif
