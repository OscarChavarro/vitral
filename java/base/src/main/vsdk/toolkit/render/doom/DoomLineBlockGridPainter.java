package vsdk.toolkit.render.doom;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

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
any distance as its constant says (DoomBspNodePainter.addBand), added in that
order, so that a backend that draws them without the depth test, in their
order, puts each one over the ones before it.

The HUD (paintHud) writes the grid, or the selected blocks and their lists, in
the upper left corner of the view, under the name of the map, where the table
of a leaf goes (DoomBspLeafPainter).

The backends that draw the lists are the `DoomLineBlockGridRenderer`s of each
adapter (`WebGLDoomLineBlockGridRenderer`...).
*/
public class DoomLineBlockGridPainter
{
    /** The thickness of the lines between the blocks and of the border of the grid, in pixels */
    public static final double GRID_WIDTH = 1.0;
    public static final double BORDER_WIDTH = 2.0;
    /** The thickness of the frame of a selected block, in pixels */
    public static final double BLOCK_FRAME_WIDTH = 3.0;
    /** The opacity of the veil of a selected block */
    public static final double BLOCK_VEIL_OPACITY = 0.25;
    /** The thickness of the lines of every list, and of the lines of the lists of the selected blocks, in pixels */
    public static final double LINE_WIDTH = 2.0;
    public static final double BLOCK_LINE_WIDTH = 5.0;
    /** The side of the square of the origin, in pixels */
    public static final double ORIGIN_SIZE = 12.0;
    public static final int FONT_SIZE = 18;
    /** The distance from a point to its words, in pixels */
    public static final double LABEL_GAP = 6.0;
    /** The most numbers of lines in a row of the HUD */
    public static final int NUMBERS_PER_ROW = 12;
    private static final ColorRgb GRAY = new ColorRgb(0.55, 0.55, 0.55);
    private static final ColorRgb WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static final ColorRgb CYAN = new ColorRgb(0.0, 1.0, 1.0);
    private static final ColorRgb YELLOW = new ColorRgb(1.0, 1.0, 0.0);
    private static final ColorRgb RED = new ColorRgb(1.0, 0.3, 0.25);

    private DoomLineBlockGridPainter()
    {
    }

    /**
    The blocks that a selection names: every block for the whole grid (both
    -1), one block for its offset, or the blocks that point to a list
    @param block the block of a selected offset, or -1
    @param list the index of a selected list (DoomLineBlockGrid.getListStarts), or -1
    */
    public static ArrayList<Integer> getSelectedBlocks(DoomLineBlockGrid grid, int block, int list)
    {
        ArrayList<Integer> blocks = new ArrayList<Integer>();
        if ( list >= 0 ) {
            return grid.getBlocksOfList(list);
        }
        if ( block >= 0 ) {
            if ( block < grid.getBlockCount() ) {
                blocks.add(block);
            }
            return blocks;
        }
        for ( int i = 0; i < grid.getBlockCount(); i++ ) {
            blocks.add(i);
        }
        return blocks;
    }

    /**
    The line of a selected word of a list: the number that it holds, or -1
    for the LIST_END, a word out of the list or no word
    @param list the index of the list (DoomLineBlockGrid.getListStarts)
    @param word the index of the word in the list, from its head, or -1
    */
    public static int getSelectedLine(DoomLineBlockGrid grid, int list, int word)
    {
        final ArrayList<Integer> starts = grid.getListStarts();
        if ( list < 0 || list >= starts.size() || word < 0 ) {
            return -1;
        }
        final ArrayList<Integer> words = grid.getListWords(starts.get(list));
        return word < words.size() ? words.get(word) : -1;
    }

    /**
    Whether a line stops every body: it has no sector behind it, or none in
    front of it
    */
    public static boolean isOneSided(DoomMap map, int line)
    {
        return map.getLineSector(line, 0) == DoomMap.NO_SECTOR || map.getLineSector(line, 1) == DoomMap.NO_SECTOR;
    }

