#ifndef __DOOM_EXAMPLE_DOOM_MAP_BLOCK_GRID_VIEWER__
#define __DOOM_EXAMPLE_DOOM_MAP_BLOCK_GRID_VIEWER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/GlfwLabelImageProvider.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4DoomLineBlockGridRenderer.h"

class Camera;
class DoomMap;

/**
The BLOCKMAP of a map of the Doom engine (`DoomLineBlockGrid`) in the scene of the map that `DoomMapViewer` shows, over
the map as the configuration of the viewer draws it (in its plan view, its wires).

The whole grid (the lump, its header, its offsets or its lists) is the grid with its origin, and the lines of every
list: yellow the two sided ones and red the one sided ones, which stop every body. The offset of a block is that block,
veiled and framed in cyan, with the lines of its list, thick and numbered; a list is the blocks that point to it, with
its lines, and a word of a list is the same with the line of the word in white (the head of a list is read as the line
0). The HUD says the size of the grid, or the blocks, their list and its lines (`OpenGL4DoomLineBlockGridRenderer`).

The plan view (`DoomViewerPlanView`) frames the whole grid, or the selected blocks with what is around them.

C++ port of TypeScript's `DoomMapBlockGridViewer`.
*/
class DoomMapBlockGridViewer
{
  public:
    /// The distance from the selected blocks to the side of the box that the view frames, in map units
    static constexpr double BLOCK_MARGIN = 384.0;

  private:
    GlfwLabelImageProvider labelImageProvider;
    OpenGL4DoomLineBlockGridRenderer renderer;
    const DoomMap *map;
    /// The height of the plane of the figure: the highest ceiling of the map
    double height;
    bool selected;
    int block;
    int list;
    int word;
    /// The selected blocks, none for the whole grid
    java::ArrayList<int> blocks;
    /// The lines of their lists, or of every list
    java::ArrayList<int> lines;
    int selectedLine;

    DoomMapBlockGridViewer(const DoomMapBlockGridViewer &other);
    DoomMapBlockGridViewer &operator=(const DoomMapBlockGridViewer &other);

  public:
    DoomMapBlockGridViewer();

    /**
    Takes the BLOCKMAP of a map, not selected. The map must outlive the selection
    */
    void setMap(const DoomMap &inMap);

    /**
    Selects the whole grid (block and list -1), the block of an offset or a list, with one of its words
    @param inBlock the block of a selected offset, or -1
    @param inList the index of a selected list, in the order of the lump, or -1
    @param inWord the index of a selected word of the list, from its head, or -1
    */
    void select(int inBlock, int inList, int inWord);

    void unselectAll();

    bool hasSelection() const;

    /**
    Whether the grid is selected with that block, list and word
    */
    bool isSelected(int inBlock, int inList, int inWord) const;

    /**
    Puts a camera over the selected blocks, or over the whole grid and the map, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    void lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const;

    /**
    Draws the grid, the selected blocks and their lines over everything that was drawn before. PRE: an OpenGL 4
    context is current.
    */
    void draw(Camera *camera);

    /**
    Draws the rows of the selection in the upper left corner of the view. PRE: an OpenGL 4 context is current.
    */
    void drawHud(int viewportWidth, int viewportHeight);

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the grid is current.
    */
    void dispose();
};

#endif
