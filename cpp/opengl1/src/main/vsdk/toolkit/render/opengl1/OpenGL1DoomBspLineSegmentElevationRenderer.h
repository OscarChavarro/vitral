#ifndef __OPEN_GL_1_DOOM_BSP_LINE_SEGMENT_ELEVATION_RENDERER__
#define __OPEN_GL_1_DOOM_BSP_LINE_SEGMENT_ELEVATION_RENDERER__

#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomLineSideElevationRenderer.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"

class DoomBspLineSegmentElevation;
class LabelImageProvider;
class OpenGL1DoomImageRenderer;

/**
The OpenGL 1 member of the family of the `DoomBspLineSegmentElevationRenderer`s
(`WebGLDoomBspLineSegmentElevationRenderer`,
`OpenGL4DoomBspLineSegmentElevationRenderer`,
`OpenGL1DoomBspLineSegmentElevationRenderer`).

Draws a `DoomBspLineSegmentElevation` over a viewport, as a HUD: the wall of
the side of the line of a line segment of the BSP of a map of the Doom engine,
with `OpenGL1DoomLineSideElevationRenderer`, the renderer of the elevations of
the sides, and over it the span of the line segment that
`DoomBspLineSegmentElevationPainter` marks (the veil over the rest of the
wall, the cuts of the BSP, the frame of the span and its name), with
`OpenGL1Gizmo2DDrawListRenderer`.

C++ port of TypeScript's `WebGLDoomBspLineSegmentElevationRenderer`, with the
OpenGL 1 fixed function pipeline.
*/
class OpenGL1DoomBspLineSegmentElevationRenderer {
private:
    OpenGL1DoomLineSideElevationRenderer sideRenderer;
    OpenGL1Gizmo2DDrawListRenderer spanRenderer;
    Gizmo2DDrawList list;

    OpenGL1DoomBspLineSegmentElevationRenderer(
        const OpenGL1DoomBspLineSegmentElevationRenderer& other);
    OpenGL1DoomBspLineSegmentElevationRenderer& operator=(
        const OpenGL1DoomBspLineSegmentElevationRenderer& other);

public:
    /**
    @param provider rasterizer of the names of the side and of the line
    segment (not owned)
    */
    explicit OpenGL1DoomBspLineSegmentElevationRenderer(
        LabelImageProvider* provider);

    /**
    PRE: an OpenGL 1 context is current.
    @param elevation the wall of the side and the span of the line segment
    @param images the images of the map of the line segment
    @param tic the tic of the animations, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const DoomBspLineSegmentElevation& elevation,
              OpenGL1DoomImageRenderer& images, int tic, int viewportWidth,
              int viewportHeight);

    /**
    Deletes the textures of the names.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