    /**
    Adds the lines between the blocks, the border and the square of the origin.
    @param outRef list that receives the triangles, in map units
    @param height the height of the plane of the figure, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call.
    public static void paintGrid(Gizmo3DDrawList outRef, DoomLineBlockGrid grid, double height, Camera cameraRef)
    {
        if ( grid.getBlockCount() <= 0 ) {
            return;
        }
        final CameraRaySampler view = new CameraRaySampler(cameraRef);
        final double near = cameraRef.getNearPlaneDistance();
        final Bounds2Di bounds = grid.getBounds();
        final double left = bounds.getMinimum().x();
        final double bottom = bounds.getMinimum().y();
        final double right = bounds.getMaximum().x();
        final double top = bounds.getMaximum().y();
        ArrayList<Vector3Dd> triangles = new ArrayList<Vector3Dd>();

        for ( int column = 1; column < grid.getColumns(); column++ ) {
            final double x = left + column * DoomLineBlockGrid.BLOCK_SIZE;
            DoomBspNodePainter.addBand(triangles, new Vector2Dd(x, bottom), new Vector2Dd(x, top), height,
                GRID_WIDTH, false, view, near);
        }
        for ( int row = 1; row < grid.getRows(); row++ ) {
            final double y = bottom + row * DoomLineBlockGrid.BLOCK_SIZE;
            DoomBspNodePainter.addBand(triangles, new Vector2Dd(left, y), new Vector2Dd(right, y), height,
                GRID_WIDTH, false, view, near);
        }
        addAll(outRef, triangles, GRAY, 1.0);

        addFrame(triangles, bounds, height, BORDER_WIDTH, view, near);
        final Vector2Dd origin = new Vector2Dd(left, bottom);
        final double half = ORIGIN_SIZE / 2.0 * DoomBspNodePainter.unitsPerPixel(origin, height, view, near);
        addSquare(triangles, origin, half, height);
        addAll(outRef, triangles, WHITE, 1.0);
    }

    /**
    Adds the veil and the frame of some blocks.
    @param outRef list that receives the triangles, in map units
    @param height the height of the plane of the figure, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call.
    public static void paintBlocks(Gizmo3DDrawList outRef, DoomLineBlockGrid grid, ArrayList<Integer> blocks,
                                   double height, Camera cameraRef)
    {
        final CameraRaySampler view = new CameraRaySampler(cameraRef);
        final double near = cameraRef.getNearPlaneDistance();
        ArrayList<Vector3Dd> triangles = new ArrayList<Vector3Dd>();
        for ( int i = 0; i < blocks.size(); i++ ) {
            final Bounds2Di bounds = grid.getBlockBounds(blocks.get(i));
            final Vector2Dd minimum = new Vector2Dd(bounds.getMinimum().x(), bounds.getMinimum().y());
            final Vector2Dd maximum = new Vector2Dd(bounds.getMaximum().x(), bounds.getMaximum().y());
            addQuadrilateral(triangles, height, minimum, new Vector2Dd(maximum.x(), minimum.y()), maximum,
                new Vector2Dd(minimum.x(), maximum.y()));
        }
        addAll(outRef, triangles, CYAN, BLOCK_VEIL_OPACITY);
        for ( int i = 0; i < blocks.size(); i++ ) {
            addFrame(triangles, grid.getBlockBounds(blocks.get(i)), height, BLOCK_FRAME_WIDTH, view, near);
        }
        addAll(outRef, triangles, CYAN, 1.0);
    }

    /**
    Adds lines of a map: the two sided ones in yellow, then the one sided ones
    in red, then the selected one in white; numbers that are not lines of the
    map are left out.
    @param outRef list that receives the triangles, in map units
    @param selectedLine the line drawn in white, or -1
    @param width the thickness of the lines, in pixels: LINE_WIDTH or BLOCK_LINE_WIDTH
    @param height the height of the plane of the figure, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call.
    public static void paintLines(Gizmo3DDrawList outRef, DoomMap map, ArrayList<Integer> lines, int selectedLine,
                                  double width, double height, Camera cameraRef)
    {
        final CameraRaySampler view = new CameraRaySampler(cameraRef);
        final double near = cameraRef.getNearPlaneDistance();
        ArrayList<Vector3Dd> triangles = new ArrayList<Vector3Dd>();
        for ( int pass = 0; pass < 2; pass++ ) {
            for ( int i = 0; i < lines.size(); i++ ) {
                final int line = lines.get(i);
                if ( line < map.getLines().size() && line != selectedLine && isOneSided(map, line) == (pass == 1) ) {
                    addLine(triangles, map, line, height, width, view, near);
                }
            }
            addAll(outRef, triangles, pass == 0 ? YELLOW : RED, 1.0);
        }
        if ( selectedLine >= 0 && selectedLine < map.getLines().size() ) {
            addLine(triangles, map, selectedLine, height, width, view, near);
            addAll(outRef, triangles, WHITE, 1.0);
        }
    }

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
    /// BORROW: `outRef`, `cameraRef`: valid during the call.
    public static void paintLabels(Gizmo2DDrawList outRef, DoomLineBlockGrid grid, DoomMap map,
                                   ArrayList<Integer> blocks, ArrayList<Integer> lines, int selectedLine,
                                   double height, Camera cameraRef)
    {
        if ( grid.getBlockCount() <= 0 ) {
            return;
        }
        final Vector2Di origin = grid.getOrigin();
        addLabel(outRef, origin.x(), origin.y(), height, cameraRef, "origin (" + origin.x() + ", " + origin.y() + ")",
            WHITE);
        for ( int i = 0; i < blocks.size(); i++ ) {
            final Bounds2Di bounds = grid.getBlockBounds(blocks.get(i));
            addLabel(outRef, bounds.getMinimum().x(), bounds.getMinimum().y(), height, cameraRef,
                "block " + blocks.get(i), CYAN);
        }
        for ( int i = 0; i < lines.size(); i++ ) {
            final int line = lines.get(i);
            if ( line >= map.getLines().size() ) {
                continue;
            }
            final DoomLine l = map.getLines().get(line);
            final Vector2Di start = map.getVertices().get(l.getStartVertex());
            final Vector2Di end = map.getVertices().get(l.getEndVertex());
            final ColorRgb color = line == selectedLine ? WHITE : (isOneSided(map, line) ? RED : YELLOW);
            addLabel(outRef, (start.x() + end.x()) / 2.0, (start.y() + end.y()) / 2.0, height, cameraRef,
                Integer.toString(line), color);
        }
    }

    /**
    Writes the rows of getHudRows in the upper left corner of the view, each
    one of the color of what it says.
    */
    /// BORROW: `outRef`: valid during the call.
    public static void paintHud(Gizmo2DDrawList outRef, DoomLineBlockGrid grid, DoomMap map, int block, int list,
                                int word)
    {
        ArrayList<String> rows = new ArrayList<String>();
        ArrayList<ColorRgb> colors = new ArrayList<ColorRgb>();
        addHudRows(rows, colors, grid, map, block, list, word);
        for ( int i = 0; i < rows.size(); i++ ) {
            outRef.addOverlayLabel(DoomBspLeafPainter.HUD_MARGIN,
                DoomBspLeafPainter.HUD_TOP + (i + 1) * DoomBspLeafPainter.HUD_ROW_HEIGHT, rows.get(i),
                colors.get(i), DoomBspLeafPainter.HUD_FONT_SIZE, Gizmo2DDrawList.Alignment.LOWER_LEFT);
        }
    }

