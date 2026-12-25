#ifndef __DOOM_REACH_TABLE_PAINTER__
#define __DOOM_REACH_TABLE_PAINTER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

class DoomSectorReachRejectionTable;
class Gizmo2DDrawList;

/**
Presents the REJECT matrix of a map of the Doom engine
(DoomSectorReachRejectionTable) in a view of pixels: a square of N x N cells
for the N sectors of the map, one row for each sector where a monster is
(from) and one column for each sector of its target (to). In the drawing the
cell (from, to) is the square of one unit from (to, from) to
(to + 1, from + 1).

A set bit (the reach is rejected: the engine does not check the line of
sight) is red, a clear bit (the engine checks it) is pale green, a cell of
the diagonal (a sector and itself, which says nothing) is gray, and a cell
whose bit is not in a short lump is light gray. The cells of a row of the
same color side by side are one rectangle. Over them go thin white lines
between the cells when they are at least GRID_SIZE pixels wide, the indexes
of the rows at the left of the matrix and those of the columns over it, at a
step that leaves room between them (always those of the selected cell, in
orange), and the selected cell framed in yellow and black.

The view shows the drawing at a scale (pixels by unit of the drawing) with a
point of the drawing at its center, as DoomBspTreePainter does; what is out
of the view is left out. The backends that draw the list are those of
Gizmo2DDrawList (`OpenGL1Gizmo2DDrawListRenderer`...).

C++ port of Java's `vsdk.toolkit.render.doom.DoomSectorReachRejectionTablePainter`.
C++ port notes: getCellColor gives one of the constant colors, so that two
cells of the same color give the same object, as in Java; toDrawing gives its
point in a parameter.
*/
class DoomSectorReachRejectionTablePainter
{
  public:
    /// What pickCell gives for a point out of the matrix or on its diagonal
    enum { NO_CELL = -1 };
    /// The size of the font of the indexes, in pixels
    enum { FONT_SIZE = 11 };
    /// The smallest width of a cell, in pixels, with the lines between the cells
    static const double GRID_SIZE;
    /// The thickness of the frame of the selected cell, and its smallest side, in pixels
    static const double SELECTION_WIDTH;
    static const double SELECTION_SIZE;
    /// The distance from the matrix to its indexes, in pixels
    static const double LABEL_GAP;

  private:
    static const ColorRgb REJECTED_COLOR;
    static const ColorRgb CHECKED_COLOR;
    static const ColorRgb DIAGONAL_COLOR;
    static const ColorRgb MISSING_COLOR;
    static const ColorRgb GRID_COLOR;
    static const ColorRgb FRAME_COLOR;
    static const ColorRgb TEXT_COLOR;
    static const ColorRgb SELECTED_TEXT_COLOR;
    static const ColorRgb YELLOW;
    static const ColorRgb BLACK;
    enum { STEP_COUNT = 3 };
    static const long STEPS[STEP_COUNT];

    // No instances
    DoomSectorReachRejectionTablePainter();

    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paintIndexes(Gizmo2DDrawList *outRef, long count, long selectedFrom, long selectedTo, double left,
                             double top, double scale, int viewWidth, int viewHeight);
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paintIndex(Gizmo2DDrawList *outRef, long index, double x, double y, const ColorRgb &color,
                           int viewWidth, int viewHeight);
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paintFrame(Gizmo2DDrawList *outRef, double x, double y, double size, const ColorRgb &color,
                           double width);
    static double toView(double drawing, double center, double scale, int viewSize);

  public:
    /**
    @param outRef list that receives the drawing, in pixels of the view from its upper left corner
    @param selectedFrom the row of the selected cell, or -1 for none
    @param selectedTo the column of the selected cell, or -1 for none
    @param centerX the point of the drawing at the center of the view
    @param scale pixels by unit of the drawing
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paintTable(Gizmo2DDrawList *outRef, const DoomSectorReachRejectionTable &table, long selectedFrom,
                           long selectedTo, double centerX, double centerY, double scale, int viewWidth,
                           int viewHeight);

    /**
    The color of a cell: REJECTED_COLOR, CHECKED_COLOR, DIAGONAL_COLOR or MISSING_COLOR
    @param from the row of the cell
    @param to the column of the cell
    */
    static const ColorRgb &getCellColor(const DoomSectorReachRejectionTable &table, long from, long to);

    /**
    The cell of the matrix under a point of the drawing
    @return from * N + to for the N sectors of the table, or NO_CELL out of the matrix and on its diagonal
    */
    static long pickCell(const DoomSectorReachRejectionTable &table, double x, double y);

    /**
    The point of the drawing under a pixel of the view
    @param outPointRef receives {x, y}
    */
    /// BORROW: `outPointRef`: valid during the call; never deleted here.
    static void toDrawing(double pixelX, double pixelY, double centerX, double centerY, double scale, int viewWidth,
                          int viewHeight, double *outPointRef);

    /**
    The distance between two indexes of the rows or of the columns that leaves room between them: 1, 2, 5, 10, 20...
    @param scale pixels by unit of the drawing
    @param room the pixels that an index needs
    */
    static long getIndexStep(double scale, double room);
};

#endif
