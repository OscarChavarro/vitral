#ifndef __DOOM_LINE_BLOCK_GRID_PAINT__
#define __DOOM_LINE_BLOCK_GRID_PAINT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class Bounds2Di;
class Camera;
class CameraRaySampler;
class DoomLineBlockGrid;
class DoomMap;
class Gizmo2DDrawList;
class Gizmo3DDrawList;
class Vector2Di;

/**
Presents the BLOCKMAP of a map of the Doom engine (DoomLineBlockGrid) as a
figure of the XY plane at a height of the map:

- the grid: a thin gray line between its blocks, a white border, and a white
  square at its origin with `origin (x, y)` beside it;
- the selected blocks, filled with a veil of cyan and framed in cyan, with
  their numbers (`block 37`) inside their lower left corners;
- the lines of their lists (or of every list, for the whole grid): yellow the
  two sided ones and red the one sided ones, which stop every body, and white
  the line of a selected word; with their numbers beside their middles, when
  some blocks are selected.

Every part is made of triangles of the plane z = height, as wide in pixels at
any distance as its constant says (DoomBspNodePainter::addBand), added in that
order, so that a backend that draws them without the depth test, in their
order, puts each one over the ones before it.

The HUD (paintHud) writes the grid, or the selected blocks and their lists, in
the upper left corner of the view, under the name of the map, where the table
of a leaf goes (DoomBspLeafPainter).

The backends that draw the lists are the `DoomLineBlockGridRenderer`s of each
adapter (`OpenGL1DoomLineBlockGridRenderer`...).

C++ port of Java's `vsdk.toolkit.render.doom.DoomLineBlockGridPainter`.
*/
class DoomLineBlockGridPainter
{
  public:
    /// The thickness of the lines between the blocks and of the border of the grid, in pixels
    static const double GRID_WIDTH;
    static const double BORDER_WIDTH;
    /// The thickness of the frame of a selected block, in pixels
    static const double BLOCK_FRAME_WIDTH;
    /// The opacity of the veil of a selected block
    static const double BLOCK_VEIL_OPACITY;
    /// The thickness of the lines of every list, and of the lines of the lists of the selected blocks, in pixels
    static const double LINE_WIDTH;
    static const double BLOCK_LINE_WIDTH;
    /// The side of the square of the origin, in pixels
    static const double ORIGIN_SIZE;
    enum { FONT_SIZE = 18 };
    /// The distance from a point to its words, in pixels
    static const double LABEL_GAP;
    /// The most numbers of lines in a row of the HUD
    enum { NUMBERS_PER_ROW = 12 };

  private:
    static const ColorRgb GRAY;
    static const ColorRgb WHITE;
    static const ColorRgb CYAN;
    static const ColorRgb YELLOW;
    static const ColorRgb RED;

    // No instances
    DoomLineBlockGridPainter();

    /// BORROW: `rowsRef`, `colorsRef`: valid during the call; never deleted here.
    static void addHudRows(ArrayList<String> *rowsRef, ArrayList<ColorRgb> *colorsRef, const DoomLineBlockGrid &grid,
                           const DoomMap &map, long block, long list, long word);

    /**
    What a word of a list is: a line, the head of the list or its end
    */
    static String wordName(const DoomLineBlockGrid &grid, long list, long word);

    /// BORROW: `rowsRef`, `colorsRef`, `titleRef`: valid during the call; never deleted here.
    static void addNumberRows(ArrayList<String> *rowsRef, ArrayList<ColorRgb> *colorsRef, const char *titleRef,
                              const ArrayList<long> &values, const ColorRgb &color);

    static String numbers(const ArrayList<long> &values, long first, long last);

    static String pointName(const Vector2Di &point);

    /// BORROW: `rowsRef`, `colorsRef`: valid during the call; never deleted here.
    static void addRow(ArrayList<String> *rowsRef, ArrayList<ColorRgb> *colorsRef, const String &row,
                       const ColorRgb &color);

    /// BORROW: `outRef`, `cameraRef`: valid during the call; never deleted here.
    static void addLabel(Gizmo2DDrawList *outRef, double x, double y, double height, Camera *cameraRef,
                         const String &text, const ColorRgb &color);

    /// BORROW: `outRef`, `trianglesRef`: valid during the call; never deleted here.
    static void addAll(Gizmo3DDrawList *outRef, ArrayList<Vector3Dd> *trianglesRef, const ColorRgb &color,
                       double opacity);

    /// BORROW: `trianglesRef`: valid during the call; never deleted here.
    static void addLine(ArrayList<Vector3Dd> *trianglesRef, const DoomMap &map, long line, double height,
                        double width, const CameraRaySampler &view, double nearPlane);