    /**
    The rows of the HUD. For the whole grid (block and list -1): its size, its
    box and what the colors of the lines say. For a block or a list: the
    blocks, the list, its head, its one sided and two sided lines, and the
    selected word.
    @param block the block of a selected offset, or -1
    @param list the index of a selected list (DoomLineBlockGrid.getListStarts), or -1
    @param word the index of a selected word of the list, from its head, or -1
    */
    public static ArrayList<String> getHudRows(DoomLineBlockGrid grid, DoomMap map, int block, int list, int word)
    {
        ArrayList<String> rows = new ArrayList<String>();
        addHudRows(rows, new ArrayList<ColorRgb>(), grid, map, block, list, word);
        return rows;
    }

    /// BORROW: `rowsRef`, `colorsRef`: valid during the call.
    private static void addHudRows(ArrayList<String> rowsRef, ArrayList<ColorRgb> colorsRef, DoomLineBlockGrid grid,
                                   DoomMap map, int block, int list, int word)
    {
        if ( !grid.hasHeader() ) {
            addRow(rowsRef, colorsRef, "Block map: no header, the lump is too short", GRAY);
            return;
        }
        if ( block < 0 && list < 0 ) {
            final Bounds2Di bounds = grid.getBounds();
            addRow(rowsRef, colorsRef, "Block map: " + grid.getColumns() + " x " + grid.getRows() + " blocks of " +
                DoomLineBlockGrid.BLOCK_SIZE + " x " + DoomLineBlockGrid.BLOCK_SIZE, WHITE);
            addRow(rowsRef, colorsRef, "from " + pointName(bounds.getMinimum()) + " to " +
                pointName(bounds.getMaximum()) + ", " + grid.getListStarts().size() + " lists", WHITE);
            addRow(rowsRef, colorsRef, "yellow: two sided lines", YELLOW);
            addRow(rowsRef, colorsRef, "red: one sided lines, which stop every body", RED);
            return;
        }

        final ArrayList<Integer> blocks = getSelectedBlocks(grid, block, list);
        final int shown = list >= 0 ? list : (block < grid.getBlockCount() ?
            grid.getListIndexOf(grid.getListOffsetOf(block)) : -1);
        if ( list >= 0 ) {
            addRow(rowsRef, colorsRef, "List " + list + ": " + (blocks.isEmpty() ? "no block points to it" :
                (blocks.size() == 1 ? "block " : "blocks ") + numbers(blocks, 0, blocks.size())), CYAN);
        }
        for ( int i = 0; i < blocks.size() && i < 2; i++ ) {
            final int b = blocks.get(i);
            final Bounds2Di bounds = grid.getBlockBounds(b);
            addRow(rowsRef, colorsRef, "Block " + b + ": column " + grid.getColumnOf(b) + ", row " + grid.getRowOf(b) +
                ", " + pointName(bounds.getMinimum()) + " to " + pointName(bounds.getMaximum()) + ", offset " +
                grid.getListOffsetOf(b), CYAN);
        }
        if ( blocks.size() > 2 ) {
            addRow(rowsRef, colorsRef, "and " + (blocks.size() - 2) + " blocks more", CYAN);
        }
        if ( shown < 0 ) {
            addRow(rowsRef, colorsRef, "the offset is out of the lists", GRAY);
            return;
        }
        if ( list < 0 ) {
            addRow(rowsRef, colorsRef, "list " + shown, WHITE);
        }
        final ArrayList<Integer> words = grid.getListWords(grid.getListStarts().get(shown));
        if ( !words.isEmpty() && words.get(0) == DoomLineBlockGrid.LIST_START ) {
            addRow(rowsRef, colorsRef, "head 0: the engine checks the line 0 too", GRAY);
        }
        final ArrayList<Integer> lines = grid.getLinesOf(blocks);
        ArrayList<Integer> oneSided = new ArrayList<Integer>();
        ArrayList<Integer> twoSided = new ArrayList<Integer>();
        for ( int i = 0; i < lines.size(); i++ ) {
            final int line = lines.get(i);
            if ( line < map.getLines().size() && isOneSided(map, line) ) {
                oneSided.add(line);
            }
            else {
                twoSided.add(line);
            }
        }
        if ( lines.isEmpty() ) {
            addRow(rowsRef, colorsRef, "no lines", GRAY);
        }
        addNumberRows(rowsRef, colorsRef, "one sided: ", oneSided, RED);
        addNumberRows(rowsRef, colorsRef, "two sided: ", twoSided, YELLOW);
        if ( list >= 0 && word >= 0 ) {
            addRow(rowsRef, colorsRef, wordName(grid, list, word), WHITE);
        }
    }

