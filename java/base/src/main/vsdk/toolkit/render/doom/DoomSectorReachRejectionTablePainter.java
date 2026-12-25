package vsdk.toolkit.render.doom;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;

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
Gizmo2DDrawList (`WebGLGizmo2DDrawListRenderer`...).
*/
public class DoomSectorReachRejectionTablePainter
{
    /** What pickCell gives for a point out of the matrix or on its diagonal */
    public static final int NO_CELL = -1;
    /** The size of the font of the indexes, in pixels */
    public static final int FONT_SIZE = 11;
    /** The smallest width of a cell, in pixels, with the lines between the cells */
    public static final double GRID_SIZE = 6.0;
    /** The thickness of the frame of the selected cell, and its smallest side, in pixels */
    public static final double SELECTION_WIDTH = 3.0;
    public static final double SELECTION_SIZE = 10.0;
    /** The distance from the matrix to its indexes, in pixels */
    public static final double LABEL_GAP = 4.0;
    private static final ColorRgb REJECTED_COLOR = new ColorRgb(0.78, 0.22, 0.20);
    private static final ColorRgb CHECKED_COLOR = new ColorRgb(0.82, 0.92, 0.80);
    private static final ColorRgb DIAGONAL_COLOR = new ColorRgb(0.45, 0.47, 0.50);
    private static final ColorRgb MISSING_COLOR = new ColorRgb(0.88, 0.88, 0.88);
    private static final ColorRgb GRID_COLOR = new ColorRgb(1.0, 1.0, 1.0);
    private static final ColorRgb FRAME_COLOR = new ColorRgb(0.25, 0.27, 0.30);
    private static final ColorRgb TEXT_COLOR = new ColorRgb(0.34, 0.38, 0.42);
    private static final ColorRgb SELECTED_TEXT_COLOR = new ColorRgb(0.80, 0.40, 0.0);
    private static final ColorRgb YELLOW = new ColorRgb(1.0, 1.0, 0.0);
    private static final ColorRgb BLACK = new ColorRgb(0.0, 0.0, 0.0);
    private static final int[] STEPS = {1, 2, 5};

    private DoomSectorReachRejectionTablePainter()
    {
    }

    /**
    @param outRef list that receives the drawing, in pixels of the view from its upper left corner
    @param selectedFrom the row of the selected cell, or -1 for none
    @param selectedTo the column of the selected cell, or -1 for none
    @param centerX the point of the drawing at the center of the view
    @param scale pixels by unit of the drawing
    */
    /// BORROW: `outRef`: valid during the call.
    public static void paintTable(Gizmo2DDrawList outRef, DoomSectorReachRejectionTable table, int selectedFrom,
                                  int selectedTo, double centerX, double centerY, double scale, int viewWidth,
                                  int viewHeight)
    {
        final int count = table.getSectorCount();
        if ( count <= 0 ) {
            return;
        }
        final double left = toView(0.0, centerX, scale, viewWidth);
        final double top = toView(0.0, centerY, scale, viewHeight);
        final int firstColumn = Math.max(0, (int)Math.floor(-left / scale));
        final int lastColumn = Math.min(count - 1, (int)Math.floor((viewWidth - left) / scale));
        final int firstRow = Math.max(0, (int)Math.floor(-top / scale));
        final int lastRow = Math.min(count - 1, (int)Math.floor((viewHeight - top) / scale));
        final double side = count * scale;

        outRef.addOverlayRectangle(left - 1.0, top - 1.0, side + 2.0, side + 2.0, FRAME_COLOR);
        for ( int row = firstRow; row <= lastRow; row++ ) {
            int start = firstColumn;
            while ( start <= lastColumn ) {
                final ColorRgb color = getCellColor(table, row, start);
                int end = start + 1;
                while ( end <= lastColumn && getCellColor(table, row, end) == color ) {
                    end++;
                }
                outRef.addOverlayRectangle(left + start * scale, top + row * scale, (end - start) * scale, scale, color);
                start = end;
            }
        }
        if ( scale >= GRID_SIZE ) {
            for ( int column = firstColumn + 1; column <= lastColumn; column++ ) {
                final double x = left + column * scale;
                outRef.addOverlayLine(x, top + firstRow * scale, x, top + (lastRow + 1) * scale, GRID_COLOR, 1.0);
            }
            for ( int row = firstRow + 1; row <= lastRow; row++ ) {
                final double y = top + row * scale;
                outRef.addOverlayLine(left + firstColumn * scale, y, left + (lastColumn + 1) * scale, y, GRID_COLOR,
                    1.0);
            }
        }
        paintIndexes(outRef, count, selectedFrom, selectedTo, left, top, scale, viewWidth, viewHeight);
        if ( selectedFrom >= 0 && selectedTo >= 0 && selectedFrom < count && selectedTo < count ) {
            final double size = Math.max(scale, SELECTION_SIZE);
            final double x = left + (selectedTo + 0.5) * scale - size / 2.0;
            final double y = top + (selectedFrom + 0.5) * scale - size / 2.0;
            paintFrame(outRef, x, y, size, BLACK, SELECTION_WIDTH + 2.0);
            paintFrame(outRef, x, y, size, YELLOW, SELECTION_WIDTH);
        }
    }

