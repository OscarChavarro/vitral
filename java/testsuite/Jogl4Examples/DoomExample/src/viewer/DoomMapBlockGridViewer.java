package viewer;

import java.util.ArrayList;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.viewer.doom.DoomViewerPlanView;
import vsdk.toolkit.render.doom.DoomLineBlockGridPainter;
import vsdk.toolkit.render.jogl.Jogl4DoomLineBlockGridRenderer;

/**
Java port of the `DoomMapBlockGridViewer` of the TypeScript WebGL port.

The BLOCKMAP of a map of the Doom engine (`DoomLineBlockGrid`) in the scene of the map that `DoomMapViewer` shows, over
the map as the configuration of the viewer draws it (in its plan view, its wires).

The whole grid (the lump, its header, its offsets or its lists) is the grid with its origin, and the lines of every
list: yellow the two sided ones and red the one sided ones, which stop every body. The offset of a block is that block,
veiled and framed in cyan, with the lines of its list, thick and numbered; a list is the blocks that point to it, with
its lines, and a word of a list is the same with the line of the word in white (the head of a list is read as the line
0). The HUD says the size of the grid, or the blocks, their list and its lines (`Jogl4DoomLineBlockGridRenderer`).

The plan view (`DoomViewerPlanView`) frames the whole grid, or the selected blocks with what is around them.
*/
public class DoomMapBlockGridViewer
{
    /// The distance from the selected blocks to the side of the box that the view frames, in map units
    public static final double BLOCK_MARGIN = 384.0;

    private final Jogl4DoomLineBlockGridRenderer renderer;
    private DoomMap map;
    /// The height of the plane of the figure: the highest ceiling of the map
    private double height;
    private boolean selected;
    private int block;
    private int list;
    private int word;
    /// The selected blocks, none for the whole grid
    private ArrayList<Integer> blocks;
    /// The lines of their lists, or of every list
    private ArrayList<Integer> lines;
    private int selectedLine;

    public DoomMapBlockGridViewer()
    {
        renderer = new Jogl4DoomLineBlockGridRenderer(AwtSystem::calculateLabelImage);
        map = null;
        height = 0.0;
        unselectAll();
    }

    /**
    Takes the BLOCKMAP of a map, not selected
    */
    public void setMap(DoomMap inMap)
    {
        unselectAll();
        map = inMap;
        double highest = 0.0;
        for ( int i = 0; i < inMap.getSectors().size(); i++ ) {
            final double ceiling = inMap.getSectors().get(i).getCeilingHeight();
            highest = i == 0 ? ceiling : Math.max(highest, ceiling);
        }
        height = highest;
    }

    /**
    Selects the whole grid (block and list -1), the block of an offset or a list, with one of its words
    @param inBlock the block of a selected offset, or -1
    @param inList the index of a selected list, in the order of the lump, or -1
    @param inWord the index of a selected word of the list, from its head, or -1
    */
    public void select(int inBlock, int inList, int inWord)
    {
        unselectAll();
        if ( map == null ) {
            return;
        }
        final DoomLineBlockGrid grid = map.getLineBlockGrid();
        selected = true;
        block = inBlock;
        list = inList;
        word = inWord;
        final ArrayList<Integer> named = DoomLineBlockGridPainter.getSelectedBlocks(grid, inBlock, inList);
        blocks = inBlock < 0 && inList < 0 ? new ArrayList<Integer>() : named;
        lines = grid.getLinesOf(named);
        selectedLine = DoomLineBlockGridPainter.getSelectedLine(grid, inList, inWord);
    }

    public void unselectAll()
    {
        selected = false;
        block = -1;
        list = -1;
        word = -1;
        blocks = new ArrayList<Integer>();
        lines = new ArrayList<Integer>();
        selectedLine = -1;
    }

    public boolean hasSelection()
    {
        return selected;
    }

    /**
    Whether the grid is selected with that block, list and word
    */
    public boolean isSelected(int inBlock, int inList, int inWord)
    {
        return selected && block == inBlock && list == inList && word == inWord;
    }

    /**
    Puts a camera over the selected blocks, or over the whole grid and the map, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public void lookFromAbove(Camera camera, Vector3Dd minimum, Vector3Dd maximum)
    {
        if ( map == null || !map.getLineBlockGrid().hasHeader() ) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        final DoomLineBlockGrid grid = map.getLineBlockGrid();
        if ( blocks.isEmpty() ) {
            final Bounds2Di bounds = grid.getBounds();
            DoomViewerPlanView.frame(camera,
                new Vector3Dd(Math.min(minimum.x(), bounds.getMinimum().x()),
                    Math.min(minimum.y(), bounds.getMinimum().y()), minimum.z()),
                new Vector3Dd(Math.max(maximum.x(), bounds.getMaximum().x()),
                    Math.max(maximum.y(), bounds.getMaximum().y()), maximum.z()));
            return;
        }
        double lowX = Double.POSITIVE_INFINITY;
        double lowY = Double.POSITIVE_INFINITY;
        double highX = Double.NEGATIVE_INFINITY;
        double highY = Double.NEGATIVE_INFINITY;
        for ( int i = 0; i < blocks.size(); i++ ) {
            final Bounds2Di bounds = grid.getBlockBounds(blocks.get(i));
            lowX = Math.min(lowX, bounds.getMinimum().x());
            lowY = Math.min(lowY, bounds.getMinimum().y());
            highX = Math.max(highX, bounds.getMaximum().x());
            highY = Math.max(highY, bounds.getMaximum().y());
        }
        DoomViewerPlanView.frame(camera,
            new Vector3Dd(lowX - BLOCK_MARGIN, lowY - BLOCK_MARGIN, minimum.z()),
            new Vector3Dd(highX + BLOCK_MARGIN, highY + BLOCK_MARGIN, maximum.z()));
    }

    /**
    Draws the grid, the selected blocks and their lines over everything that was drawn before. PRE: an OpenGL 4
    context is current.
    */
    public void draw(GL4 gl, Camera camera)
    {
        if ( !selected || map == null ) {
            return;
        }
        renderer.draw(gl, camera, map.getLineBlockGrid(), map, blocks, lines, selectedLine, height);
    }

    /**
    Draws the rows of the selection in the upper left corner of the view. PRE: an OpenGL 4 context is current.
    */
    public void drawHud(GL4 gl, int viewportWidth, int viewportHeight)
    {
        if ( !selected || map == null ) {
            return;
        }
        renderer.drawHud(gl, map.getLineBlockGrid(), map, block, list, word, viewportWidth, viewportHeight);
    }

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the grid is current.
    */
    public void dispose(GL4 gl)
    {
        unselectAll();
        renderer.disposeGlResources(gl);
    }
}