    /**
    What a word of a list is: a line, the head of the list or its end
    */
    private static String wordName(DoomLineBlockGrid grid, int list, int word)
    {
        final ArrayList<Integer> words = grid.getListWords(grid.getListStarts().get(list));
        if ( word >= words.size() ) {
            return "word " + word + ": " + DoomLineBlockGrid.LIST_END + ", the end of the list";
        }
        if ( word == 0 && words.get(0) == DoomLineBlockGrid.LIST_START ) {
            return "word 0: 0, the head of the list, read as the line 0";
        }
        return "word " + word + ": line " + words.get(word);
    }

    /// BORROW: `rowsRef`, `colorsRef`: valid during the call.
    private static void addNumberRows(ArrayList<String> rowsRef, ArrayList<ColorRgb> colorsRef, String title,
                                      ArrayList<Integer> numbers, ColorRgb color)
    {
        for ( int first = 0; first < numbers.size(); first += NUMBERS_PER_ROW ) {
            final int last = Math.min(numbers.size(), first + NUMBERS_PER_ROW);
            addRow(rowsRef, colorsRef, (first == 0 ? title : "") + numbers(numbers, first, last), color);
        }
    }

    private static String numbers(ArrayList<Integer> numbers, int first, int last)
    {
        StringBuilder text = new StringBuilder();
        for ( int i = first; i < last; i++ ) {
            text.append(i == first ? "" : ", ").append(numbers.get(i));
        }
        return text.toString();
    }

