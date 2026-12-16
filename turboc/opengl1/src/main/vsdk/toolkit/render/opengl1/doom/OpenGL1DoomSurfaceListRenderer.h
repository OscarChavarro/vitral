#ifndef __OPENGL1_DOOM_SURFACE_LIST__
#define __OPENGL1_DOOM_SURFACE_LIST__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomSurfaceRenderer.h"

class Camera;
class DoomMapSurfaces;
class OpenGL1DoomImageRenderer;
class RendererConfiguration;

/**
Draws some surfaces of a map of the Doom engine (a DoomMapSurfaces, such as the
ones of a sector, `DoomMapSurfaces::ofSector`) with the images of the map, as
the chain of OpenGL1DoomRenderer draws all of them: one mesh for each kind,
image, light level and scroll, tinted as the floors, the ceilings and the
walls of that chain when the textures are off or the image is missing, with
the animated images and the walls that scroll as they are at a tic. It is not
a link of a chain: its owner draws it with the configuration it wants, so
that a part of a map may be drawn in another way than the rest.

It keeps the GPU copies of its meshes: release them with the context that
drew them.

C++ port note: counterpart, for the fixed function pipeline, of the
`WebGLDoomSurfaceListRenderer` of the TypeScript port, built as
OpenGL1DoomSurfaceRenderer, whose batches and pieces it uses.
*/
class OpenGL1DoomSurfaceListRenderer
{
  private:
    OpenGL1DoomImageRenderer &images;
    ArrayList<OpenGL1DoomSurfaceRenderer::Piece> pieces;
    long triangleCount;

    /**
    The meshes of the surfaces of a kind, one for each image, light level and scroll
    */
    void build(const DoomMapSurfaces &surfaces, long kind);

    /**
    The tints of the floors, the ceilings and the walls, as their renderers have them
    */
    static ColorRgb tintOf(long kind);

    /**
    A light level of 0 still shows the surface a little
    */
    static double levelOf(long light);

    static SimpleMaterial plainMaterialOf(const ColorRgb &tint, long light);
    static SimpleMaterial texturedMaterialOf(long light);

    OpenGL1DoomSurfaceListRenderer(const OpenGL1DoomSurfaceListRenderer &other);
    OpenGL1DoomSurfaceListRenderer &operator=(const OpenGL1DoomSurfaceListRenderer &other);

  public:
    /**
    @param surfaces the surfaces to draw, as they are now
    @param inImages the images of the map, which must outlive the renderer
    */
    OpenGL1DoomSurfaceListRenderer(const DoomMapSurfaces &surfaces, OpenGL1DoomImageRenderer &inImages);

    /**
    Deletes the meshes. PRE: release was called first, with the context that drew them current
    */
    ~OpenGL1DoomSurfaceListRenderer();

    long getTriangleCount() const;

    /**
    Whether some surface scrolls
    */
    BOOLEAN hasScrollingSurfaces() const;

    /**
    Whether some image is a frame of an animation, which changes every
    DoomPictureAnimationRange::TICS_PER_FRAME tics
    */
    BOOLEAN hasAnimatedImages() const;

    /**
    Draws the surfaces with a configuration, with the images as they are at a tic, from 0. PRE: an OpenGL 1
    context is current.
    */
    void draw(Camera *camera, const RendererConfiguration *quality, long tic);

    /**
    Releases the GPU copies of the meshes. PRE: the context that drew them is current.
    */
    void release();
};

inline long OpenGL1DoomSurfaceListRenderer::getTriangleCount() const
{
    return triangleCount;
}

#endif
