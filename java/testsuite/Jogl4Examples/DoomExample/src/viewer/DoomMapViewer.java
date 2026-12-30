package viewer;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Locale;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.scene.WalkCommand;
import vsdk.toolkit.environment.scene.doom.DoomBspLineSegmentElevation;
import vsdk.toolkit.environment.scene.doom.DoomLineSideElevation;
import vsdk.toolkit.environment.scene.doom.DoomLineSideElevationPart;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.camera.CameraController;
import vsdk.toolkit.gui.camera.CameraControllerAquynza;
import vsdk.toolkit.gui.camera.CameraControllerWalker;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;
import vsdk.toolkit.gui.RendererConfigurationController;
import vsdk.toolkit.gui.viewer.doom.DoomMapWallPicker;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.doom.DoomMapPersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.image.doom.DoomMapMediaPersistence;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.media.doom.DoomPictureAnimationRange;
import vsdk.toolkit.physics.doom.DoomDemo;
import vsdk.toolkit.physics.doom.DoomDemoPlayback;
import vsdk.toolkit.physics.doom.DoomPlayerMotion;
import vsdk.toolkit.physics.doom.DoomSceneWalker;
import vsdk.toolkit.render.jogl.Jogl4DoomLineSideElevationRenderer;
import vsdk.toolkit.render.jogl.Jogl4DoomMapThingViewerRenderer;
import vsdk.toolkit.render.jogl.Jogl4DoomSectorFlatsRenderer;

/**
Shows the maps of a WAD file with OpenGL 4, one at a time, with their
textures, their flats and their sky (`DoomMapScene`). It is a component
without a window: its host makes an OpenGL context current and calls its
lifecycle (`display`, `reshape`, `dispose`) and its key and mouse methods.

The camera starts in `GAME_MODE`: it is the eyes of the first player, which
starts where its thing is and walks on the map as in the game
(`CameraControllerWalker` with a `DoomSceneWalker`: the arrows, W A S D,
Shift, Alt, Caps Lock and dragging the mouse), climbing the steps, falling
and with the bob of the walk. There is no game: no weapon, no doors that
open, no exits. The map does not change, so the player goes through the
lines with a sector behind them (the doors, the secret doors, the windows)
and only the one sided walls stop it. Home puts the player at its start
again. Tab goes to the free camera, over the whole map and looking at its
center, with a yellow arrow where the player is and facing where it looks
(`Jogl4DoomMapThingViewerRenderer`), which flies with the keys and the mouse of
`CameraControllerAquynza` (Home puts it over the map again), and back to the
player where it was. The function keys change the configuration of the
renderer (`RendererConfigurationController`: F2 wires, F3 surfaces, F7 the
shading, F8 or T the textures, ...). Page Down and Page Up show the next and
the previous map, going round; Shift-2 and Shift-1 show the next and the
previous map, and do nothing at the last and at the first map. The host
calls `tick` with the time while `isAnimated` is true, and draws again when
`isFrameDue`. Escape is left to the host.

`playDemo` plays a demo (`DoomDemoPlayback`): it shows the map of
the demo and the camera is the eyes of the player, which walks with the
commands of the demo from the start of the first player instead of the keys
and the mouse. Only the walk: there are no monsters, no weapons and no doors
that open, so the walk drifts from the one of the game as soon as the game
would have gone another way. `pauseDemoAt` stops it after a given tic, going
forward from the tic where it is or playing it again from its start to go
back, and `resumeDemo` goes on from there. The demo goes on in both modes: Tab
goes to the free camera, where the yellow arrow walks with the player while
the camera flies with the keys and the mouse, and back to the eyes of the
player. At the eyes of the player only Tab and the keys of the renderer act,
and the maps do not change while it plays; `stopDemo` goes back to the mode
before it.

`selectThings` shows things of the map in its scene (`Jogl4DoomMapThingViewerRenderer`):
all of them or one, as blocks of the shape and the color of their category
(yellow arrows for the starts of the players, red arrows for the monsters,
cyan stars for the destinations of the teleports...), in both modes: over
the scene in the free mode, and in it at the eyes of the player.
`unselectAllThings` removes them, and showing another map too.

`selectVertices` shows vertices of the map (`DoomMapVertexViewer`): all of
them or one, as white boxes from the lowest to the highest 3D vertex of each
one, with its index. It turns off everything of the configuration of the
renderer but the points, so that the map is only its vertices, red, over
black, and goes to the free mode with the camera in a plan view: orthogonal,
looking down, with the whole map framed, or the selected vertex in its center
with what is around it (Home frames it again). `pickVertexAt` gives the vertex
under the pointer there. Tab goes to the eyes of the player, where the
vertices and the boxes are seen in 3D, and back to the plan view.
`unselectAllVertices` gives back the configuration and the mode before it, and
showing another map or playing a demo too.

`selectLines` does the same with the lines of the map (`DoomMapLineViewer`):
all of them or one, as yellow frames with a line at each height of the floors
and the ceilings at its sides. The configuration keeps the points and the
wires, so that the edges of the 3D model are white lines and its vertices red
points; the numbers of the vertices are written over them, or only those of
the two vertices of the selected line, and the plan view frames that line with
what is around it. `pickLineAt` gives the line under the pointer, and
`unselectAllLines` gives back what was before.

`selectLineSides` shows their oriented edges instead, over the surfaces of the
map without its wires and points, which are the sides of the lines: each one
with a mark into its sector, which is at its right; one alone is drawn among
the other edges of its sector, which the plan view frames, and its wall is
seen from the front, with its textures, in the upper right corner
(`DoomLineSideElevation`), in both modes. `pickLineSideAt` also works at the
eyes of the player, where it gives the wall under the pointer.

`selectSectors` shows the sectors of the map (`DoomMapSectorViewer`): the
configuration keeps only the wires, so that the map is the white edges of its
3D model, and a sector alone is drawn with its surfaces, its floor, its
ceiling and the walls that face it, with their textures and without wires,
which the plan view frames with what is around it. With all of them selected
the whole map is framed. A sector alone also has its ceiling over its floor
in the upper left corner, each one with its name (`DoomSectorFlatsPainter`),
in both modes. `pickSectorAt` gives the sector of the surface under the
pointer, in the plan view and at the eyes of the player.

`selectNodes` shows the nodes of the BSP of the map (`DoomMapNodeViewer`) in
the same plan view, with the wires of the map as the sectors do: a node alone
has the sub sectors of its subtree drawn with their surfaces among the wires
of the rest of the map, and over them its figure (`DoomBspNodePainter`), the
frames of the boxes of its children, of the colors of their boxes in the
drawing of the tree (`DoomBspTreeLayout`), its partition line clipped to the
box of the vertices of the map and the arrow of its direction from the square
of its origin, and the view frames its boxes with what is around them. With
all of them selected the whole map is framed, with the root of the tree drawn
the same way, its number followed by `(root)`, and its subtree, the whole
map, with its surfaces.

`selectLeaves` shows the leaves of the BSP of the map, its sub sectors
(`DoomMapLeafViewer`), in the same plan view, with the wires of the map as
the nodes do: a leaf alone is drawn with its surfaces among the wires of the
rest of the map, and over it its figure (`DoomBspLeafPainter`): its walls,
the line segments of the leaf, in yellow with a mark into it, and its
openings, the edges that the partition lines of the nodes above it make, in
dashed cyan with the number of the node of each one, with its table (its
sector, its line segments and its openings) in the upper left corner; the
view frames it with what is around it. With all of them selected the whole
map is framed with its surfaces and every leaf over it, thin.
`pickLeafAt` gives the leaf of the surface under the pointer, in the plan
view and at the eyes of the player.

`selectLineSegments` shows the line segments of the BSP of the map, its
segs (`DoomMapLineSegmentViewer`), in the same plan view and with the same
configuration as the leaves: a line segment alone is drawn inside its leaf,
which the viewer of the leaves draws (its surfaces, its walls, its openings
and its table, where the row of the line segment is white), as an oriented
edge with a mark into the leaf and the numbers of its vertices, and its wall
is seen from the front in the upper right corner, in both modes: the wall of
the whole side of its line, with its textures, the span of the line segment
framed in white, the rest under a veil and the cuts of the BSP in cyan
(`DoomBspLineSegmentElevation`). With all of them selected the whole map is
framed with its surfaces and every line segment over it.
`pickLineSegmentAt` gives the line segment of the side where the pointer is,
near a line, in the plan view, and the one of the wall that is seen at the
eyes of the player.

`selectSectorReach` shows a cell of the REJECT matrix of the map, a pair of
sectors (`DoomMapSectorReachViewer`), in the same plan view and with the same
configuration as the sectors: both sectors with their surfaces among the
wires of the rest of the map, the sight line from the center of the first one
to the center of the second one, yellow, with their numbers at its ends, and
in the upper left corner the two sectors and what the bit of the pair says.
The view frames both sectors; with the matrix alone it frames the whole map.

`selectBlockGrid` shows the BLOCKMAP of the map (`DoomMapBlockGridViewer`)
in the same plan view, over the wires of the map: the grid of blocks of 128
map units with its origin, and the lines of every list, yellow the two sided
ones and red the one sided ones; or the block of an offset, or the blocks of
a list, veiled and framed in cyan, with the lines of their list, thick and
numbered, and the line of a selected word of the list in white. The HUD says
the size of the grid, or the blocks, their list and its lines.

The configuration of the plan view is set only when it is entered: what the
user changes then with the function keys (the surfaces, the textures) stays
while other elements of the same kind are selected. Vertices, lines, sides,
sectors, nodes, leaves, line segments, the cells of the REJECT matrix and the BLOCKMAP have each their own. The
sides, the sectors, the nodes, the leaves, the line segments, the cells of the REJECT matrix and the BLOCKMAP also
keep the mode: the plan view is entered in the free mode, and the eyes
of the player (Tab) stay while other elements of the same kind are selected.

The liquids and the walls that change or scroll in the game do it here too,
with the tics of the clock that the host gives to `tick`; when nothing else
moves, `isFrameDue` says when there is something new to draw.
*/
public class DoomMapViewer
{
    /**
    The demo that plays: its commands, the player that walks with them, with
    its own eyes for the free mode, and the mode of the camera before it
    */
    private static final class DoomMapViewerDemo
    {
        private final String name;
        private final DoomDemoPlayback playback;
        private CameraControllerWalker player;
        private final Camera eyes;
        private final int previousMode;
        private boolean paused;

