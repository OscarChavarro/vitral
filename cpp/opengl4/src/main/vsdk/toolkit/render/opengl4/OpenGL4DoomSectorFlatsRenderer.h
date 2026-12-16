#ifndef __OPEN_GL_4_DOOM_SECTOR_FLATS_RENDERER__
#define __OPEN_GL_4_DOOM_SECTOR_FLATS_RENDERER__

#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo2DDrawListRenderer.h"

class DoomMapMedia;
class DoomPicture;
class DoomSector;
class DoomSkyBackground;
class LabelImageProvider;
class OpenGL4DoomImageRenderer;
class RGBImageUncompressed;

/**
Draws the flats of a `DoomSector` over a viewport, as a HUD: its ceiling over
its floor, in the upper left corner where `DoomSectorFlatsPainter` places
them, each one with its name, with the images of the renderer of the map
(`OpenGL4DoomImageRenderer`) at a tic of their animations, and the picture of
the sky of the map where the flat is the one of the sky. The texels are drawn
as squares, without interpolation. The viewport starts at the lower left
corner of the surface. The state of OpenGL it changes is restored.

C++ counterpart of TypeScript's `WebGLDoomSectorFlatsRenderer`, with the GL4
core pipeline.
*/
class OpenGL4DoomSectorFlatsRenderer {
private:
    OpenGL4Gizmo2DDrawListRenderer backgroundRenderer;
    OpenGL4Gizmo2DDrawListRenderer frameRenderer;
    Gizmo2DDrawList list;
    /// The sky drawn last, and its RGB copy (owned)
    const DoomPicture* skyPicture;
    RGBImageUncompressed* skyImage;

    /**
    Keeps an RGB copy of the sky of a media, and releases the one of the media
    before
    */
    void updateSky(const DoomMapMedia& media);
    void releaseSky();
    void drawFlats(const DoomSector& sector, const DoomSkyBackground& sky,
                   OpenGL4DoomImageRenderer& images, int tic,
                   int viewportWidth, int viewportHeight);

    OpenGL4DoomSectorFlatsRenderer(const OpenGL4DoomSectorFlatsRenderer& other);
    OpenGL4DoomSectorFlatsRenderer& operator=(
        const OpenGL4DoomSectorFlatsRenderer& other);

public:
    /**
    @param provider rasterizer of the names of the flats (not owned)
    */
    explicit OpenGL4DoomSectorFlatsRenderer(LabelImageProvider* provider);
    ~OpenGL4DoomSectorFlatsRenderer();

    /**
    PRE: an OpenGL 4 context is current.
    @param sector the sector whose flats are drawn
    @param sky the sky of the map of the sector
    @param media the media of the map of the sector, with the picture of its
    sky
    @param images the images of the map of the sector
    @param tic the tic of the animations, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const DoomSector& sector, const DoomSkyBackground& sky,
              const DoomMapMedia& media, OpenGL4DoomImageRenderer& images,
              int tic, int viewportWidth, int viewportHeight);

    /**
    Deletes the textures of the names and of the sky.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