    /**
    The color of a cell: REJECTED_COLOR, CHECKED_COLOR, DIAGONAL_COLOR or MISSING_COLOR
    @param from the row of the cell
    @param to the column of the cell
    */
    public static ColorRgb getCellColor(DoomSectorReachRejectionTable table, int from, int to)
    {
        if ( from == to ) {
            return DIAGONAL_COLOR;
        }
        if ( !table.covers(from, to) ) {
            return MISSING_COLOR;
        }
        return table.isRejected(from, to) ? REJECTED_COLOR : CHECKED_COLOR;
    }

    /**
    The cell of the matrix under a point of the drawing
    @return from * N + to for the N sectors of the table, or NO_CELL out of the matrix and on its diagonal
    */
    public static int pickCell(DoomSectorReachRejectionTable table, double x, double y)
    {
        final int count = table.getSectorCount();
        if ( x < 0.0 || y < 0.0 || x >= count || y >= count ) {
            return NO_CELL;
        }
        final int to = (int)Math.floor(x);
        final int from = (int)Math.floor(y);
        return from == to ? NO_CELL : from * count + to;
    }

    /**
    The point of the drawing under a pixel of the view: {x, y}
    */
    public static double[] toDrawing(double pixelX, double pixelY, double centerX, double centerY, double scale,
                                     int viewWidth, int viewHeight)
    {
        return new double[] {centerX + (pixelX - viewWidth / 2.0) / scale,
            centerY + (pixelY - viewHeight / 2.0) / scale};
    }

    /**
    The distance between two indexes of the rows or of the columns that leaves room between them: 1, 2, 5, 10, 20...
    @param scale pixels by unit of the drawing
    @param room the pixels that an index needs
    */
    public static int getIndexStep(double scale, double room)
    {
        int power = 1;
        while ( power < Integer.MAX_VALUE / 10 ) {
            for ( int i = 0; i < STEPS.length; i++ ) {
                if ( STEPS[i] * power * scale >= room ) {
                    return STEPS[i] * power;
                }
            }
            power *= 10;
        }
        return power;
    }

    /// BORROW: `outRef`: valid during the call.
    private static void paintIndexes(Gizmo2DDrawList outRef, int count, int selectedFrom, int selectedTo, double left,
                                     double top, double scale, int viewWidth, int viewHeight)
    {
        final int digits = String.valueOf(count - 1).length();
        final double textWidth = 0.62 * FONT_SIZE * digits;
        final int rowStep = getIndexStep(scale, 1.4 * FONT_SIZE);
        final int columnStep = getIndexStep(scale, textWidth + 2.0 * LABEL_GAP);
        final double rowX = left - LABEL_GAP - textWidth / 2.0;
        final double columnY = top - LABEL_GAP - FONT_SIZE / 2.0;
        for ( int row = 0; row < count; row += rowStep ) {
            if ( row != selectedFrom ) {
                paintIndex(outRef, row, rowX, top + (row + 0.5) * scale, TEXT_COLOR, viewWidth, viewHeight);
            }
        }
        for ( int column = 0; column < count; column += columnStep ) {
            if ( column != selectedTo ) {
                paintIndex(outRef, column, left + (column + 0.5) * scale, columnY, TEXT_COLOR, viewWidth, viewHeight);
            }
        }
        if ( selectedFrom >= 0 && selectedFrom < count ) {
            paintIndex(outRef, selectedFrom, rowX, top + (selectedFrom + 0.5) * scale, SELECTED_TEXT_COLOR, viewWidth,
                viewHeight);
        }
        if ( selectedTo >= 0 && selectedTo < count ) {
            paintIndex(outRef, selectedTo, left + (selectedTo + 0.5) * scale, columnY, SELECTED_TEXT_COLOR, viewWidth,
                viewHeight);
        }
    }

    /// BORROW: `outRef`: valid during the call.
    private static void paintIndex(Gizmo2DDrawList outRef, int index, double x, double y, ColorRgb color, int viewWidth,
                                   int viewHeight)
    {
        if ( x < -FONT_SIZE * 4 || y < -FONT_SIZE || x > viewWidth + FONT_SIZE * 4 || y > viewHeight + FONT_SIZE ) {
            return;
        }
        outRef.addOverlayLabel(x, y, String.valueOf(index), color, FONT_SIZE, Gizmo2DDrawList.Alignment.CENTER);
    }

    /// BORROW: `outRef`: valid during the call.
    private static void paintFrame(Gizmo2DDrawList outRef, double x, double y, double size, ColorRgb color,
                                   double width)
    {
        outRef.addOverlayLine(x, y, x + size, y, color, width);
        outRef.addOverlayLine(x + size, y, x + size, y + size, color, width);
        outRef.addOverlayLine(x + size, y + size, x, y + size, color, width);
        outRef.addOverlayLine(x, y + size, x, y, color, width);
    }

    private static double toView(double drawing, double center, double scale, int viewSize)
    {
        return (drawing - center) * scale + viewSize / 2.0;
    }
}