        private DoomMapViewerDemo(String inName, DoomDemoPlayback inPlayback,
            CameraControllerWalker inPlayer, Camera inEyes, int inPreviousMode)
        {
            name = inName;
            playback = inPlayback;
            player = inPlayer;
            eyes = inEyes;
            previousMode = inPreviousMode;
            paused = false;
        }
    }

    /**
    What the viewer goes back to when none of its vertices, lines, their
    sides, sectors, nodes, leaves or line segments, nor its REJECT matrix or
    its BLOCKMAP, are selected any more
    @param plan what the plan view was entered for: `PLAN_OF_VERTICES`,
    `PLAN_OF_LINES`, `PLAN_OF_LINE_SIDES`, `PLAN_OF_SECTORS`, `PLAN_OF_NODES`,
    `PLAN_OF_LEAVES`, `PLAN_OF_LINE_SEGMENTS`, `PLAN_OF_SECTOR_REACH` or
    `PLAN_OF_BLOCK_GRID`
    */
    private record DoomMapViewerBeforePlan(RendererConfiguration quality, int mode, int plan)
    {
    }

    /// The modes of the camera
    public static final int FREE_MODE = 0;
    public static final int GAME_MODE = 1;

    /// The kinds of the plan view, each one with its own configuration
    private static final int PLAN_OF_VERTICES = 0;
    private static final int PLAN_OF_LINES = 1;
    private static final int PLAN_OF_LINE_SIDES = 2;
    private static final int PLAN_OF_SECTORS = 3;
    private static final int PLAN_OF_NODES = 4;
    private static final int PLAN_OF_LEAVES = 5;
    private static final int PLAN_OF_LINE_SEGMENTS = 6;
    private static final int PLAN_OF_SECTOR_REACH = 7;
    private static final int PLAN_OF_BLOCK_GRID = 8;

    /// The distance a key moves the camera, in map units
    private static final double CAMERA_STEP = 32.0;
    /// The vertical field of view of the engine, in degrees: 2 atan(100 / 160)
    private static final double GAME_FIELD_OF_VIEW = 64.0107;

    private final String wadName;
    private FilePersistenceElement wad;
    private WadDirectory directory;
    private ArrayList<Integer> maps;
    private final String skyFlat;
    private final String skyTexture;
    private int current;
    private int mode;
    private final Camera camera;
    private final CameraControllerAquynza controller;
    /// The player on the map, also in the free mode, where the arrow shows it
    private DoomSceneWalker walker;
    /// The camera at the eyes of the player in `GAME_MODE`, or null in the free mode
    private CameraControllerWalker gameController;
    private final RendererConfiguration quality;
    private final RendererConfigurationController qualityController;
    private DoomMapScene scene;
    /// The selected things of the map, and where the player is in the free mode
    private final Jogl4DoomMapThingViewerRenderer things;
    private final DoomMapVertexViewer vertices;
    private final DoomMapLineViewer lines;
    private final DoomMapSectorViewer sectors;
    private final DoomMapNodeViewer nodes;
    private final DoomMapLeafViewer leaves;
    /// The selected line segments, inside their leaves, with the wall of one in the HUD
    private final DoomMapLineSegmentViewer segs;
    /// The REJECT matrix, with the two sectors of its chosen cell
    private final DoomMapSectorReachViewer reach;
    /// The BLOCKMAP, with its selected blocks and their lines
    private final DoomMapBlockGridViewer blockGrid;
    /// The wall of the selected side of a line, seen from the front in the HUD, or null
    private DoomLineSideElevation elevation;
    private final Jogl4DoomLineSideElevationRenderer elevationRenderer;
    /// The flats of the selected sector, in the HUD
    private final Jogl4DoomSectorFlatsRenderer flatsRenderer;
    /// The tic of the animations of the images, from the clock of the host
    private int animationTic;
    /// What was before the plan view of the vertices or of the lines, or null when none is selected
    private DoomMapViewerBeforePlan beforePlan;
    /// Whether the plan view is as it was framed: the camera was not moved since then
    private boolean planFramed;
    /// True once the scene went to the GPU
    private boolean drawn;
    /// The demo that plays, with the mode of the camera before it, or null
    private DoomMapViewerDemo demo;

