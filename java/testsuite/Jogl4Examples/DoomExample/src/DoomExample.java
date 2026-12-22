// Java Awt/Swing classes
import java.awt.BorderLayout;
import java.awt.Point;
import java.awt.event.KeyEvent;
import java.awt.event.KeyListener;
import java.awt.event.MouseEvent;
import java.awt.event.MouseListener;
import java.awt.event.MouseMotionListener;
import java.awt.event.MouseWheelEvent;
import java.awt.event.MouseWheelListener;
import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Map;

import javax.swing.JFrame;
import javax.swing.Timer;
import javax.swing.WindowConstants;

// JOGL classes
import com.jogamp.opengl.GL4;
import com.jogamp.opengl.GLAutoDrawable;
import com.jogamp.opengl.GLCapabilities;
import com.jogamp.opengl.GLEventListener;
import com.jogamp.opengl.GLProfile;
import com.jogamp.opengl.awt.GLCanvas;

// VitralSDK classes
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.WindowSystemOptions;
import vsdk.toolkit.gui.controllers.GuiViewerCommand;
import vsdk.toolkit.gui.controllers.GuiViewerCommandFilePoller;
import vsdk.toolkit.gui.controllers.GuiViewerCommandQueue;
import vsdk.toolkit.gui.controllers.GuiViewerController;
import vsdk.toolkit.gui.controllers.GuiViewerListener;
import vsdk.toolkit.gui.controllers.GuiViewerRequestFileWriter;
import vsdk.toolkit.gui.viewer.doom.DoomViewerBlockGridSelection;
import vsdk.toolkit.gui.viewer.doom.DoomViewerColorMapSelection;
import vsdk.toolkit.gui.viewer.doom.DoomViewerDemoSelection;
import vsdk.toolkit.gui.viewer.doom.DoomViewerElementPath;
import vsdk.toolkit.gui.viewer.doom.DoomViewerLeafSelection;
import vsdk.toolkit.gui.viewer.doom.DoomViewerLineSegmentSelection;
import vsdk.toolkit.gui.viewer.doom.DoomViewerLineSelection;
import vsdk.toolkit.gui.viewer.doom.DoomViewerLineSideSelection;
import vsdk.toolkit.gui.viewer.doom.DoomViewerNodeSelection;
import vsdk.toolkit.gui.viewer.doom.DoomViewerPaletteSelection;
import vsdk.toolkit.gui.viewer.doom.DoomViewerSectorSelection;
import vsdk.toolkit.gui.viewer.doom.DoomViewerTextureSelection;
import vsdk.toolkit.gui.viewer.doom.DoomViewerThingSelection;
import vsdk.toolkit.gui.viewer.doom.DoomViewerVertexSelection;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.geometry.doom.DoomDemoPersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.geometry.doom.wad.WadLump;
import vsdk.toolkit.io.image.VgaFontPersistence;
import vsdk.toolkit.io.image.doom.DoomColorMapPersistence;
import vsdk.toolkit.io.image.doom.DoomPalettePersistence;
import vsdk.toolkit.io.image.doom.DoomTextScreenPersistence;
import vsdk.toolkit.io.image.doom.DoomTextureCompositionPersistence;
import vsdk.toolkit.io.image.doom.DoomTextureLumpPersistence;
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.media.font.VgaFont;
import vsdk.toolkit.media.doom.DoomColorMap;
import vsdk.toolkit.media.doom.DoomColorMaps;
import vsdk.toolkit.media.doom.DoomTextureComposition;
import vsdk.toolkit.media.doom.DoomTextureLump;
import vsdk.toolkit.physics.doom.DoomDemo;
import vsdk.toolkit.physics.doom.DoomPlayerMotion;
import vsdk.toolkit.render.jogl.Jogl4DoomColorMapRenderer;
import vsdk.toolkit.render.jogl.Jogl4RGBColorPaletteRenderer;
import vsdk.toolkit.render.jogl.Jogl4Renderer;
import vsdk.toolkit.render.jogl.Jogl4DoomTextureCompositionRenderer;
import vsdk.toolkit.render.jogl.Jogl4DoomTextureLumpRenderer;
import vsdk.toolkit.render.jogl.Jogl4VgaTextScreenDumpRenderer;
import vsdk.toolkit.render.raster.VgaTextScreenDump;

import viewer.DoomMapViewer;