    /**
    The four sides of a box, each one longer by half its width at both ends, so that the corners are closed
    */
    /// BORROW: `trianglesRef`: valid during the call; never deleted here.
    static void addFrame(ArrayList<Vector3Dd> *trianglesRef, const Bounds2Di &bounds, double height, double width,
                         const CameraRaySampler &view, double nearPlane);

    /// BORROW: `trianglesRef`: valid during the call; never deleted here.
    static void addSquare(ArrayList<Vector3Dd> *trianglesRef, const Vector2Dd &center, double half, double height);

    /// BORROW: `trianglesRef`: valid during the call; never deleted here.
    static void addQuadrilateral(ArrayList<Vector3Dd> *trianglesRef, double height, const Vector2Dd &a,
                                 const Vector2Dd &b, const Vector2Dd &c, const Vector2Dd &d);

  public:
    /**
    The blocks that a selection names: every block for the whole grid (both
    -1), one block for its offset, or the blocks that point to a list
    @param block the block of a selected offset, or -1
    @param list the index of a selected list (DoomLineBlockGrid::getListStarts), or -1
    */
    static ArrayList<long> getSelectedBlocks(const DoomLineBlockGrid &grid, long block, long list);

    /**
    The line of a selected word of a list: the number that it holds, or -1
    for the LIST_END, a word out of the list or no word
    @param list the index of the list (DoomLineBlockGrid::getListStarts)
    @param word the index of the word in the list, from its head, or -1
    */
    static long getSelectedLine(const DoomLineBlockGrid &grid, long list, long word);

    /**
    Whether a line stops every body: it has no sector behind it, or none in
    front of it
    */
    static BOOLEAN isOneSided(const DoomMap &map, long line);

    /**
    Adds the lines between the blocks, the border and the square of the origin.
    @param outRef list that receives the triangles, in map units
    @param height the height of the plane of the figure, in map units
    @param camera the camera that shows the map, with its vectors updated
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paintGrid(Gizmo3DDrawList *outRef, const DoomLineBlockGrid &grid, double height, const Camera &camera);

    /**
    Adds the veil and the frame of some blocks.
    @param outRef list that receives the triangles, in map units
    @param height the height of the plane of the figure, in map units
    @param camera the camera that shows the map, with its vectors updated
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paintBlocks(Gizmo3DDrawList *outRef, const DoomLineBlockGrid &grid, const ArrayList<long> &blocks,
                            double height, const Camera &camera);

    /**
    Adds lines of a map: the two sided ones in yellow, then the one sided ones
    in red, then the selected one in white; numbers that are not lines of the
    map are left out.
    @param outRef list that receives the triangles, in map units
    @param selectedLine the line drawn in white, or -1
    @param width the thickness of the lines, in pixels: LINE_WIDTH or BLOCK_LINE_WIDTH
    @param height the height of the plane of the figure, in map units
    @param camera the camera that shows the map, with its vectors updated
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paintLines(Gizmo3DDrawList *outRef, const DoomMap &map, const ArrayList<long> &lines,
                           long selectedLine, double width, double height, const Camera &camera);

    /**
    Adds the words of the figure, or nothing for what is out of the view: `origin (x, y)` beside the square of the
    origin, the number of each selected block inside its lower left corner, and the number of each line beside its
    middle, of the color of the line.
    @param outRef list that receives the labels, in pixels of the viewport from its upper left corner
    @param blocks the selected blocks, none for the whole grid
    @param lines the lines whose numbers are written, none for no numbers
    @param selectedLine the line written in white, or -1
    @param height the height of the plane of the figure, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call; never deleted here.
    static void paintLabels(Gizmo2DDrawList *outRef, const DoomLineBlockGrid &grid, const DoomMap &map,
                            const ArrayList<long> &blocks, const ArrayList<long> &lines, long selectedLine,
                            double height, Camera *cameraRef);

    /**
    Writes the rows of getHudRows in the upper left corner of the view, each
    one of the color of what it says.
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paintHud(Gizmo2DDrawList *outRef, const DoomLineBlockGrid &grid, const DoomMap &map, long block,
                         long list, long word);

    /**
    The rows of the HUD. For the whole grid (block and list -1): its size, its
    box and what the colors of the lines say. For a block or a list: the
    blocks, the list, its head, its one sided and two sided lines, and the
    selected word.
    @param block the block of a selected offset, or -1
    @param list the index of a selected list (DoomLineBlockGrid::getListStarts), or -1
    @param word the index of a selected word of the list, from its head, or -1
    */
    static ArrayList<String> getHudRows(const DoomLineBlockGrid &grid, const DoomMap &map, long block, long list,
                                        long word);
};

#endif