    /**
    Reads the directory of the WAD and the first map to show.
    @param wadPath the WAD file, kept open while the viewer lives
    @param mapName the first map to show (E1M1, MAP01), or empty for the first
    map of the file
    @param inSkyFlat the flat of the ceilings of the sky, which are not drawn
    @param inSkyTexture the sky texture, or empty for the one of the engine for
    the name of each map (`skyTextureOf`)
    @throws IOException when the file cannot be read, has no maps, or
    has not the map asked for
    */
    public DoomMapViewer(String wadPath, String mapName, String inSkyFlat, String inSkyTexture)
        throws IOException
    {
        wadName = new File(wadPath).getName();
        wad = null;
        directory = new WadDirectory();
        maps = new ArrayList<Integer>();
        skyFlat = inSkyFlat;
        skyTexture = inSkyTexture;
        current = 0;
        mode = GAME_MODE;
        camera = new Camera();
        controller = new CameraControllerAquynza(camera);
        walker = null;
        gameController = null;
        quality = new RendererConfiguration();
        qualityController = new RendererConfigurationController(quality);
        scene = null;
        things = new Jogl4DoomMapThingViewerRenderer();
        vertices = new DoomMapVertexViewer();
        lines = new DoomMapLineViewer();
        sectors = new DoomMapSectorViewer();
        nodes = new DoomMapNodeViewer();
        leaves = new DoomMapLeafViewer();
        segs = new DoomMapLineSegmentViewer();
        reach = new DoomMapSectorReachViewer();
        blockGrid = new DoomMapBlockGridViewer();
        elevation = null;
        elevationRenderer = new Jogl4DoomLineSideElevationRenderer(AwtSystem::calculateLabelImage);
        flatsRenderer = new Jogl4DoomSectorFlatsRenderer(AwtSystem::calculateLabelImage);
        animationTic = 0;
        beforePlan = null;
        planFramed = false;
        drawn = false;
        demo = null;

        // FileNotFoundException says "wadPath (No such file or directory)"
        wad = new FilePersistenceElement(new File(wadPath));
        try {
            directory = WadArchivePersistence.importDirectory(wad);
            maps = DoomMapPersistence.findMaps(directory);
            if ( maps.size() == 0 ) {
                throw new IOException(wadPath + " has no maps");
            }
            int first = 0;
            if ( !mapName.isEmpty() ) {
                first = -1;
                for ( int i = 0; i < maps.size(); i++ ) {
                    if ( directory.getLump(maps.get(i)).getName().equalsIgnoreCase(mapName) ) {
                        first = i;
                    }
                }
                if ( first < 0 ) {
                    throw new IOException(wadPath + " has no map " + mapName);
                }
            }
            controller.setDeltaMovement(CAMERA_STEP);
            quality.setShadingType(RendererConfiguration.SHADING_TYPE_NOLIGHT);
            quality.setSurfaces(true);
            quality.setWires(false);
            quality.setTexture(true);
            show(null, first);
        }
        catch ( IOException | RuntimeException e ) {
            gameController = null;
            walker = null;
            scene = null;
            wad.close();
            wad = null;
            throw e;
        }
    }

    /**
    The name of the WAD, the map, its number and its size, for the title of the
    window, and the demo that plays
    */
    public String getTitle()
    {
        final String demoTitle = demo == null ? "" : " - " + demo.name +
            ", tic " + String.valueOf((long)demo.playback.getTic()) +
            " of " + String.valueOf((long)demo.playback.getDemo().getTicCount()) +
            (demo.paused ? " (paused)" : "");
        return "DoomExample - " + wadName + " - " +
            directory.getLump(maps.get(current)).getName() + " (" +
            String.valueOf((long)(current + 1)) + " of " +
            String.valueOf((long)maps.size()) + "), " +
            String.valueOf((long)scene.getRenderer().getTriangleCount()) +
            " triangles" + demoTitle;
    }

    /**
    Plays a demo: shows its map and makes the player walk from
    its start with the commands of the demo, at the eyes of the player, from
    the tic `firstTic` (the tics before it are played at once). A demo that
    plays is replaced, in the mode it was watched.
    PRE: the OpenGL context of the host is current, as the scene of the
    previous map leaves the GPU when the map changes
    @throws IOException when the WAD has not the map of the demo
    */
    public void playDemo(GL4 gl, String name, DoomDemo inDemo, int firstTic) throws IOException
    {
        final String mapName = inDemo.getMapName(hasEpisodes());
        final int index = indexOfMap(mapName);
        if ( index < 0 ) {
            throw new IOException(wadName + " has no map " + mapName);
        }
        leaveThePlan();
        final int previousMode = demo == null ? mode : demo.previousMode;
        final int nextMode = demo == null ? GAME_MODE : mode;
        demo = null;
        mode = nextMode;
        if ( index == current ) {
            startThePlayer();
        }
        else {
            try {
                show(gl, index);
            }
            catch ( IOException | RuntimeException e ) {
                setMode(previousMode);
                throw e;
            }
        }
        final DoomDemoPlayback playback = new DoomDemoPlayback(inDemo);
        for ( int tic = 0; tic < firstTic; tic++ ) {
            final WalkCommand command = playback.nextCommand();
            if ( command == null ) {
                break;
            }
            walker.tic(command);
        }
        final Camera eyes = new Camera();
        final CameraControllerWalker player = new CameraControllerWalker(eyes, walker);
        player.setCommandSource(playback);
        demo = new DoomMapViewerDemo(name, playback, player, eyes, previousMode);
        if ( nextMode == GAME_MODE ) {
            lookAsThePlayer();
        }
    }

    /**
    Pauses a demo after its first `tics` tics, playing it when it is not the
    demo that plays: the tics after the current one are played at once, and
    an earlier tic plays the demo again from its start.
    PRE: the OpenGL context of the host is current, as `playDemo` may change
    the map
    @throws IOException when the WAD has not the map of the demo
    */
    public void pauseDemoAt(GL4 gl, String name, DoomDemo inDemo, int tics) throws IOException
    {
        if ( demo == null || !demo.name.equals(name) || tics < demo.playback.getTic() ) {
            playDemo(gl, name, inDemo, tics);
        }
        else {
            while ( demo.playback.getTic() < tics ) {
                final WalkCommand command = demo.playback.nextCommand();
                if ( command == null ) {
                    break;
                }
                walker.tic(command);
            }
        }
        demo.paused = true;
        demo.player.setCamera(mode == GAME_MODE ? camera : demo.eyes);
    }

    /**
    Goes on with a paused demo, from its tic
    */
    public void resumeDemo()
    {
        if ( demo == null || !demo.paused ) {
            return;
        }
        demo.paused = false;
        final Camera playerCamera = mode == GAME_MODE ? camera : demo.eyes;
        demo.player = new CameraControllerWalker(playerCamera, walker);
        demo.player.setCommandSource(demo.playback);
        if ( mode == GAME_MODE ) {
            gameController = demo.player;
        }
    }

    /**
    Whether a demo is paused
    */
    public boolean isDemoPaused()
    {
        return demo != null && demo.paused;
    }

    /**
    Whether the player walks with a demo, which is not paused and has not ended
    */
    public boolean isDemoPlaying()
    {
        return demo != null && !demo.paused && !demo.playback.isFinished();
    }

    /**
    The seconds from the start of the demo shown to its tic, or 0
    */
    public double getDemoSeconds()
    {
        return demo == null ? 0.0 : (double)demo.playback.getTic() / DoomPlayerMotion.TICS_PER_SECOND;
    }

    /**
    Stops the demo that plays, if any, and goes back to the mode of the camera
    before it
    */
    public void stopDemo()
    {
        if ( demo == null ) {
            return;
        }
        final int previousMode = demo.previousMode;
        demo = null;
        setMode(previousMode);
    }

    /**
    Shows the map with a name (E1M1, MAP01), unless it is the map shown or a
    demo plays, which keeps its map.
    PRE: the OpenGL context of the host is current, as the scene of the
    previous map leaves the GPU when the map changes
    @param keepsThePlan whether elements of the kind shown in the plan view
    will be selected in the new map, which keeps the configuration
    @return whether the WAD has a map with that name
    @throws IOException when the map cannot be read
    */
    public boolean showMapNamed(GL4 gl, String mapName, boolean keepsThePlan) throws IOException
    {
        final int index = indexOfMap(mapName);
        if ( index < 0 ) {
            return false;
        }
        if ( index != current && demo == null ) {
            final DoomMapViewerBeforePlan before = beforePlan;
            final RendererConfiguration previousQuality = new RendererConfiguration();
            previousQuality.clone(quality);
            show(gl, index);
            if ( keepsThePlan && before != null ) {
                beforePlan = before;
                quality.clone(previousQuality);
            }
        }
        return true;
    }

    /**
    Shows things of the map with a name in its scene: all of them, or the one
    with an index among the things of the map; nothing when it is not the map
    shown
    @param thing the index of the thing, or -1 for all of them
    @return whether the map is the map shown
    */
    public boolean selectThings(String mapName, int thing)
    {
        if ( indexOfMap(mapName) != current ) {
            things.unselectAllThings();
            return false;
        }
        if ( thing < 0 ) {
            things.selectAllThings();
        }
        else {
            things.selectThing(thing);
        }
        return true;
    }