/*
A window that shows the maps of a WAD file with `DoomMapViewer`:

    DoomExample [file.wad] [--map name] [--sky flat] [--sky-texture name]
        [--select path] [--select-type type] [--commands file]
        [--requests file]

- `file.wad`: the WAD file; without it, `etc/wad/doom.wad`. VITRAL has no
  WAD files: copy yours to `etc/wad` (doom.wad, or freedoom1.wad of Freedoom,
  https://freedoom.github.io/).
- `--map name`: the first map to show (E1M1, MAP01); without it, the first
  map of the file.
- `--sky flat`: the flat of the ceilings of the sky, which are not drawn;
  F_SKY1 without it (Hexen: F_SKY, Strife: F_SKY001).
- `--sky-texture name`: the sky texture of every map; without it, the one
  of the Doom engine for each map (Strife: SKYMNT02).
- `--select path`, `--select-type type`: a `selectElement` command applied
  at start; `--commands file`: a file polled for `GuiViewerCommand` lines.
- `--requests file`: a file where the requests of the window to its host
  are appended as `GuiViewerRequest` lines (`GuiViewerRequestFileWriter`).

As a `GuiViewerController`, the window shows the elements its host selects
(the paths of `DoomViewerElementPath`, where the arrays of the geometry of
a map, `vertices`, `lineDefs`, `sideDefs` and `sectors`, are in its group
`Geometry`, and those of its BSP, `segs`, `subSectors` and `nodes`, in its
group `Bsp2D`: `wad.contents.Levels.E1M1.Bsp2D.nodes.node[237]`). A map (its lump,
such as `wad.contents.Levels.E1M3`, or any element inside it) is shown
(`DoomMapViewer.showMapNamed`), unless a demo plays. A palette of PLAYPAL, or one of its
colors, is drawn over the map by `Jogl4RGBColorPaletteRenderer`, with two
white triangles pointing to the selected color. COLORMAP, or one of its
light maps, is drawn by `Jogl4DoomColorMapRenderer`: a palette A and the
palette B that the map gives it; A is the palette of `setColorMapPalette`,
the first one of PLAYPAL until the host chooses another. ENDOOM (a lump of
type `DoomTextScreen`) is drawn as the VGA shows it by
`Jogl4VgaTextScreenDumpRenderer`: the image of its `VgaTextScreenDump` with
the 8 x 16 font of the IBM VGA (`etc/fonts/ibmVga8x16.f16`, read the first
time), scaled by the largest whole factor that fits in the window and with
the nearest pixel. A texture, a flat of `FlatTextures`, a patch of the walls
of `WallTextures`, a sprite of `Sprites`, a picture of the HUD or the
GUI of the game, of `HUD` or `GUI`, or a character of the font of the
messages, of `FONT` (its lump or anything inside it), is drawn
over the window by `Jogl4DoomTextureLumpRenderer`, in the colors of the first palette
of PLAYPAL: at its own size in the upper right corner, under its name, its
kind and its size in pixels and in bytes, when it takes part in an animation
of the engine its animation under it, playing at 35 tics per second with its
frames (`DoomTextureLumpPersistence`; for a sprite, the frames of its sprite
seen from its angle, placed by their origin), and the same picture enlarged by
the largest whole factor that fits in the rest of the window, at the left. A
wall texture that TEXTURE1 or TEXTURE2 defines, in `Patches` (`texture[k]` or
anything inside it, its `offset[k]`, or the lump for its first one), is drawn
the same way by `Jogl4DoomTextureCompositionRenderer`: the texture with each
of its patches inside a frame of its color, and the patches taken apart beside
it or under it, with their names, their indexes in PNAMES and their origins; a
`patch[p]` of it has white and wider frames. A demo
(a lump of type `DoomDemo`, or its array of
commands) is played by `DoomMapViewer.playDemo`, with its tic in the title of
the window; one of its commands pauses it after the tic of that command
(`DoomMapViewer.pauseDemoAt`), so that going from command to command moves
the player tic by tic, forward or back; the demo, its commands or another
element of the same lump go on from there (`resumeDemo`). The things of a
map (its array `things`, of type `DoomMapThing[]`) are shown in its scene,
and one of them (`thing[k]` or one of its fields) alone
(`DoomMapViewer.selectThings`): blocks of the shape and the color of their
category, standing on the floor and facing their angle, in both modes of the
camera. The vertices of a map (its array `vertices`, of type `Vector2Di[]`),
or one of them (`vertex[k]` or one of its fields), are shown from above with an
orthogonal camera, as red points with a white box from the lowest to the
highest 3D vertex of each selected one and its index
(`DoomMapViewer.selectVertices`); a click near a vertex there asks the host to
select it (`selectElementRequested`; without a listener the window selects
it), and near a vertex that only the 3D model has writes a note beside it. The
lines of a map (its array `lineDefs`, of type `DoomLine[]`), or one of them
(`lineDef[k]` or one of its fields), are shown in the same way, in yellow over
the white edges of the 3D model (`DoomMapViewer.selectLines`), and a click near
a line asks the host to select it. The sides of the lines (the array
`sideDefs`, of type `DoomLineSide[]`), or one of them (`sideDef[k]` or one of
its fields), are shown as oriented edges, each one with a mark into its
sector, and one of them among the edges of its sector
(`DoomMapViewer.selectLineSides`), with its wall seen from the front, with its
textures, in the upper right corner; a click asks the host for the side of the
line where the pointer is, or for the wall that is seen there at the eyes of
the player. The sectors of a map (its array `sectors`, of type
`DoomSector[]`) are shown as the wires of its 3D model from above, and one of
them (`sector[k]` or one of its fields) with its floor, its ceiling and the
walls that face it, with their textures, among those wires, and its flats in
the upper left corner (`DoomMapViewer.selectSectors`); a click asks the host
for the sector of the surface under the pointer, in the plan view and at the
eyes of the player. One node of the BSP of a map (`node[k]` of its array
`nodes`, of type `DoomBspNode[]`, or one of its fields) is drawn over the
wires of the map from above (`DoomMapViewer.selectNodes`), with the sub
sectors of its subtree with their surfaces: the frames of the boxes of its
children, of the colors of their boxes in the drawing of the tree and with
the names of the children, its partition line clipped to the box of the
vertices of the map, and the arrow of its direction from the square of its
origin; the whole array frames the map and draws the root of the tree the
same way. One leaf of the BSP, a sub sector (`subSector[k]` of its array
`subSectors`, of type `DoomBspLeaf[]`, or one of its fields), is drawn with
its surfaces among the wires of the map from above
(`DoomMapViewer.selectLeaves`): its walls in yellow, its openings, which the
partition lines of the nodes above it make, in dashed cyan, and its table in
the upper left corner; the whole array draws every leaf over the whole map. A
click asks the host for the leaf of the surface under the pointer, in the
plan view and at the eyes of the player. One line segment of the BSP, a seg
(`seg[k]` of its array `segs`, of type `DoomBspLineSegment[]`, or one of its
fields), is drawn inside its leaf, as the leaves are drawn, as an oriented
edge with a mark into the leaf (`DoomMapViewer.selectLineSegments`), with the
wall of the side of its line in the upper right corner and the span of the
line segment framed on it; the whole array draws every line segment over the
whole map. A click asks the host for the line segment of the side where the
pointer is, near a line, in the plan view, and for the one of the wall under
the pointer at the eyes of the player. The REJECT matrix of a map (`reject`,
of type `DoomSectorReachRejectionTable`) shows the cell of
`setSectorReachPair`, a pair of sectors, when the host chose one in that map
(`DoomMapViewer.selectSectorReach`): both sectors with their surfaces among
the wires of the map from above, the sight line between their centers in
yellow with their numbers, and in the upper left corner the two sectors and
what the bit of the pair says; with no cell chosen it shows the wires of the
whole map. The BLOCKMAP of a map (`blockMap`, of type `DoomLineBlockGrid`, its
`header`, `offsets` or `lists`) shows its grid over the wires of the map from
above, with the lines of every list; an `offset[k]` shows the block k, and a
`list[j]` (or one of its words) the blocks that point to it, with the lines of
the list (`DoomMapViewer.selectBlockGrid`). Any other selection removes them,
and stops the demo. The palettes, light maps, screens of text and demos are
read once for each lump. The commands go through `getCommandQueue()` and are
applied once per frame, in `display`, where the OpenGL context is current.

The player walks on the map, without a game: no weapon, no doors that open,
no exits; it goes through the lines with a sector behind them (the doors),
and only the one sided walls stop it. Page Down and Page Up change the map,
going round; Shift-2 and Shift-1 go to the next and the previous map, and
stop at the last and the first one. The function keys change the
configuration of the renderer (F8 or T: textures). Tab goes to the free
camera over the map, where a yellow arrow shows where the player is and
where it looks. Escape asks the host to select nothing, through the
`GuiViewerListener` of `setGuiViewerListener` (the one of `--requests`); the
window clears nothing itself, the host answers with an
`unselectAllElements` command. Without a listener, Escape ends the program.
*/
public class DoomExample implements
    GuiViewerController,
    GLEventListener,
    KeyListener,
    MouseListener,
    MouseMotionListener,
    MouseWheelListener
{
    private static final int WINDOW_WIDTH = 960;
    private static final int WINDOW_HEIGHT = 600;
    /// The frames per second while the camera moves: twice the tics of the engine
    private static final double FRAMES_PER_SECOND = 70.0;
    private static final int COMMAND_POLL_MILLISECONDS = 100;
    /// How far the pointer goes between its press and its release in a click, in pixels
    private static final double CLICK_DISTANCE = 4.0;
    /// The font of the screens of text, in the `etc` folder of VITRAL
    private static final String VGA_FONT_FILE = "fonts/ibmVga8x16.f16";
    /// The ancestors of the working folder where `etc` is looked for
    private static final int ETC_SEARCH_DEPTH = 6;

    /**
    The last selection the host sent
    */
    private record DoomViewerRequest(String elementName, String type)
    {
    }

    /**
    The cell of the REJECT matrix of a map that the host chose: a pair of
    sectors
    */
    private record DoomViewerSectorReachPair(String lump, int from, int to)
    {
    }

    /**
    Reads a lump that starts at the position of `in`
    */
    private interface LumpReader<T>
    {
        T read(PersistenceElement in, int size) throws IOException;
    }

    private final DoomMapViewer viewer;
    // The title of the window is the one of the viewer, unless -title gives one
    private final boolean titleFromViewer;
    private final long startNanoseconds;
    private final String wadFile;
    private final GuiViewerCommandQueue commandQueue;
    private final Jogl4RGBColorPaletteRenderer paletteRenderer;
    private final Jogl4DoomColorMapRenderer colorMapRenderer;
    private final Jogl4VgaTextScreenDumpRenderer textScreenRenderer;
    private final Jogl4DoomTextureLumpRenderer textureLumpRenderer;
    private final Jogl4DoomTextureCompositionRenderer textureCompositionRenderer;
    private final Map<String, ArrayList<RGBColorPalette>> palettes;
    private final Map<String, DoomColorMaps> colorMaps;
    private final Map<String, VgaTextScreenDump> textScreens;
    /// The texture of each lump read, null for a lump that could not be read as one
    private final Map<String, DoomTextureLump> textureLumps;
    /// The wall textures by their lump and index, null for one that could not be read
    private final Map<String, DoomTextureComposition> textureCompositions;
    /// The demo of each lump read, null for a lump that is not a demo of Doom
    private final Map<String, DoomDemo> demos;
    private WadDirectory directory;
    private DoomViewerRequest request;
    /// True when the selection, or the palette A, changed after the last frame
    private boolean requestPending;
    private RGBColorPalette hudPalette;
    private String hudName;
    private int hudColor;
    private String colorMapPaletteLump;
    private int colorMapPalette;
    /// The cell of the REJECT matrix chosen by the host, or null
    private DoomViewerSectorReachPair sectorReachPair;
    private RGBColorPalette hudColorMapOriginal;
    private DoomColorMap hudColorMap;
    private VgaTextScreenDump hudTextScreen;
    private DoomTextureLump hudTextureLump;
    /// The step of the animation of the texture drawn last, to draw again when it changes
    private int textureLumpStep;
    private DoomTextureComposition hudTextureComposition;
    private int selectedPatch;
    private VgaFont vgaFont;
    private GuiViewerListener listener;
    /// Where the main button was pressed, until the pointer goes away from there, or null
    private Point pressed;
    private int width;
    private int height;
    private boolean closing;
    private GLCanvas canvas;
    private JFrame frame;
    private Timer timer;

    private DoomExample(DoomMapViewer inViewer, String inWadFile, boolean inTitleFromViewer)
    {
        viewer = inViewer;
        wadFile = inWadFile;
        titleFromViewer = inTitleFromViewer;
        startNanoseconds = System.nanoTime();
        commandQueue = new GuiViewerCommandQueue();
        paletteRenderer = new Jogl4RGBColorPaletteRenderer(AwtSystem::calculateLabelImage);
        colorMapRenderer = new Jogl4DoomColorMapRenderer(AwtSystem::calculateLabelImage);
        textScreenRenderer = new Jogl4VgaTextScreenDumpRenderer();
        textureLumpRenderer = new Jogl4DoomTextureLumpRenderer(AwtSystem::calculateLabelImage);
        textureCompositionRenderer = new Jogl4DoomTextureCompositionRenderer(AwtSystem::calculateLabelImage);
        palettes = new HashMap<String, ArrayList<RGBColorPalette>>();
        colorMaps = new HashMap<String, DoomColorMaps>();
        textScreens = new HashMap<String, VgaTextScreenDump>();
        textureLumps = new HashMap<String, DoomTextureLump>();
        textureCompositions = new HashMap<String, DoomTextureComposition>();
        demos = new HashMap<String, DoomDemo>();
        directory = null;
        request = null;
        requestPending = false;
        hudPalette = null;
        hudName = "";
        hudColor = -1;
        colorMapPaletteLump = "PLAYPAL";
        colorMapPalette = 0;
        sectorReachPair = null;
        hudColorMapOriginal = null;
        hudColorMap = null;
        hudTextScreen = null;
        hudTextureLump = null;
        textureLumpStep = -1;
        hudTextureComposition = null;
        selectedPatch = -1;
        vgaFont = null;
        listener = null;
        pressed = null;
        width = WINDOW_WIDTH;
        height = WINDOW_HEIGHT;
        closing = false;
    }

    /**
    The commands of the host, applied once per frame by `display`
    */
    public GuiViewerCommandQueue getCommandQueue()
    {
        return commandQueue;
    }

    @Override
    public void selectElement(String elementName, String type)
    {
        request = new DoomViewerRequest(elementName, type);
        requestPending = true;
    }

    @Override
    public void unselectAllElements()
    {
        request = null;
        requestPending = true;
    }

    @Override
    public void setGuiViewerListener(GuiViewerListener inListener)
    {
        listener = inListener;
    }

    /**
    Chooses the palette A that the light maps are applied to, shown in the
    next frame.
    @param lump the name of a lump of palettes, such as `"PLAYPAL"`
    @param palette the index of the palette in the lump
    */
    public void setColorMapPalette(String lump, int palette)
    {
        colorMapPaletteLump = lump;
        colorMapPalette = palette;
        requestPending = true;
        if ( canvas != null ) {
            canvas.repaint();
        }
    }

    /**
    Chooses the cell of the REJECT matrix of a map that its selection shows,
    a pair of different sectors, shown in the next frame.
    @param lump the name of the lump of the map, such as `"E1M1"`
    @param from the sector where the monster is, the row of the cell
    @param to the sector of its target, the column of the cell
    */
    public void setSectorReachPair(String lump, int from, int to)
    {
        sectorReachPair = new DoomViewerSectorReachPair(lump, from, to);
        requestPending = true;
        if ( canvas != null ) {
            canvas.repaint();
        }
    }

    /**
    Shows what the last selection names.
    PRE: the OpenGL context is current, as a demo may change the map
    */
    private void applyRequest(GL4 gl)
    {
        requestPending = false;
        applyPalette();
        applyColorMap();
        applyTextScreen();
        applyTextureLump();
        applyTextureComposition();
        DoomViewerVertexSelection selectedVertices = request == null ? null :
            DoomViewerElementPath.vertexOf(request.elementName(), request.type());
        if ( selectedVertices == null ) {
            viewer.unselectAllVertices();
        }
        DoomViewerLineSelection selectedLines = request == null ? null :
            DoomViewerElementPath.lineOf(request.elementName(), request.type());
        DoomViewerLineSideSelection selectedLineSides = request == null ? null :
            DoomViewerElementPath.lineSideOf(request.elementName(), request.type());
        // Going from the lines to their sides or back stays in the plan view, with the configuration of the other one
        if ( selectedLines == null && selectedLineSides == null ) {
            viewer.unselectAllLines();
            viewer.unselectAllLineSides();
        }
        DoomViewerSectorSelection selectedSectors = request == null ? null :
            DoomViewerElementPath.sectorOf(request.elementName(), request.type());
        if ( selectedSectors == null ) {
            viewer.unselectAllSectors();
        }
        DoomViewerNodeSelection selectedNodes = request == null ? null :
            DoomViewerElementPath.nodeOf(request.elementName(), request.type());
        if ( selectedNodes == null ) {
            viewer.unselectAllNodes();
        }
        DoomViewerLeafSelection selectedLeaves = request == null ? null :
            DoomViewerElementPath.leafOf(request.elementName(), request.type());
        if ( selectedLeaves == null ) {
            viewer.unselectAllLeaves();
        }
        DoomViewerLineSegmentSelection selectedLineSegments = request == null ? null :
            DoomViewerElementPath.lineSegmentOf(request.elementName(), request.type());
        if ( selectedLineSegments == null ) {
            viewer.unselectAllLineSegments();
        }
        final String selectedReach = request == null ? null :
            DoomViewerElementPath.sectorReachRejectionOf(request.elementName(), request.type());
        if ( selectedReach == null ) {
            viewer.unselectAllSectorReach();
        }
        final DoomViewerBlockGridSelection selectedBlockGrid = request == null ? null :
            DoomViewerElementPath.blockGridOf(request.elementName(), request.type());
        if ( selectedBlockGrid == null ) {
            viewer.unselectAllBlockGrid();
        }
        applyDemo(gl);
        applyMap(gl, selectedVertices != null || selectedLines != null || selectedLineSides != null ||
            selectedSectors != null || selectedNodes != null || selectedLeaves != null ||
            selectedLineSegments != null || selectedReach != null || selectedBlockGrid != null);
        applyThings();
        if ( selectedVertices != null ) {
            viewer.selectVertices(selectedVertices.getLump(), selectedVertices.getVertex());
        }
        if ( selectedLines != null ) {
            viewer.selectLines(selectedLines.getLump(), selectedLines.getLine());
        }
        if ( selectedLineSides != null ) {
            viewer.selectLineSides(selectedLineSides.getLump(), selectedLineSides.getLineSide());
        }
        if ( selectedSectors != null ) {
            viewer.selectSectors(selectedSectors.getLump(), selectedSectors.getSector());
        }
        if ( selectedNodes != null ) {
            viewer.selectNodes(selectedNodes.getLump(), selectedNodes.getNode());
        }
        if ( selectedLeaves != null ) {
            viewer.selectLeaves(selectedLeaves.getLump(), selectedLeaves.getLeaf());
        }
        if ( selectedLineSegments != null ) {
            viewer.selectLineSegments(selectedLineSegments.getLump(), selectedLineSegments.getLineSegment());
        }
        if ( selectedReach != null ) {
            final DoomViewerSectorReachPair pair = sectorReachPair;
            if ( pair != null && pair.lump().equals(selectedReach) ) {
                viewer.selectSectorReach(selectedReach, pair.from(), pair.to());
            }
            else {
                viewer.selectSectorReach(selectedReach, -1, -1);
            }
        }
        if ( selectedBlockGrid != null ) {
            viewer.selectBlockGrid(selectedBlockGrid.getLump(), selectedBlockGrid.getBlock(),
                selectedBlockGrid.getList(), selectedBlockGrid.getWord());
        }
        updateTitle();
    }

    private void applyPalette()
    {
        hudPalette = null;
        DoomViewerPaletteSelection selection = request == null ? null :
            DoomViewerElementPath.paletteOf(request.elementName(), request.type());
        if ( selection == null ) {
            return;
        }
        try {
            ArrayList<RGBColorPalette> lumpPalettes = palettesOf(selection.getLump());
            if ( lumpPalettes != null && selection.getPalette() < lumpPalettes.size() ) {
                hudPalette = lumpPalettes.get(selection.getPalette());
                hudName = selection.getPaletteName();
                hudColor = selection.getColor();
            }
        }
        catch ( IOException e ) {
            reportError("The palette could not be read: " + e.getMessage());
        }
    }

    /**
    The light map that the selection names, with its palette A
    */
    private void applyColorMap()
    {
        hudColorMapOriginal = null;
        hudColorMap = null;
        DoomViewerColorMapSelection selection = request == null ? null :
            DoomViewerElementPath.colorMapOf(request.elementName(), request.type());
        if ( selection == null ) {
            return;
        }
        try {
            DoomColorMaps maps = colorMapsOf(selection.getLump());
            ArrayList<RGBColorPalette> lumpPalettes = palettesOf(colorMapPaletteLump);
            if ( maps == null || lumpPalettes == null || selection.getMap() >= maps.getCount() ||
                 colorMapPalette < 0 || colorMapPalette >= lumpPalettes.size() ) {
                return;
            }
            hudColorMapOriginal = lumpPalettes.get(colorMapPalette);
            hudColorMap = maps.getMap(selection.getMap());
        }
        catch ( IOException e ) {
            reportError("The light maps could not be read: " + e.getMessage());
        }
    }

    /**
    The screen of text that the selection names, and the font to draw it
    */
    private void applyTextScreen()
    {
        hudTextScreen = null;
        String lumpName = request == null ? null :
            DoomViewerElementPath.textScreenOf(request.elementName(), request.type());
        if ( lumpName == null ) {
            return;
        }
        try {
            hudTextScreen = textScreens.get(lumpName);
            if ( hudTextScreen == null ) {
                hudTextScreen = readLump(lumpName, (in, size) ->
                    new VgaTextScreenDump(DoomTextScreenPersistence.importTextScreen(in, size).toBytes()));
                if ( hudTextScreen != null ) {
                    textScreens.put(lumpName, hudTextScreen);
                }
            }
        }
        catch ( IOException e ) {
            reportError("The screen of text could not be read: " + e.getMessage());
        }
        if ( hudTextScreen != null && vgaFont == null ) {
            loadVgaFont();
        }
    }

    /**
    The texture that the selection names, a flat or a patch of the walls, and the palettes to draw it
    */
    private void applyTextureLump()
    {
        hudTextureLump = null;
        String lumpName = request == null ? null : DoomViewerElementPath.textureLumpOf(request.elementName());
        if ( lumpName == null ||
             DoomViewerElementPath.textScreenOf(request.elementName(), request.type()) != null ) {
            return;
        }
        try {
            if ( !textureLumps.containsKey(lumpName) ) {
                textureLumps.put(lumpName, readTextureLump(lumpName));
            }
            hudTextureLump = textureLumps.get(lumpName);
            palettesOf("PLAYPAL");
        }
        catch ( IOException e ) {
            textureLumps.put(lumpName, null);
            reportError("The texture could not be read: " + e.getMessage());
        }
    }

    /**
    Reads a texture of the WAD, which needs the whole WAD for its animation; null when the WAD has no such lump
    */
    private DoomTextureLump readTextureLump(String lumpName) throws IOException
    {
        FilePersistenceElement wad = new FilePersistenceElement(new File(wadFile));
        try {
            if ( directory == null ) {
                directory = WadArchivePersistence.importDirectory(wad);
            }
            final int index = directory.findLump(lumpName);
            return index < 0 ? null : DoomTextureLumpPersistence.importTextureLump(wad, directory, index);
        }
        finally {
            wad.close();
        }
    }

    /**
    The wall texture of TEXTURE1 or TEXTURE2 that the selection names, and the palettes to draw it
    */
    private void applyTextureComposition()
    {
        final DoomViewerTextureSelection selection =
            request == null ? null : DoomViewerElementPath.textureOf(request.elementName());
        hudTextureComposition = null;
        selectedPatch = -1;
        if ( selection == null ) {
            return;
        }
        final String key = selection.getLump() + "[" + selection.getTexture() + "]";
        try {
            if ( !textureCompositions.containsKey(key) ) {
                textureCompositions.put(key, readTextureComposition(selection));
            }
            hudTextureComposition = textureCompositions.get(key);
            selectedPatch = selection.getPatch();
            palettesOf("PLAYPAL");
        }
        catch ( IOException e ) {
            textureCompositions.put(key, null);
            reportError("The wall texture could not be read: " + e.getMessage());
        }
    }

    private DoomTextureComposition readTextureComposition(DoomViewerTextureSelection selection) throws IOException
    {
        FilePersistenceElement wad = new FilePersistenceElement(new File(wadFile));
        try {
            if ( directory == null ) {
                directory = WadArchivePersistence.importDirectory(wad);
            }
            return DoomTextureCompositionPersistence.importComposition(wad, directory, selection.getLump(),
                selection.getTexture());
        }
        finally {
            wad.close();
        }
    }

    /**
    The step of the animation of the texture shown at a time, in seconds; -1 without an animated texture
    */
    private int textureLumpStepAt(double time)
    {
        if ( hudTextureLump == null || !hudTextureLump.isAnimated() ) {
            return -1;
        }
        return hudTextureLump.getFrameAt(ticOf(time));
    }

    private static long ticOf(double time)
    {
        return (long)Math.floor(time * DoomPlayerMotion.TICS_PER_SECOND);
    }

    /**
    Reads the font of the screens of text from the `etc` folder of VITRAL
    */
    private void loadVgaFont()
    {
        Path path = findEtcFile(VGA_FONT_FILE);
        if ( path == null ) {
            reportError("The VGA font was not found: etc/" + VGA_FONT_FILE +
                " (set VITRAL_HOME to the folder of VITRAL)");
            return;
        }
        try {
            FilePersistenceElement in = new FilePersistenceElement(path.toFile());
            try {
                vgaFont = VgaFontPersistence.importFont(in, (int)Files.size(path));
            }
            finally {
                in.close();
            }
        }
        catch ( IOException e ) {
            reportError("The VGA font could not be read: " + e.getMessage());
        }
    }

    /**
    A file of the `etc` folder of VITRAL: the one of VITRAL_HOME, or else the
    first `etc` of the working folder or its ancestors (`../../../../etc`
    from the folder of this program); null when none has it
    */
    private static Path findEtcFile(String name)
    {
        String home = System.getenv("VITRAL_HOME");
        if ( home != null && !home.isEmpty() ) {
            Path candidate = Paths.get(home, "etc").resolve(name);
            if ( Files.isRegularFile(candidate) ) {
                return candidate;
            }
        }
        Path folder = Paths.get(System.getProperty("user.dir")).toAbsolutePath().normalize();
        for ( int i = 0; i <= ETC_SEARCH_DEPTH && folder != null; i++ ) {
            Path candidate = folder.resolve("etc").resolve(name);
            if ( Files.isRegularFile(candidate) ) {
                return candidate;
            }
            folder = folder.getParent();
        }
        return null;
    }

    /**
    Plays the demo that the selection names (the lump or its commands), going
    on from where it is when it is the demo shown; a command pauses it after
    the tic of the command. Another element of the lump of the demo shown
    goes on with it, and any other selection stops it
    */
    private void applyDemo(GL4 gl)
    {
        DoomViewerDemoSelection selection = request == null ? null :
            DoomViewerElementPath.demoOf(request.elementName(), request.type());
        if ( selection == null ) {
            String lump = request == null ? null : DoomViewerElementPath.lumpOf(request.elementName());
            if ( lump != null && lump.equals(viewer.getDemoName()) ) {
                viewer.resumeDemo();
            }
            else {
                viewer.stopDemo();
            }
            return;
        }
        final String lump = selection.getLump();
        try {
            DoomDemo demo = demoOf(lump);
            if ( demo == null ) {
                viewer.stopDemo();
                return;
            }
            final int command = selection.getCommand();
            if ( command >= 0 ) {
                viewer.pauseDemoAt(gl, lump, demo, command / demo.getPlayerCount() + 1);
            }
            else if ( lump.equals(viewer.getDemoName()) ) {
                viewer.resumeDemo();
            }
            else {
                viewer.playDemo(gl, lump, demo, 0);
            }
        }
        catch ( IOException e ) {
            viewer.stopDemo();
            reportError("The demo could not be played: " + e.getMessage());
        }
    }

    /**
    Shows the map that the selection is inside of (the lump of a map or any
    element of it), unless a demo plays; any other selection keeps the map
    shown
    @param keepsThePlan whether the selection is seen in the plan view
    */
    private void applyMap(GL4 gl, boolean keepsThePlan)
    {
        String lump = request == null ? null : DoomViewerElementPath.lumpOf(request.elementName());
        if ( lump == null || viewer.getDemoName() != null ) {
            return;
        }
        try {
            viewer.showMapNamed(gl, lump, keepsThePlan);
        }
        catch ( IOException e ) {
            reportError("The map could not be read: " + e.getMessage());
        }
    }

    /**
    Shows in the scene the things of a map that the selection names (the
    array of things of the map, or one of them), when it is the map shown;
    any other selection removes them
    */
    private void applyThings()
    {
        DoomViewerThingSelection selection = request == null ? null :
            DoomViewerElementPath.thingOf(request.elementName(), request.type());
        if ( selection == null ) {
            viewer.unselectAllThings();
            return;
        }
        viewer.selectThings(selection.getLump(), selection.getThing());
    }

    /**
    The palettes of a lump, read once; null when the WAD has no such lump
    */
    private ArrayList<RGBColorPalette> palettesOf(String lumpName) throws IOException
    {
        ArrayList<RGBColorPalette> cached = palettes.get(lumpName);
        if ( cached != null ) {
            return cached;
        }
        ArrayList<RGBColorPalette> lumpPalettes = readLump(lumpName, DoomPalettePersistence::importPalettes);
        if ( lumpPalettes != null ) {
            palettes.put(lumpName, lumpPalettes);
        }
        return lumpPalettes;
    }

    /**
    The light maps of a lump, read once; null when the WAD has no such lump
    */
    private DoomColorMaps colorMapsOf(String lumpName) throws IOException
    {
        DoomColorMaps cached = colorMaps.get(lumpName);
        if ( cached != null ) {
            return cached;
        }
        DoomColorMaps maps = readLump(lumpName, DoomColorMapPersistence::importColorMaps);
        if ( maps != null ) {
            colorMaps.put(lumpName, maps);
        }
        return maps;
    }

    /**
    The demo of a lump, read once; null when the WAD has no such lump or it
    is not a demo of Doom
    */
    private DoomDemo demoOf(String lumpName) throws IOException
    {
        if ( demos.containsKey(lumpName) ) {
            return demos.get(lumpName);
        }
        DoomDemo demo = readLump(lumpName, DoomDemoPersistence::importDemo);
        demos.put(lumpName, demo);
        return demo;
    }

    /**
    Reads a lump of the WAD; null when the WAD has no such lump
    */
    private <T> T readLump(String lumpName, LumpReader<T> reader) throws IOException
    {
        FilePersistenceElement wad = new FilePersistenceElement(new File(wadFile));
        try {
            if ( directory == null ) {
                directory = WadArchivePersistence.importDirectory(wad);
            }
            final int index = directory.findLump(lumpName);
            if ( index < 0 ) {
                return null;
            }
            WadLump lump = directory.getLump(index);
            wad.seek(lump.getPosition());
            return reader.read(wad, lump.getSize());
        }
        finally {
            wad.close();
        }
    }

    /**
    The title of the viewer, unless -title gave one
    */
    private void updateTitle()
    {
        if ( !titleFromViewer || frame == null ) {
            return;
        }
        final String title = viewer.getTitle();
        if ( !title.equals(frame.getTitle()) ) {
            frame.setTitle(title);
        }
    }

    private static void reportError(String message)
    {
        Logger.reportMessage("DoomExample", Logger.ERROR, "DoomExample", message);
    }

    private void fillGUIWithCanvas()
    {
        GLProfile profile = GLProfile.get(GLProfile.GL4);
        GLCapabilities caps = new GLCapabilities(profile);
        caps.setDepthBits(24);
        canvas = new GLCanvas(caps);
        canvas.addGLEventListener(this);
        canvas.addMouseListener(this);
        canvas.addMouseMotionListener(this);
        canvas.addMouseWheelListener(this);
        canvas.addKeyListener(this);
        canvas.setFocusable(true);
        // Tab changes the mode of the camera instead of moving the focus
        canvas.setFocusTraversalKeysEnabled(false);
    }

    public static void main(String[] args)
    {
        final DoomExampleOptions options = new DoomExampleOptions();
        final WindowSystemOptions windowOptions = new WindowSystemOptions(WINDOW_WIDTH, WINDOW_HEIGHT,
            "DoomExample", false);
        CommandLineParser parser = new CommandLineParser("DoomExample", "[options] [FILE.wad]");
        options.configure(parser);
        parser.addGroup(windowOptions);
        CommandLineParseResult result = parser.parse(args);
        int[] exitCode = {0};
        if ( CommandLineParser.reportOutcome(parser, result, exitCode) ) {
            System.exit(exitCode[0]);
        }
        options.takeOperands(result);
        if ( !Jogl4Renderer.verifyOpenGLAvailability() ) {
            reportError("Failed to load OpenGL 4");
            System.exit(1);
        }

        DoomMapViewer viewer = null;
        try {
            viewer = new DoomMapViewer(options.getWadFile(), options.getMapName(),
                options.getSkyFlat(), options.getSkyTexture());
        }
        catch ( IOException e ) {
            reportError("Input/Output error: " + e.getMessage() +
                ". VITRAL has no WAD files: copy yours to etc/wad");
            System.exit(1);
        }
        catch ( IllegalStateException e ) {
            reportError(e.getMessage());
            System.exit(1);
        }

        DoomExample instance = new DoomExample(viewer, options.getWadFile(), !windowOptions.isTitleGiven());
        instance.fillGUIWithCanvas();
        if ( !options.getRequestsFile().isEmpty() ) {
            instance.setGuiViewerListener(new GuiViewerRequestFileWriter(new File(options.getRequestsFile())));
        }
        if ( !options.getSelectPath().isEmpty() ) {
            instance.commandQueue.push(GuiViewerCommand.selectElement(options.getSelectPath(),
                options.getSelectType()));
        }

        instance.frame = new JFrame(viewer.getTitle());
        instance.frame.add(instance.canvas, BorderLayout.CENTER);
        instance.frame.setDefaultCloseOperation(WindowConstants.DO_NOTHING_ON_CLOSE);
        instance.frame.setSize(WINDOW_WIDTH, WINDOW_HEIGHT);
        instance.frame.addKeyListener(instance);
        instance.frame.addWindowListener(new java.awt.event.WindowAdapter() {
            @Override
            public void windowClosing(java.awt.event.WindowEvent e)
            {
                instance.requestClose();
            }
        });
        AwtSystem.applyWindowSystemOptions(instance.frame, windowOptions);
        if ( instance.titleFromViewer ) {
            instance.frame.setTitle(viewer.getTitle());
        }
        instance.frame.setVisible(true);
        instance.canvas.requestFocusInWindow();

        // In GAME_MODE the player moves with the time: a frame at least
        // each tic of the engine. Else, a frame when the images seen change,
        // also the frame of the animation of the texture in the HUD
        instance.timer = new Timer((int)(1000.0 / FRAMES_PER_SECOND), (e) -> {
            final double now = instance.currentTime();
            if ( (instance.viewer.isAnimated() && instance.viewer.isFrameDue(now)) ||
                 instance.textureLumpStepAt(now) != instance.textureLumpStep ) {
                instance.canvas.repaint();
            }
        });
        instance.timer.start();
        if ( !options.getCommandsFile().isEmpty() ) {
            instance.pollCommands(new File(options.getCommandsFile()));
        }
    }

    /**
    Polls a file for commands, and draws a frame when some arrive
    */
    private void pollCommands(File file)
    {
        GuiViewerCommandFilePoller poller = new GuiViewerCommandFilePoller(file);
        Timer commandTimer = new Timer(COMMAND_POLL_MILLISECONDS, (e) -> {
            try {
                if ( poller.poll(commandQueue) > 0 ) {
                    canvas.repaint();
                }
            }
            catch ( IOException ex ) {
                reportError("Cannot read the commands: " + ex.getMessage());
            }
        });
        commandTimer.start();
    }

    /**
    The time since the program started, in seconds
    */
    private double currentTime()
    {
        return (System.nanoTime() - startNanoseconds) / 1.0e9;
    }

    @Override
    public void display(GLAutoDrawable drawable)
    {
        GL4 gl = drawable.getGL().getGL4();
        commandQueue.applyPending(this);
        if ( requestPending ) {
            applyRequest(gl);
        }
        if ( viewer.isAnimated() ) {
            viewer.tick(currentTime());
        }
        viewer.display(gl);
        if ( viewer.getDemoName() != null ) {
            updateTitle();
        }
        if ( hudPalette != null ) {
            paletteRenderer.draw(gl, hudPalette, hudName, hudColor, 0, 0, width, height);
        }
        if ( hudColorMap != null ) {
            colorMapRenderer.draw(gl, hudColorMapOriginal, hudColorMap, 0, 0, width, height);
        }
        if ( hudTextScreen != null && vgaFont != null ) {
            textScreenRenderer.draw(gl, hudTextScreen, vgaFont, 0, 0, width, height);
        }
        final double now = currentTime();
        textureLumpStep = textureLumpStepAt(now);
        final ArrayList<RGBColorPalette> playPal =
            hudTextureLump == null && hudTextureComposition == null ? null : palettes.get("PLAYPAL");
        if ( hudTextureLump != null && playPal != null && !playPal.isEmpty() ) {
            textureLumpRenderer.draw(gl, hudTextureLump, playPal.get(0), ticOf(now), width, height);
        }
        if ( hudTextureComposition != null && playPal != null && !playPal.isEmpty() ) {
            textureCompositionRenderer.draw(gl, hudTextureComposition, playPal.get(0), selectedPatch, width,
                height);
        }
    }

    @Override
    public void init(GLAutoDrawable drawable)
    {
    }

    @Override
    public void dispose(GLAutoDrawable drawable)
    {
        paletteRenderer.disposeGlResources(drawable.getGL().getGL4());
        colorMapRenderer.disposeGlResources(drawable.getGL().getGL4());
        textScreenRenderer.disposeGlResources(drawable.getGL().getGL4());
        textureLumpRenderer.disposeGlResources(drawable.getGL().getGL4());
        textureCompositionRenderer.disposeGlResources(drawable.getGL().getGL4());
        viewer.dispose(drawable.getGL().getGL4());
    }

    @Override
    public void reshape(GLAutoDrawable drawable, int x, int y, int xSize, int ySize)
    {
        width = xSize;
        height = ySize;
        viewer.reshape(drawable.getGL().getGL4(), xSize, ySize);
    }

    @Override
    public void mouseEntered(MouseEvent e)
    {
        canvas.requestFocusInWindow();
    }

    @Override
    public void mouseExited(MouseEvent e)
    {
    }

    @Override
    public void mousePressed(MouseEvent e)
    {
        pressed = e.getButton() == MouseEvent.BUTTON1 ? e.getPoint() : null;
        viewer.mousePressed(AwtSystem.awt2vsdkEvent(e));
        canvas.repaint();
    }

    @Override
    public void mouseReleased(MouseEvent e)
    {
        viewer.mouseReleased(AwtSystem.awt2vsdkEvent(e));
        forgetThePressAwayFrom(e);
        if ( pressed != null && e.getButton() == MouseEvent.BUTTON1 ) {
            pickElement(e);
        }
        pressed = null;
        canvas.repaint();
    }

    private void forgetThePressAwayFrom(MouseEvent e)
    {
        if ( pressed != null && pressed.distance(e.getPoint()) > CLICK_DISTANCE ) {
            pressed = null;
        }
    }

    /**
    Asks the host to select the vertex, the line, the side of a line or the
    line segment of the BSP near the pointer, or the sector or the leaf of the
    BSP under it; without a host, selects it
    */
    private void pickElement(MouseEvent e)
    {
        final double x = (double)e.getX() * width / Math.max(1, canvas.getWidth());
        final double y = (double)e.getY() * height / Math.max(1, canvas.getHeight());
        final int vertex = viewer.pickVertexAt(x, y);
        final int line = viewer.pickLineAt(x, y);
        final int lineSide = viewer.pickLineSideAt(x, y);
        final int sector = viewer.pickSectorAt(x, y);
        final int leaf = viewer.pickLeafAt(x, y);
        final int lineSegment = viewer.pickLineSegmentAt(x, y);
        if ( vertex >= 0 ) {
            requestElement(DoomViewerElementPath.pathOfVertex(viewer.getMapName(), vertex),
                DoomViewerElementPath.VERTEX_TYPE);
        }
        else if ( line >= 0 ) {
            requestElement(DoomViewerElementPath.pathOfLine(viewer.getMapName(), line),
                DoomViewerElementPath.LINE_TYPE);
        }
        else if ( lineSide >= 0 ) {
            requestElement(DoomViewerElementPath.pathOfLineSide(viewer.getMapName(), lineSide),
                DoomViewerElementPath.LINE_SIDE_TYPE);
        }
        else if ( sector >= 0 ) {
            requestElement(DoomViewerElementPath.pathOfSector(viewer.getMapName(), sector),
                DoomViewerElementPath.SECTOR_TYPE);
        }
        else if ( leaf >= 0 ) {
            requestElement(DoomViewerElementPath.pathOfLeaf(viewer.getMapName(), leaf),
                DoomViewerElementPath.LEAF_TYPE);
        }
        else if ( lineSegment >= 0 ) {
            requestElement(DoomViewerElementPath.pathOfLineSegment(viewer.getMapName(), lineSegment),
                DoomViewerElementPath.LINE_SEGMENT_TYPE);
        }
    }

    private void requestElement(String path, String type)
    {
        if ( listener == null ) {
            selectElement(path, type);
        }
        else {
            listener.selectElementRequested(path, type);
        }
    }

    @Override
    public void mouseClicked(MouseEvent e)
    {
        viewer.mouseClicked(AwtSystem.awt2vsdkEvent(e));
        canvas.repaint();
    }

    @Override
    public void mouseMoved(MouseEvent e)
    {
        viewer.mouseMoved(AwtSystem.awt2vsdkEvent(e));
        canvas.repaint();
    }

    @Override
    public void mouseDragged(MouseEvent e)
    {
        forgetThePressAwayFrom(e);
        viewer.mouseDragged(AwtSystem.awt2vsdkEvent(e));
        canvas.repaint();
    }

    @Override
    public void mouseWheelMoved(MouseWheelEvent e)
    {
        viewer.mouseWheelMoved(AwtSystem.awt2vsdkEvent(e));
        canvas.repaint();
    }

    /**
    The viewer handles the keys with the OpenGL context current, as changing
    the map releases the GPU copies of the previous one
    */
    @Override
    public void keyPressed(KeyEvent e)
    {
        if ( e.getKeyCode() == KeyEvent.VK_ESCAPE ) {
            if ( listener != null ) {
                listener.unselectAllElementsRequested();
            }
            else {
                requestClose();
            }
            return;
        }
        final vsdk.toolkit.gui.KeyEvent event = AwtSystem.awt2vsdkEvent(e);
        canvas.invoke(true, (drawable) -> {
            try {
                viewer.keyPressed(drawable.getGL().getGL4(), event);
            }
            catch ( IOException ioException ) {
                Logger.reportMessage("DoomExample", Logger.ERROR, "DoomExample",
                    "Input/Output error: " + ioException.getMessage());
            }
            return true;
        });
        updateTitle();
        canvas.repaint();
    }

    @Override
    public void keyReleased(KeyEvent e)
    {
        viewer.keyReleased(AwtSystem.awt2vsdkEvent(e));
        canvas.repaint();
    }

    @Override
    public void keyTyped(KeyEvent e)
    {
    }

    private void requestClose()
    {
        if ( closing ) {
            return;
        }
        closing = true;

        if ( timer != null ) {
            timer.stop();
        }

        if ( canvas != null ) {
            canvas.destroy();
        }

        if ( frame != null ) {
            frame.dispose();
        }

        System.exit(0);
    }
}
