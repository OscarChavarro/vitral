package viewer;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Locale;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.scene.WalkCommand;
import vsdk.toolkit.gui.CameraController;
import vsdk.toolkit.gui.CameraControllerAquynza;
import vsdk.toolkit.gui.CameraControllerWalker;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;
import vsdk.toolkit.gui.RendererConfigurationController;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.doom.DoomMapPersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.image.doom.DoomMapMediaPersistence;
import vsdk.toolkit.physics.doom.DoomDemo;
import vsdk.toolkit.physics.doom.DoomDemoPlayback;
import vsdk.toolkit.physics.doom.DoomSceneWalker;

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
(`DoomMapThingViewer`), which flies with the keys and the mouse of
`CameraControllerAquynza` (Home puts it over the map again), and back to the
player where it was. The function keys change the configuration of the
renderer (`RendererConfigurationController`: F2 wires, F3 surfaces, F7 the
shading, F8 or T the textures, ...). Page Down and Page Up show the next and
the previous map, going round; Shift-2 and Shift-1 show the next and the
previous map, and do nothing at the last and at the first map. The host
calls `tick` with the time while `isAnimated` is true. Escape is left to the
host.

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

`selectThings` shows things of the map in its scene (`DoomMapThingViewer`):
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
    What the viewer goes back to when neither its vertices nor its lines are
    selected any more
    */
    private record DoomMapViewerBeforePlan(RendererConfiguration quality, int mode)
    {
    }

    /// The modes of the camera
    public static final int FREE_MODE = 0;
    public static final int GAME_MODE = 1;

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
    private final DoomMapThingViewer things;
    private final DoomMapVertexViewer vertices;
    private final DoomMapLineViewer lines;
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
        things = new DoomMapThingViewer();
        vertices = new DoomMapVertexViewer();
        lines = new DoomMapLineViewer();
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
    @return whether the WAD has a map with that name
    @throws IOException when the map cannot be read
    */
    public boolean showMapNamed(GL4 gl, String mapName) throws IOException
    {
        final int index = indexOfMap(mapName);
        if ( index < 0 ) {
            return false;
        }
        if ( index != current && demo == null ) {
            show(gl, index);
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
            unselectAllVertices();
            return false;
        }
        if ( vertices.isSelected(vertex) ) {
            return true;
        }
        lines.unselectAllLines();
        enterThePlan(false);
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
            unselectAllLines();
            return false;
        }
        if ( lines.isSelected(line) ) {
            return true;
        }
        vertices.unselectAllVertices();
        enterThePlan(true);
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
        if ( !lines.hasSelection() || mode != FREE_MODE ) {
            return -1;
        }
        return lines.pick(camera, scene::createSurfaces, x, y);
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
        if ( lines.hasSelection() ) {
            leaveThePlan();
        }
    }

    /**
    Whether vertices or lines of the map are shown, alone and from above
    */
    private boolean isInThePlan()
    {
        return vertices.hasSelection() || lines.hasSelection();
    }

    /**
    Keeps the configuration and the mode to go back to, and turns off
    everything of the configuration of the renderer but the points, and the
    wires when they are asked for
    */
    private void enterThePlan(boolean withWires)
    {
        if ( beforePlan == null ) {
            final RendererConfiguration before = new RendererConfiguration();
            before.clone(quality);
            beforePlan = new DoomMapViewerBeforePlan(before, mode);
        }
        quality.setPoints(true);
        quality.setWires(withWires);
        quality.setSurfaces(false);
        quality.setBoundingVolume(false);
        quality.setNormals(false);
        quality.setTrianglesNormals(false);
        quality.setSelectionCorners(false);
    }

    /**
    Removes the vertices or the lines shown, and places the camera of the mode
    before them
    */
    private void leaveThePlan()
    {
        if ( forgetThePlan() ) {
            setMode(mode);
        }
    }

    /**
    Removes the vertices or the lines shown, with the configuration and the
    mode before them, without placing the camera
    @return whether there were any shown
    */
    private boolean forgetThePlan()
    {
        if ( beforePlan == null ) {
            return false;
        }
        vertices.unselectAllVertices();
        lines.unselectAllLines();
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
    True in `GAME_MODE`, where the camera moves with the time, and while a demo plays
    */
    public boolean isAnimated()
    {
        return mode == GAME_MODE || demo != null;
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
    in the plan view of the selected vertices or lines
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
    Runs the tics of the player that are due at a time, in seconds
    */
    public void tick(double currentTime)
    {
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
        final boolean free = mode == FREE_MODE;
        if ( isInThePlan() ) {
            gl.glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            gl.glClear(GL4.GL_COLOR_BUFFER_BIT | GL4.GL_DEPTH_BUFFER_BIT);
            scene.drawWithoutSky(gl, camera, quality);
            vertices.draw(gl, camera, free);
            lines.draw(gl, camera, free);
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
        switch ( keyEvent.keycode ) {
          case KeyEvent.KEY_PAGEDOWN:
            show(gl, (current + 1) % maps.size());
            break;
          case KeyEvent.KEY_PAGEUP:
            show(gl, (current + maps.size() - 1) % maps.size());
            break;
          case KeyEvent.KEY_2:
            // Shift-2: the next map, none after the last one
            if ( (keyEvent.modifierMask & KeyEvent.MASK_SHIFT) == 0 ) {
                activeController().processKeyPressedEvent(keyEvent);
            }
            else if ( current + 1 < maps.size() ) {
                show(gl, current + 1);
            }
            break;
          case KeyEvent.KEY_1:
            // Shift-1: the previous map, none before the first one
            if ( (keyEvent.modifierMask & KeyEvent.MASK_SHIFT) == 0 ) {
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
        switch ( keyEvent.keycode ) {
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