    /**
    Removes the things shown in the scene
    */
    public void unselectAllThings()
    {
        things.unselectAllThings();
    }

    /**
    Shows vertices of the map with a name, from above: all of them, or the one
    with an index among the vertices of the map; nothing when it is not the map
    shown or it has not that vertex. Selecting again what is selected leaves
    the view as it is
    @param vertex the index of the vertex, or -1 for all of them
    @return whether the vertices are shown
    */
    public boolean selectVertices(String mapName, int vertex)
    {
        if ( indexOfMap(mapName) != current || demo != null || vertex >= scene.getMap().getVertices().size() ) {
            leaveThePlan();
            return false;
        }
        if ( vertices.isSelected(vertex) ) {
            return true;
        }
        lines.unselectAll();
        sectors.unselectAll();
        nodes.unselectAll();
        leaves.unselectAll();
        elevation = null;
        segs.unselectAll();
        reach.unselectAll();
        blockGrid.unselectAll();
        enterThePlan(PLAN_OF_VERTICES);
        if ( vertex < 0 ) {
            vertices.selectAllVertices();
        }
        else {
            vertices.selectVertex(vertex);
        }
        setMode(FREE_MODE);
        return true;
    }

    /**
    Shows lines of the map with a name, from above: all of them, or the one
    with an index among the lines of the map; nothing when it is not the map
    shown or it has not that line. Selecting again what is selected leaves
    the view as it is
    @param line the index of the line, or -1 for all of them
    @return whether the lines are shown
    */
    public boolean selectLines(String mapName, int line)
    {
        if ( indexOfMap(mapName) != current || demo != null || line >= scene.getMap().getLines().size() ) {
            leaveThePlan();
            return false;
        }
        if ( lines.isLineSelected(line) ) {
            return true;
        }
        vertices.unselectAllVertices();
        sectors.unselectAll();
        nodes.unselectAll();
        leaves.unselectAll();
        enterThePlan(PLAN_OF_LINES);
        elevation = null;
        segs.unselectAll();
        reach.unselectAll();
        blockGrid.unselectAll();
        if ( line < 0 ) {
            lines.selectAllLines();
        }
        else {
            lines.selectLine(line);
        }
        setMode(FREE_MODE);
        return true;
    }

    /**
    The line of the map near a pixel of the plan view of the lines; a line
    that only the 3D model has gets a note beside it instead, until the next
    call
    @param x from the left of the viewport, in its pixels
    @param y from the top of the viewport, in its pixels
    @return the index of the line among the lines of the map, or -1 for none
    */
    public int pickLineAt(double x, double y)
    {
        if ( !lines.hasLineSelection() || mode != FREE_MODE ) {
            return -1;
        }
        return lines.pickLine(camera, scene::createSurfaces, x, y);
    }

    /**
    Shows sides of the lines of the map with a name, as oriented edges and
    from above: all of them, or the one with an index among the sides of the
    map; nothing when it is not the map shown or it has not that side.
    Selecting again what is selected leaves the view as it is, and selecting
    other sides at the eyes of the player stays there
    @param lineSide the index of the side, or -1 for all of them
    @return whether the sides are shown
    */
    public boolean selectLineSides(String mapName, int lineSide)
    {
        if ( indexOfMap(mapName) != current || demo != null || lineSide >= scene.getMap().getLineSides().size() ) {
            leaveThePlan();
            return false;
        }
        if ( lines.isLineSideSelected(lineSide) ) {
            return true;
        }
        vertices.unselectAllVertices();
        sectors.unselectAll();
        nodes.unselectAll();
        leaves.unselectAll();
        final boolean staysAtTheEyes = !enterThePlan(PLAN_OF_LINE_SIDES) && mode == GAME_MODE;
        elevation = null;
        segs.unselectAll();
        reach.unselectAll();
        blockGrid.unselectAll();
        if ( lineSide < 0 ) {
            lines.selectAllLineSides();
        }
        else {
            lines.selectLineSide(lineSide);
            elevation = DoomLineSideElevation.ofLineSide(scene.getMap(), scene.getMedia(), lineSide);
        }
        if ( !lines.hasSelection() ) {
            leaveThePlan();
            return false;
        }
        if ( !staysAtTheEyes ) {
            setMode(FREE_MODE);
        }
        return true;
    }

    /**
    The side of a line of the map at a pixel while the sides are shown. In the
    plan view it is the one where the pixel is, near the line, or the other one
    of the line when that one is selected; with the notes of `pickLineAt`. At
    the eyes of the player it is the one of the wall that is seen at the pixel
    (`DoomMapWallPicker`), and none over a floor, a ceiling or the sky
    @param x from the left of the viewport, in its pixels
    @param y from the top of the viewport, in its pixels
    @return the index of the side among the sides of the map, or -1 for none
    */
    public int pickLineSideAt(double x, double y)
    {
        if ( !lines.hasLineSideSelection() ) {
            return -1;
        }
        if ( mode == GAME_MODE ) {
            return new DoomMapWallPicker(scene.getMap(), scene.getMedia()).pick(camera, x, y);
        }
        return lines.pickLineSide(camera, scene::createSurfaces, x, y);
    }

    /**
    Shows sectors of the map with a name: the whole map as its wires, and the
    sector with an index with its surfaces, from above; all of them, framing
    the whole map, with -1; nothing when it is not the map shown or it has not
    that sector. Selecting again what is selected leaves the view as it is,
    and selecting other sectors at the eyes of the player stays there
    @param sector the index of the sector, or -1 for all of them
    @return whether the sectors are shown
    */
    public boolean selectSectors(String mapName, int sector)
    {
        if ( indexOfMap(mapName) != current || demo != null || sector >= scene.getMap().getSectors().size() ) {
            leaveThePlan();
            return false;
        }
        if ( sectors.isSelected(sector) ) {
            return true;
        }
        vertices.unselectAllVertices();
        lines.unselectAll();
        nodes.unselectAll();
        leaves.unselectAll();
        elevation = null;
        segs.unselectAll();
        reach.unselectAll();
        blockGrid.unselectAll();
        final boolean staysAtTheEyes = !enterThePlan(PLAN_OF_SECTORS) && mode == GAME_MODE;
        if ( sector < 0 ) {
            sectors.selectAllSectors();
        }
        else {
            sectors.selectSector(sector);
        }
        if ( !staysAtTheEyes ) {
            setMode(FREE_MODE);
        }
        return true;
    }

    /**
    Shows nodes of the BSP of the map with a name, from above, over the wires
    of the map: the node with an index as its figure, framing the boxes of its
    children; all of them, framing the whole map with the root of the tree
    drawn, with -1; nothing when it is not the map shown or it has not that
    node. Selecting again what is selected leaves the view as it is, and
    selecting other nodes at the eyes of the player stays there
    @param node the index of the node, or -1 for all of them
    @return whether the nodes are shown
    */
    public boolean selectNodes(String mapName, int node)
    {
        if ( indexOfMap(mapName) != current || demo != null || node >= scene.getMap().getNodes().size() ) {
            leaveThePlan();
            return false;
        }
        if ( nodes.isSelected(node) ) {
            return true;
        }
        vertices.unselectAllVertices();
        lines.unselectAll();
        sectors.unselectAll();
        leaves.unselectAll();
        elevation = null;
        segs.unselectAll();
        reach.unselectAll();
        blockGrid.unselectAll();
        final boolean staysAtTheEyes = !enterThePlan(PLAN_OF_NODES) && mode == GAME_MODE;
        if ( node < 0 ) {
            nodes.selectAllNodes();
        }
        else {
            nodes.selectNode(node);
        }
        if ( !staysAtTheEyes ) {
            setMode(FREE_MODE);
        }
        return true;
    }

