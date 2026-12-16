#ifndef __OPENGL4_DOOM_SURFACE_LIST_RENDERER__
#define __OPENGL4_DOOM_SURFACE_LIST_RENDERER__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomSurfaceRenderer.h"

class Camera;
class DoomMapSurfaces;
class OpenGL4DoomImageRenderer;
class RendererConfiguration;

/**
Draws some surfaces of a map of the Doom engine (a DoomMapSurfaces, such as the
ones of a sector, `DoomMapSurfaces::ofSector`) with the images of the map, as
the chain of OpenGL4DoomRenderer draws all of them: one mesh for each kind,
image, light level and scroll, tinted as the floors, the ceilings and the
walls of that chain when the textures are off or the image is missing, with
the animated images and the walls that scroll as they are at a tic. It is not
a link of a chain: its owner draws it with the configuration it wants, so
that a part of a map may be drawn in another way than the rest.

It keeps the GPU copies of its meshes: release them with the OpenGL context
that drew them current.

C++ counterpart of TypeScript's `WebGLDoomSurfaceListRenderer`, with the GL4
core pipeline; its meshes are the batches and the pieces of
OpenGL4DoomSurfaceRenderer.
*/
class OpenGL4DoomSurfaceListRenderer
{
  private:
    OpenGL4DoomImageRenderer &images;
    java::ArrayList<OpenGL4DoomSurfaceRenderer::Piece> pieces;
    int triangleCount;

    /**
    The meshes of the surfaces of a kind, one for each image, light level and scroll
    */
    void build(const DoomMapSurfaces &surfaces, int kind);
    /**
    A light level of 0 still shows the surface a little
    */
    static double levelOf(int light);
    static SimpleMaterial plainMaterialOf(const ColorRgb &tint, int light);
    static SimpleMaterial texturedMaterialOf(int light);

    OpenGL4DoomSurfaceListRenderer(const OpenGL4DoomSurfaceListRenderer &other);
    OpenGL4DoomSurfaceListRenderer &operator=(const OpenGL4DoomSurfaceListRenderer &other);

  public:
    /**
    @param surfaces the surfaces to draw, as they are now
    @param inImages the images of the map, which must outlive the renderer
    */
    OpenGL4DoomSurfaceListRenderer(const DoomMapSurfaces &surfaces, OpenGL4DoomImageRenderer &inImages);
    /**
    Deletes the meshes; their GPU copies must have been released before (release)
    */
    ~OpenGL4DoomSurfaceListRenderer();

    int getTriangleCount() const;
    /**
    Whether some surface scrolls
    */
    bool hasScrollingSurfaces() const;
    /**
    Whether some image is a frame of an animation, which changes every
    DoomPictureAnimationRangeUtil::TICS_PER_FRAME tics
    */
    bool hasAnimatedImages() const;
    /**
    Draws the surfaces with a configuration, with the images as they are at a
    tic, from 0. PRE: an OpenGL 4 context is current.
    */
    void draw(Camera *camera, const RendererConfiguration *quality, int tic);
    /**
    Releases the GPU copies of the meshes. PRE: the OpenGL context that drew them is current.
    */
    void release();
};

inline int OpenGL4DoomSurfaceListRenderer::getTriangleCount() const
{
    return triangleCount;
}

#endif