    private static String pointName(Vector2Di point)
    {
        return "(" + point.x() + ", " + point.y() + ")";
    }

    /// BORROW: `rowsRef`, `colorsRef`: valid during the call.
    private static void addRow(ArrayList<String> rowsRef, ArrayList<ColorRgb> colorsRef, String row, ColorRgb color)
    {
        rowsRef.add(row);
        colorsRef.add(color);
    }

    /// BORROW: `outRef`, `cameraRef`: valid during the call.
    private static void addLabel(Gizmo2DDrawList outRef, double x, double y, double height, Camera cameraRef,
                                 String text, ColorRgb color)
    {
        final Vector3Dd point = cameraRef.projectPoint(new Vector3Dd(x, y, height));
        if ( point != null ) {
            outRef.addOverlayLabel(point.x() + LABEL_GAP, point.y() - LABEL_GAP, text, color, FONT_SIZE,
                Gizmo2DDrawList.Alignment.LOWER_LEFT);
        }
    }

    /// BORROW: `outRef`, `trianglesRef`: valid during the call.
    private static void addAll(Gizmo3DDrawList outRef, ArrayList<Vector3Dd> trianglesRef, ColorRgb color,
                               double opacity)
    {
        if ( !trianglesRef.isEmpty() ) {
            outRef.addTriangles(trianglesRef.toArray(new Vector3Dd[0]), color, opacity);
        }
        trianglesRef.clear();
    }

    /// BORROW: `trianglesRef`: valid during the call.
    private static void addLine(ArrayList<Vector3Dd> trianglesRef, DoomMap map, int line, double height,
                                double width, CameraRaySampler view, double near)
    {
        final DoomLine l = map.getLines().get(line);
        final Vector2Di start = map.getVertices().get(l.getStartVertex());
        final Vector2Di end = map.getVertices().get(l.getEndVertex());
        DoomBspNodePainter.addBand(trianglesRef, new Vector2Dd(start.x(), start.y()), new Vector2Dd(end.x(), end.y()),
            height, width, true, view, near);
    }

    /**
    The four sides of a box, each one longer by half its width at both ends, so that the corners are closed
    */
    /// BORROW: `trianglesRef`: valid during the call.
    private static void addFrame(ArrayList<Vector3Dd> trianglesRef, Bounds2Di bounds, double height, double width,
                                 CameraRaySampler view, double near)
    {
        final Vector2Dd[] corners = new Vector2Dd[] {
            new Vector2Dd(bounds.getMinimum().x(), bounds.getMinimum().y()),
            new Vector2Dd(bounds.getMaximum().x(), bounds.getMinimum().y()),
            new Vector2Dd(bounds.getMaximum().x(), bounds.getMaximum().y()),
            new Vector2Dd(bounds.getMinimum().x(), bounds.getMaximum().y())
        };
        for ( int i = 0; i < 4; i++ ) {
            DoomBspNodePainter.addBand(trianglesRef, corners[i], corners[(i + 1) % 4], height, width, true, view, near);
        }
    }

    /// BORROW: `trianglesRef`: valid during the call.
    private static void addSquare(ArrayList<Vector3Dd> trianglesRef, Vector2Dd center, double half, double height)
    {
        addQuadrilateral(trianglesRef, height, new Vector2Dd(center.x() - half, center.y() - half),
            new Vector2Dd(center.x() + half, center.y() - half), new Vector2Dd(center.x() + half, center.y() + half),
            new Vector2Dd(center.x() - half, center.y() + half));
    }

    /// BORROW: `trianglesRef`: valid during the call.
    private static void addQuadrilateral(ArrayList<Vector3Dd> trianglesRef, double height, Vector2Dd a, Vector2Dd b,
                                         Vector2Dd c, Vector2Dd d)
    {
        trianglesRef.add(new Vector3Dd(a.x(), a.y(), height));
        trianglesRef.add(new Vector3Dd(b.x(), b.y(), height));
        trianglesRef.add(new Vector3Dd(c.x(), c.y(), height));
        trianglesRef.add(new Vector3Dd(a.x(), a.y(), height));
        trianglesRef.add(new Vector3Dd(c.x(), c.y(), height));
        trianglesRef.add(new Vector3Dd(d.x(), d.y(), height));
    }
}