    /**
    Shows leaves of the BSP of the map with a name (its sub sectors), from
    above, over the wires of the map: the leaf with an index with its
    surfaces, its walls, its openings and its table, framing it; all of them,
    framing the whole map with its surfaces, with -1; nothing when it is not
    the map shown or it has not that leaf. Selecting again what is selected
    leaves the view as it is, and selecting other leaves at the eyes of the
    player stays there
    @param leaf the index of the leaf, or -1 for all of them
    @return whether the leaves are shown
    */
    public boolean selectLeaves(String mapName, int leaf)
    {
        if ( indexOfMap(mapName) != current || demo != null || leaf >= scene.getMap().getLeaves().size() ) {
            leaveThePlan();
            return false;
        }
        if ( leaves.isSelected(leaf) ) {
            return true;
        }
        vertices.unselectAllVertices();
        lines.unselectAll();
        sectors.unselectAll();
        nodes.unselectAll();
        elevation = null;
        segs.unselectAll();
        reach.unselectAll();
        blockGrid.unselectAll();
        final boolean staysAtTheEyes = !enterThePlan(PLAN_OF_LEAVES) && mode == GAME_MODE;
        if ( leaf < 0 ) {
            leaves.selectAllLeaves();
        }
        else {
            leaves.selectLeaf(leaf);
        }
        if ( !staysAtTheEyes ) {
            setMode(FREE_MODE);
        }
        return true;
    }

    /**
    Shows line segments of the BSP of the map with a name (its segs), from
    above, over the wires of the map: the line segment with an index inside
    its leaf, with its wall in the HUD, framing the leaf; all of them,
    framing the whole map with its surfaces, with -1; nothing when it is not
    the map shown or it has not that line segment. Selecting again what is
    selected leaves the view as it is, and selecting other line segments at
    the eyes of the player stays there
    @param lineSegment the index of the line segment, or -1 for all of them
    @return whether the line segments are shown
    */
    public boolean selectLineSegments(String mapName, int lineSegment)
    {
        if ( indexOfMap(mapName) != current || demo != null ||
            lineSegment >= scene.getMap().getLineSegments().size() ) {
            leaveThePlan();
            return false;
        }
        if ( segs.isSelected(lineSegment) ) {
            return true;
        }
        vertices.unselectAllVertices();
        lines.unselectAll();
        sectors.unselectAll();
        nodes.unselectAll();
        leaves.unselectAll();
        elevation = null;
        reach.unselectAll();
        blockGrid.unselectAll();
        final boolean staysAtTheEyes = !enterThePlan(PLAN_OF_LINE_SEGMENTS) && mode == GAME_MODE;
        if ( lineSegment < 0 ) {
            segs.selectAllLineSegments();
        }
        else {
            segs.selectLineSegment(lineSegment);
        }
        if ( !segs.hasSelection() ) {
            leaveThePlan();
            return false;
        }
        if ( !staysAtTheEyes ) {
            setMode(FREE_MODE);
        }
        return true;
    }

    /**
    Shows a cell of the REJECT matrix of the map with a name, from above, over
    the wires of the map: the two sectors of the cell with their surfaces and
    the sight line between their centers, framing both, or the matrix alone,
    framing the whole map, with -1; nothing when it is not the map shown.
    Selecting again what is selected leaves the view as it is, and selecting
    other cells at the eyes of the player stays there
    @param from the sector where the monster is, the row of the cell, or -1 for none
    @param to the sector of its target, the column of the cell, or -1 for none
    @return whether the matrix is shown
    */
    public boolean selectSectorReach(String mapName, int from, int to)
    {
        if ( indexOfMap(mapName) != current || demo != null ) {
            leaveThePlan();
            return false;
        }
        if ( reach.isSelected(from, to) ) {
            return true;
        }
        blockGrid.unselectAll();
        vertices.unselectAllVertices();
        lines.unselectAll();
        sectors.unselectAll();
        nodes.unselectAll();
        leaves.unselectAll();
        elevation = null;
        segs.unselectAll();
        final boolean staysAtTheEyes = !enterThePlan(PLAN_OF_SECTOR_REACH) && mode == GAME_MODE;
        if ( from < 0 || to < 0 ) {
            reach.selectTable();
        }
        else {
            reach.selectPair(from, to);
        }
        if ( !staysAtTheEyes ) {
            setMode(FREE_MODE);
        }
        return true;
    }

    /**
    Shows the BLOCKMAP of the map with a name, from above, over the wires of
    the map: the whole grid with the lines of every list (block and list -1),
    the block of an offset or the blocks of a list with the lines of their
    list, framing them, and the line of a word of the list in white; nothing
    when it is not the map shown. Selecting again what is selected leaves the
    view as it is, and selecting other parts of the grid at the eyes of the
    player stays there
    @param block the block of a selected offset, or -1
    @param list the index of a selected list, in the order of the lump, or -1
    @param word the index of a selected word of the list, from its head, or -1
    @return whether the grid is shown
    */
    public boolean selectBlockGrid(String mapName, int block, int list, int word)
    {
        if ( indexOfMap(mapName) != current || demo != null ) {
            leaveThePlan();
            return false;
        }
        if ( blockGrid.isSelected(block, list, word) ) {
            return true;
        }
        vertices.unselectAllVertices();
        lines.unselectAll();
        sectors.unselectAll();
        nodes.unselectAll();
        leaves.unselectAll();
        elevation = null;
        segs.unselectAll();
        reach.unselectAll();
        final boolean staysAtTheEyes = !enterThePlan(PLAN_OF_BLOCK_GRID) && mode == GAME_MODE;
        blockGrid.select(block, list, word);
        if ( !staysAtTheEyes ) {
            setMode(FREE_MODE);
        }
        return true;
    }

    /**
    The line segment of the BSP at a pixel while the line segments are shown.
    In the plan view it is the one of the side of the nearest line where the
    pixel is, or the one of the other side when that one is selected, with
    the notes of `pickLineAt`; at the eyes of the player it is the one of the
    wall that is seen at the pixel (`DoomMapWallPicker`), and none over a
    floor, a ceiling or the sky
    @param x from the left of the viewport, in its pixels
    @param y from the top of the viewport, in its pixels
    @return the index of the line segment among the line segments of the map, or -1 for none
    */
    public int pickLineSegmentAt(double x, double y)
    {
        if ( !segs.hasSelection() ) {
            return -1;
        }
        return segs.pick(camera, scene::createSurfaces, x, y, mode == GAME_MODE);
    }

    /**
    The leaf of the BSP of the surface under a pixel while the leaves are
    shown, in the plan view and at the eyes of the player
    (`DoomMapWallPicker`); none over the sky
    @param x from the left of the viewport, in its pixels
    @param y from the top of the viewport, in its pixels
    @return the index of the leaf among the leaves of the map, or -1 for none
    */
    public int pickLeafAt(double x, double y)
    {
        if ( !leaves.hasSelection() ) {
            return -1;
        }
        return leaves.pick(camera, x, y);
    }

    /**
    The sector of the surface under a pixel while the sectors are shown, in
    the plan view and at the eyes of the player (`DoomMapWallPicker`); none
    over the sky
    @param x from the left of the viewport, in its pixels
    @param y from the top of the viewport, in its pixels
    @return the index of the sector among the sectors of the map, or -1 for none
    */
    public int pickSectorAt(double x, double y)
    {
        if ( !sectors.hasSelection() ) {
            return -1;
        }
        return sectors.pick(camera, x, y);
    }

    /**
    The vertex of the map near a pixel of the plan view of the vertices; a
    vertex that only the 3D model has gets a note beside it instead, until the
    next call
    @param x from the left of the viewport, in its pixels
    @param y from the top of the viewport, in its pixels
    @return the index of the vertex among the vertices of the map, or -1 for none
    */
    public int pickVertexAt(double x, double y)
    {
        if ( !vertices.hasSelection() || mode != FREE_MODE ) {
            return -1;
        }
        return vertices.pick(camera, scene::createSurfaces, x, y);
    }

    /**
    The name of the map shown
    */
    public String getMapName()
    {
        return directory.getLump(maps.get(current)).getName();
    }

