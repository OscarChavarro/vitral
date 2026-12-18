#ifndef __OPN_GL_1_DOOM_BLK_GRID_RNDR__
#define __OPN_GL_1_DOOM_BLK_GRID_RNDR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"

class Camera;
class DoomLineBlockGrid;
class DoomMap;
class LabelImageProvider;

/**
The OpenGL 1 member of the family of the `DoomLineBlockGridRenderer`s.

Draws the BLOCKMAP of a map of the Doom engine in the scene of the map: the
grid, the selected blocks and the lines of their lists (or of every list)
that `DoomLineBlockGridPainter` makes, with `OpenGL1Gizmo3DDrawListRenderer`,
and over the whole view their words, with `OpenGL1Gizmo2DDrawListRenderer`,
with the fixed function pipeline. The figure is drawn without the depth test,
in the order the painter adds its parts, so that it is over what was drawn
before and each part is over the ones before it. The HUD (drawHud) writes the
rows of `DoomLineBlockGridPainter::paintHud` in the upper left corner of the
view.

C++ port note: counterpart, for the fixed function pipeline, of the
`WebGLDoomLineBlockGridRenderer` of the TypeScript port.
*/
class OpenGL1DoomLineBlockGridRenderer {
private:
    OpenGL1Gizmo2DDrawListRenderer labelRenderer;
    Gizmo3DDrawList solids;
    Gizmo2DDrawList labels;

    OpenGL1DoomLineBlockGridRenderer(
        const OpenGL1DoomLineBlockGridRenderer& other);
    OpenGL1DoomLineBlockGridRenderer& operator=(
        const OpenGL1DoomLineBlockGridRenderer& other);

public:
    /**
    @param provider rasterizer of the words of the figure and of the rows of
    the HUD (not owned)
    */
    explicit OpenGL1DoomLineBlockGridRenderer(LabelImageProvider* provider);

    /**
    Draws the grid with some blocks and lines over the whole viewport of a
    camera.
    PRE: an OpenGL 1 context is current.
    @param blocks the selected blocks, none for the whole grid
    @param lines the lines of the lists of the selected blocks, or of every
    list for the whole grid
    @param selectedLine the line of a selected word, drawn in white, or -1
    @param height the height of the plane of the figure, in map units
    */
    void draw(Camera* camera, const DoomLineBlockGrid& grid,
              const DoomMap& map, const ArrayList<long>& blocks,
              const ArrayList<long>& lines, long selectedLine,
              double height);

    /**
    Writes the grid, or the selected blocks and their list, in the upper left
    corner of the view.
    PRE: an OpenGL 1 context is current.
    @param block the block of a selected offset, or -1
    @param list the index of a selected list, or -1
    @param word the index of a selected word of the list, or -1
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void drawHud(const DoomLineBlockGrid& grid, const DoomMap& map,
                 long block, long list, long word, int viewportWidth,
                 int viewportHeight);

    /**
    Deletes the textures of the labels.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