    /**
    Removes the vertices shown, and goes back to the configuration and the mode
    before them
    */
    public void unselectAllVertices()
    {
        if ( vertices.hasSelection() ) {
            leaveThePlan();
        }
    }

    /**
    Removes the lines shown, and goes back to the configuration and the mode
    before them
    */
    public void unselectAllLines()
    {
        if ( lines.hasLineSelection() ) {
            leaveThePlan();
        }
    }

    /**
    Removes the sides of the lines shown, and goes back to the configuration
    and the mode before them
    */
    public void unselectAllLineSides()
    {
        if ( lines.hasLineSideSelection() ) {
            leaveThePlan();
        }
    }

    /**
    Removes the sectors shown, and goes back to the configuration and the mode
    before them
    */
    public void unselectAllSectors()
    {
        if ( sectors.hasSelection() ) {
            leaveThePlan();
        }
    }

    /**
    Removes the nodes shown, and goes back to the configuration and the mode
    before them
    */
    public void unselectAllNodes()
    {
        if ( nodes.hasSelection() ) {
            leaveThePlan();
        }
    }

    /**
    Removes the leaves shown, and goes back to the configuration and the mode
    before them
    */
    public void unselectAllLeaves()
    {
        if ( leaves.hasSelection() ) {
            leaveThePlan();
        }
    }

    /**
    Removes the line segments shown, and goes back to the configuration and
    the mode before them
    */
    public void unselectAllLineSegments()
    {
        if ( segs.hasSelection() ) {
            leaveThePlan();
        }
    }

    /**
    Removes the REJECT matrix shown, and goes back to the configuration and
    the mode before it
    */
    public void unselectAllSectorReach()
    {
        if ( reach.hasSelection() ) {
            leaveThePlan();
        }
    }

    /**
    Removes the BLOCKMAP shown, and goes back to the configuration and the
    mode before it
    */
    public void unselectAllBlockGrid()
    {
        if ( blockGrid.hasSelection() ) {
            leaveThePlan();
        }
    }

    /**
    Whether vertices, lines, sides, sectors, nodes, leaves, line segments, the
    REJECT matrix or the BLOCKMAP of the map are shown, alone and from above
    */
    private boolean isInThePlan()
    {
        return vertices.hasSelection() || lines.hasSelection() || sectors.hasSelection() || nodes.hasSelection() ||
            leaves.hasSelection() || segs.hasSelection() || reach.hasSelection() || blockGrid.hasSelection();
    }

    /**
    Keeps the configuration and the mode to go back to, and leaves in
    the configuration of the renderer only what the plan view of a kind shows:
    the points for the vertices, the points and the wires for the lines, the
    surfaces for the sides of the lines, and the wires for the sectors (whose
    selected sector has its surfaces anyway), for the nodes, for the leaves,
    for the line segments and for the REJECT matrix (whose two sectors have
    their surfaces anyway). In the plan view of the same kind it leaves the
    configuration as the user has it
    @return whether the plan view of the kind was entered now, from another one
    or from outside the plan view
    */
    private boolean enterThePlan(int plan)
    {
        if ( beforePlan == null ) {
            final RendererConfiguration before = new RendererConfiguration();
            before.clone(quality);
            beforePlan = new DoomMapViewerBeforePlan(before, mode, plan);
        }
        else if ( beforePlan.plan() == plan ) {
            return false;
        }
        else {
            beforePlan = new DoomMapViewerBeforePlan(beforePlan.quality(), beforePlan.mode(), plan);
        }
        quality.setPoints(plan == PLAN_OF_VERTICES || plan == PLAN_OF_LINES);
        quality.setWires(plan == PLAN_OF_LINES || plan == PLAN_OF_SECTORS || plan == PLAN_OF_NODES ||
            plan == PLAN_OF_LEAVES || plan == PLAN_OF_LINE_SEGMENTS || plan == PLAN_OF_SECTOR_REACH ||
            plan == PLAN_OF_BLOCK_GRID);
        quality.setSurfaces(plan == PLAN_OF_LINE_SIDES);
        quality.setBoundingVolume(false);
        quality.setNormals(false);
        quality.setTrianglesNormals(false);
        quality.setSelectionCorners(false);
        return true;
    }

    /**
    Removes the vertices, the lines, their sides, the sectors, the nodes, the
    leaves, the line segments or the REJECT matrix shown, and places the camera of the mode before them
    */
    private void leaveThePlan()
    {
        if ( forgetThePlan() ) {
            setMode(mode);
        }
    }

    /**
    Removes the vertices, the lines, their sides, the sectors, the nodes, the
    leaves, the line segments or the REJECT matrix shown, with the configuration and the mode before them, without placing
    the camera
    @return whether there were any shown
    */
    private boolean forgetThePlan()
    {
        if ( beforePlan == null ) {
            return false;
        }
        vertices.unselectAllVertices();
        lines.unselectAll();
        sectors.unselectAll();
        nodes.unselectAll();
        leaves.unselectAll();
        elevation = null;
        segs.unselectAll();
        reach.unselectAll();
        blockGrid.unselectAll();
        quality.clone(beforePlan.quality());
        mode = beforePlan.mode();
        beforePlan = null;
        return true;
    }

    /**
    The name of the demo that plays, or null
    */
    public String getDemoName()
    {
        return demo == null ? null : demo.name;
    }

    /**
    Whether the maps of the WAD are named ExMy, the maps of the games of episodes
    */
    private boolean hasEpisodes()
    {
        for ( int i = 0; i < maps.size(); i++ ) {
            if ( directory.getLump(maps.get(i)).getName().matches("(?i)E\\dM\\d") ) {
                return true;
            }
        }
        return false;
    }

    /**
    The index of a map among the maps of the WAD, or -1
    */
    private int indexOfMap(String mapName)
    {
        for ( int i = 0; i < maps.size(); i++ ) {
            if ( directory.getLump(maps.get(i)).getName().equalsIgnoreCase(mapName) ) {
                return i;
            }
        }
        return -1;
    }

    /**
    The sky texture of the Doom engine for a map: SKYx for the episode x of
    ExMy, and for MAPxx SKY1 up to MAP11, SKY2 up to MAP20 and SKY3 after it;
    SKY1 for other names
    */
    public static String skyTextureOf(String mapName)
    {
        final String name = mapName.toUpperCase(Locale.ROOT);
        if ( name.length() == 4 && name.charAt(0) == 'E' && name.charAt(2) == 'M' &&
             name.charAt(1) >= '1' && name.charAt(1) <= '9' ) {
            return "SKY" + name.substring(1, 2);
        }
        if ( name.length() == 5 && name.startsWith("MAP") ) {
            final int number = (name.charAt(3) - '0') * 10 + (name.charAt(4) - '0');
            return number <= 11 ? "SKY1" : (number <= 20 ? "SKY2" : "SKY3");
        }
        return "SKY1";
    }

    /**
    Goes to a mode of the camera (`GAME_MODE`, `FREE_MODE`), as Tab does: the
    eyes of the player, where it is, or the camera over the whole map
    */
    public void setMode(int inMode)
    {
        mode = inMode;
        if ( mode == GAME_MODE ) {
            lookAsThePlayer();
        }
        else {
            lookAtTheWholeMap();
        }
    }

    /**
    True in `GAME_MODE`, where the camera moves with the time, while a demo
    plays, and when the images that are seen change with the time
    */
    public boolean isAnimated()
    {
        return isWalking() || hasScrollingImages() || hasAnimatedImages();
    }

    /**
    Whether a frame drawn at a time, in seconds, is not as the last one: always
    when the player walks, and else at the tics that change the images
    */
    public boolean isFrameDue(double currentTime)
    {
        if ( isWalking() ) {
            return true;
        }
        final int tic = ticOf(currentTime);
        if ( hasScrollingImages() ) {
            return tic != animationTic;
        }
        final int ticsPerFrame = DoomPictureAnimationRange.TICS_PER_FRAME;
        return hasAnimatedImages() && tic / ticsPerFrame != animationTic / ticsPerFrame;
    }

    private static int ticOf(double currentTime)
    {
        return (int)Math.floor(currentTime * DoomPlayerMotion.TICS_PER_SECOND);
    }

    private boolean isWalking()
    {
        return mode == GAME_MODE || demo != null;
    }

    /**
    Whether the images of the surfaces of the map are seen
    */
    private boolean showsImages()
    {
        return quality.isSurfacesSet() && quality.isTextureSet();
    }

    /**
    The parts of the wall in the HUD, of the selected side or of the side of
    the selected line segment, or null
    */
    private ArrayList<DoomLineSideElevationPart> partsOfTheHud()
    {
        if ( elevation != null ) {
            return elevation.getParts();
        }
        final DoomBspLineSegmentElevation lineSegment = segs.getElevation();
        return lineSegment == null ? null : lineSegment.getSide().getParts();
    }

    /**
    Whether a wall that scrolls is seen, in the map, in its selected sector or
    in the HUD
    */
    private boolean hasScrollingImages()
    {
        if ( showsImages() && scene.getRenderer().hasScrollingWalls() ) {
            return true;
        }
        if ( sectors.hasScrollingSurfaces() || nodes.hasScrollingSurfaces() || leaves.hasScrollingSurfaces() ||
            segs.hasScrollingSurfaces() || reach.hasScrollingSurfaces() ) {
            return true;
        }
        final ArrayList<DoomLineSideElevationPart> parts = partsOfTheHud();
        for ( int i = 0; parts != null && i < parts.size(); i++ ) {
            if ( parts.get(i).isScrolling() ) {
                return true;
            }
        }
        return false;
    }

    /**
    Whether an image made of several frames is seen, in the map, in its
    selected sector or in the HUD
    */
    private boolean hasAnimatedImages()
    {
        final DoomMapMedia media = scene.getMedia();
        if ( (showsImages() && media.getAnimations().size() > 0) || sectors.hasAnimatedImages() ||
            nodes.hasAnimatedImages() || leaves.hasAnimatedImages() || segs.hasAnimatedImages() ||
            reach.hasAnimatedImages() ) {
            return true;
        }
        final ArrayList<DoomLineSideElevationPart> parts = partsOfTheHud();
        for ( int i = 0; parts != null && i < parts.size(); i++ ) {
            if ( media.findAnimation(parts.get(i).getImage(), false) != null ) {
                return true;
            }
        }
        final DoomSector sector = sectors.getSelectedSector();
        return sector != null && (media.findAnimation(sector.getFloorFlat(), true) != null ||
            media.findAnimation(sector.getCeilingFlat(), true) != null);
    }

    /**
    Reads a map and its images and builds its scene; the scene of the previous map
    leaves the GPU, so a context must be current once a map was drawn
    */
    private void show(GL4 gl, int index) throws IOException
    {
        final String name = directory.getLump(maps.get(index)).getName();
        final DoomSkyBackground sky = new DoomSkyBackground(skyFlat,
            skyTexture.isEmpty() ? skyTextureOf(name) : skyTexture);
        final DoomMap map = DoomMapPersistence.importMap(wad, directory, maps.get(index), sky);
        DoomMapScene next = new DoomMapScene(map,
            DoomMapPersistence.importMapThings(wad, directory, maps.get(index)),
            DoomMapMediaPersistence.importMedia(wad, directory, map), camera);
        if ( drawn ) {
            scene.dispose(gl);
            drawn = false;
        }
        scene = next;
        current = index;
        forgetThePlan();
        things.setMap(next.getMap(), next.getThings());
        vertices.setMap(next.getMap());
        lines.setMap(next.getMap());
        sectors.setMap(next.getMap(), next.getMedia(), next.getRenderer().getImages());
        nodes.setMap(next.getMap(), next.getMedia(), next.getRenderer().getImages());
        leaves.setMap(next.getMap(), next.getMedia(), next.getRenderer().getImages());
        segs.setMap(next.getMap(), next.getMedia(), next.getRenderer().getImages());
        reach.setMap(next.getMap(), next.getMedia(), next.getRenderer().getImages());
        blockGrid.setMap(next.getMap());
        startThePlayer();
        if ( mode == GAME_MODE ) {
            lookAsThePlayer();
        }
        else {
            lookAtTheWholeMap();
        }
    }

    /**
    Puts the player that walks on the map of the scene at its start
    */
    private void startThePlayer()
    {
        gameController = null;
        walker = new DoomSceneWalker(scene.getMap(), scene.getThings());
    }

    /**
    Puts the camera south of the map and over it, looking at its center, or
    in the plan view of the selected elements
    */
    private void lookAtTheWholeMap()
    {
        gameController = null;
        final Vector3Dd minimum = scene.getRenderer().getMinimum();
        final Vector3Dd maximum = scene.getRenderer().getMaximum();
        if ( isInThePlan() ) {
            if ( lines.hasSelection() ) {
                lines.lookFromAbove(camera, minimum, maximum);
            }
            else if ( sectors.hasSelection() ) {
                sectors.lookFromAbove(camera, minimum, maximum);
            }
            else if ( nodes.hasSelection() ) {
                nodes.lookFromAbove(camera, minimum, maximum);
            }
            else if ( leaves.hasSelection() ) {
                leaves.lookFromAbove(camera, minimum, maximum);
            }
            else if ( segs.hasSelection() ) {
                segs.lookFromAbove(camera, minimum, maximum);
            }
            else if ( reach.hasSelection() ) {
                reach.lookFromAbove(camera, minimum, maximum);
            }
            else if ( blockGrid.hasSelection() ) {
                blockGrid.lookFromAbove(camera, minimum, maximum);
            }
            else {
                vertices.lookFromAbove(camera, minimum, maximum);
            }
            planFramed = true;
            return;
        }
        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        final Vector3Dd center = minimum.add(maximum).multiply(0.5);
        final Vector3Dd size = maximum.subtract(minimum);
        final double extent = size.x() > size.y() ? size.x() : size.y();
        camera.setUpDirect(new Vector3Dd(0, 0, 1));
        camera.setPosition(center.add(new Vector3Dd(0, -0.6 * extent, 0.8 * extent)));
        camera.setFocusedPositionMaintainingOrthogonality(center);
        camera.setFov(60.0);
        camera.setNearPlaneDistance(4.0);
        camera.setFarPlaneDistance(4.0 * extent + 1000.0);
        if ( demo != null ) {
            demo.player.setCamera(demo.eyes);
        }
    }

    /**
    Puts the camera at the eyes of the player of the map, where it is (at the start
    of the first player when the map was just shown)
    */
    private void lookAsThePlayer()
    {
        final Vector3Dd minimum = scene.getRenderer().getMinimum();
        final Vector3Dd maximum = scene.getRenderer().getMaximum();
        final Vector3Dd size = maximum.subtract(minimum);
        final double extent = size.x() > size.y() ? size.x() : size.y();
        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.setFov(GAME_FIELD_OF_VIEW);
        camera.setNearPlaneDistance(1.0);
        camera.setFarPlaneDistance(2.0 * extent + 1000.0);
        if ( demo != null ) {
            demo.player.setCamera(camera);
            gameController = demo.player;
        }
        else {
            gameController = new CameraControllerWalker(camera, walker);
        }
    }

    /**
    The controller of the events of the mode
    */
    private CameraController activeController()
    {
        if ( gameController != null ) {
            return gameController;
        }
        return controller;
    }

    /**
    Runs the tics of the player and of the animations that are due at a time,
    in seconds
    */
    public void tick(double currentTime)
    {
        animationTic = ticOf(currentTime);
        if ( demo != null ) {
            if ( !demo.paused ) {
                demo.player.tick(currentTime);
            }
        }
        else if ( gameController != null ) {
            gameController.tick(currentTime);
        }
    }

    /**
    Whether the events of the keys and the mouse are ignored: at the eyes of
    the player of a demo
    */
    private boolean isWatchingTheDemo()
    {
        return demo != null && mode == GAME_MODE;
    }

    //= Lifecycle, with the OpenGL context of the host current ==============

    public void display(GL4 gl)
    {
        gl.glEnable(GL4.GL_DEPTH_TEST);
        scene.getRenderer().setAnimationTic(animationTic);
        final boolean free = mode == FREE_MODE;
        if ( isInThePlan() ) {
            gl.glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            gl.glClear(GL4.GL_COLOR_BUFFER_BIT | GL4.GL_DEPTH_BUFFER_BIT);
            if ( sectors.drawsTheMap() ) {
                sectors.draw(gl, camera, quality, animationTic);
            }
            else if ( nodes.drawsTheMap() ) {
                nodes.drawMap(gl, camera, quality, animationTic);
            }
            else if ( leaves.drawsTheMap() ) {
                leaves.drawMap(gl, camera, quality, animationTic);
            }
            else if ( segs.drawsTheMap() ) {
                segs.drawMap(gl, camera, quality, animationTic);
            }
            else if ( reach.drawsTheMap() ) {
                reach.drawMap(gl, camera, quality, animationTic);
            }
            else {
                scene.drawWithoutSky(gl, camera, quality);
            }
            vertices.draw(gl, camera, free);
            lines.draw(gl, camera, free);
            nodes.draw(gl, camera);
            leaves.draw(gl, camera);
            segs.draw(gl, camera, free);
            reach.draw(gl, camera);
            reach.drawHud(gl, (int)camera.getViewportXSize(), (int)camera.getViewportYSize());
            blockGrid.draw(gl, camera);
            blockGrid.drawHud(gl, (int)camera.getViewportXSize(), (int)camera.getViewportYSize());
            segs.drawHud(gl, scene.getRenderer().getImages(), animationTic, (int)camera.getViewportXSize(),
                (int)camera.getViewportYSize());
            if ( elevation != null ) {
                elevationRenderer.draw(gl, elevation, scene.getRenderer().getImages(), animationTic,
                    (int)camera.getViewportXSize(), (int)camera.getViewportYSize());
            }
            final DoomSector sector = sectors.getSelectedSector();
            if ( sector != null ) {
                flatsRenderer.draw(gl, sector, scene.getMap().getSkyBackground(), scene.getMedia(),
                    scene.getRenderer().getImages(), animationTic, (int)camera.getViewportXSize(),
                    (int)camera.getViewportYSize());
            }
        }
        else {
            gl.glClearColor(0.45f, 0.6f, 0.85f, 1.0f);
            gl.glClear(GL4.GL_COLOR_BUFFER_BIT | GL4.GL_DEPTH_BUFFER_BIT);
            scene.draw(gl, camera, quality);
            things.draw(gl, camera, free ? walker.getMotion() : null, free);
        }
        drawn = true;
    }

    public void reshape(GL4 gl, int width, int height)
    {
        gl.glViewport(0, 0, width, height);
        final boolean resized = camera.getViewportXSize() != width || camera.getViewportYSize() != height;
        camera.updateViewportResize(width, height);
        if ( resized && planFramed && isInThePlan() && mode == FREE_MODE ) {
            lookAtTheWholeMap();
        }
    }

    public void dispose(GL4 gl)
    {
        if ( drawn ) {
            scene.dispose(gl);
            things.dispose(gl);
            vertices.dispose(gl);
            lines.dispose(gl);
            sectors.dispose(gl);
            nodes.dispose(gl);
            leaves.dispose(gl);
            segs.dispose(gl);
            reach.dispose(gl);
            blockGrid.dispose(gl);
            elevationRenderer.disposeGlResources(gl);
            flatsRenderer.disposeGlResources(gl);
            drawn = false;
        }
    }

    //= Events ==============================================================

    /**
    PRE: the OpenGL context of the host is current, as the scene of the
    previous map leaves the GPU when the map changes
    */
    public void keyPressed(GL4 gl, KeyEvent keyEvent) throws IOException
    {
        if ( qualityController.processKeyPressedEvent(keyEvent) ) {
            return;
        }
        if ( demo != null ) {
            keyPressedInTheDemo(keyEvent);
            return;
        }
        switch ( keyEvent.getKeycode() ) {
          case KeyEvent.KEY_PAGEDOWN:
            show(gl, (current + 1) % maps.size());
            break;
          case KeyEvent.KEY_PAGEUP:
            show(gl, (current + maps.size() - 1) % maps.size());
            break;
          case KeyEvent.KEY_2:
            // Shift-2: the next map, none after the last one
            if ( (keyEvent.getModifierMask() & KeyEvent.MASK_SHIFT) == 0 ) {
                activeController().processKeyPressedEvent(keyEvent);
            }
            else if ( current + 1 < maps.size() ) {
                show(gl, current + 1);
            }
            break;
          case KeyEvent.KEY_1:
            // Shift-1: the previous map, none before the first one
            if ( (keyEvent.getModifierMask() & KeyEvent.MASK_SHIFT) == 0 ) {
                activeController().processKeyPressedEvent(keyEvent);
            }
            else if ( current > 0 ) {
                show(gl, current - 1);
            }
            break;
          case KeyEvent.KEY_HOME:
            if ( mode == GAME_MODE ) {
                startThePlayer();
                lookAsThePlayer();
            }
            else {
                lookAtTheWholeMap();
            }
            break;
          case KeyEvent.KEY_TAB:
            setMode(mode == GAME_MODE ? FREE_MODE : GAME_MODE);
            break;
          default:
            noteTheMove(activeController().processKeyPressedEvent(keyEvent));
            break;
        }
    }

    /**
    The plan view is not the framed one after its camera moves
    */
    private void noteTheMove(boolean moved)
    {
        if ( moved ) {
            planFramed = false;
        }
    }

    /**
    The keys while a demo plays: Tab changes the mode, and in the free mode the
    camera flies and Home puts it over the map again; the maps do not change
    */
    private void keyPressedInTheDemo(KeyEvent keyEvent)
    {
        switch ( keyEvent.getKeycode() ) {
          case KeyEvent.KEY_TAB:
            setMode(mode == GAME_MODE ? FREE_MODE : GAME_MODE);
            break;
          case KeyEvent.KEY_PAGEDOWN:
          case KeyEvent.KEY_PAGEUP:
            break;
          case KeyEvent.KEY_HOME:
            if ( mode == FREE_MODE ) {
                lookAtTheWholeMap();
            }
            break;
          default:
            if ( mode == FREE_MODE ) {
                activeController().processKeyPressedEvent(keyEvent);
            }
            break;
        }
    }

    public void keyReleased(KeyEvent keyEvent)
    {
        if ( isWatchingTheDemo() ) {
            return;
        }
        activeController().processKeyReleasedEvent(keyEvent);
    }

    public void mousePressed(MouseEvent mouseEvent)
    {
        if ( isWatchingTheDemo() ) {
            return;
        }
        activeController().processMousePressedEvent(mouseEvent);
    }

    public void mouseReleased(MouseEvent mouseEvent)
    {
        if ( isWatchingTheDemo() ) {
            return;
        }
        activeController().processMouseReleasedEvent(mouseEvent);
    }

    public void mouseClicked(MouseEvent mouseEvent)
    {
        if ( isWatchingTheDemo() ) {
            return;
        }
        activeController().processMouseClickedEvent(mouseEvent);
    }

    public void mouseMoved(MouseEvent mouseEvent)
    {
        if ( isWatchingTheDemo() ) {
            return;
        }
        activeController().processMouseMovedEvent(mouseEvent);
    }

    public void mouseDragged(MouseEvent mouseEvent)
    {
        if ( isWatchingTheDemo() ) {
            return;
        }
        noteTheMove(activeController().processMouseDraggedEvent(mouseEvent));
    }

    public void mouseWheelMoved(MouseEvent mouseEvent)
    {
        if ( isWatchingTheDemo() ) {
            return;
        }
        noteTheMove(activeController().processMouseWheelEvent(mouseEvent));
    }
}
