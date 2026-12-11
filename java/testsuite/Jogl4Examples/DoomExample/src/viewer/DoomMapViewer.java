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
(`PlayerArrow`), which flies with the keys and the mouse of
`CameraControllerAquynza` (Home puts it over the map again), and back to the
player where it was. The function keys change the configuration of the
renderer (`RendererConfigurationController`: F2 wires, F3 surfaces, F7 the
shading, F8 or T the textures, ...). Page Down and Page Up show the next and
the previous map, going round; Shift-2 and Shift-1 show the next and the
previous map, and do nothing at the last and at the first map. The host
calls `tick` with the time while `isAnimated` is true. Escape is left to the
host.
*/
public class DoomMapViewer
{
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
    /// Where the player is, in the free mode
    private final PlayerArrow arrow;
    /// True once the scene went to the GPU
    private boolean drawn;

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
        arrow = new PlayerArrow();
        drawn = false;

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
    The name of the WAD, the map, its number and its size, for the title of the window
    */
    public String getTitle()
    {
        return "DoomExample - " + wadName + " - " +
            directory.getLump(maps.get(current)).getName() + " (" +
            String.valueOf((long)(current + 1)) + " of " +
            String.valueOf((long)maps.size()) + "), " +
            String.valueOf((long)scene.getRenderer().getTriangleCount()) +
            " triangles";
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
    True in `GAME_MODE`, where the camera moves with the time
    */
    public boolean isAnimated()
    {
        return mode == GAME_MODE;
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
    Puts the camera south of the map and over it, looking at its center
    */
    private void lookAtTheWholeMap()
    {
        gameController = null;
        final Vector3Dd minimum = scene.getRenderer().getMinimum();
        final Vector3Dd maximum = scene.getRenderer().getMaximum();
        final Vector3Dd center = minimum.add(maximum).multiply(0.5);
        final Vector3Dd size = maximum.subtract(minimum);
        final double extent = size.x() > size.y() ? size.x() : size.y();
        camera.setUpDirect(new Vector3Dd(0, 0, 1));
        camera.setPosition(center.add(new Vector3Dd(0, -0.6 * extent, 0.8 * extent)));
        camera.setFocusedPositionMaintainingOrthogonality(center);
        camera.setFov(60.0);
        camera.setNearPlaneDistance(4.0);
        camera.setFarPlaneDistance(4.0 * extent + 1000.0);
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
        camera.setFov(GAME_FIELD_OF_VIEW);
        camera.setNearPlaneDistance(1.0);
        camera.setFarPlaneDistance(2.0 * extent + 1000.0);
        gameController = new CameraControllerWalker(camera, walker);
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
        if ( gameController != null ) {
            gameController.tick(currentTime);
        }
    }

    //= Lifecycle, with the OpenGL context of the host current ==============

    public void display(GL4 gl)
    {
        gl.glEnable(GL4.GL_DEPTH_TEST);
        gl.glClearColor(0.45f, 0.6f, 0.85f, 1.0f);
        gl.glClear(GL4.GL_COLOR_BUFFER_BIT | GL4.GL_DEPTH_BUFFER_BIT);
        scene.draw(gl, camera, quality);
        if ( mode == FREE_MODE ) {
            arrow.draw(gl, camera, walker.getMotion());
        }
        drawn = true;
    }

    public void reshape(GL4 gl, int width, int height)
    {
        gl.glViewport(0, 0, width, height);
        camera.updateViewportResize(width, height);
    }

    public void dispose(GL4 gl)
    {
        if ( drawn ) {
            scene.dispose(gl);
            arrow.dispose(gl);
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
            activeController().processKeyPressedEvent(keyEvent);
            break;
        }
    }

    public void keyReleased(KeyEvent keyEvent)
    {
        activeController().processKeyReleasedEvent(keyEvent);
    }

    public void mousePressed(MouseEvent mouseEvent)
    {
        activeController().processMousePressedEvent(mouseEvent);
    }

    public void mouseReleased(MouseEvent mouseEvent)
    {
        activeController().processMouseReleasedEvent(mouseEvent);
    }

    public void mouseClicked(MouseEvent mouseEvent)
    {
        activeController().processMouseClickedEvent(mouseEvent);
    }

    public void mouseMoved(MouseEvent mouseEvent)
    {
        activeController().processMouseMovedEvent(mouseEvent);
    }

    public void mouseDragged(MouseEvent mouseEvent)
    {
        activeController().processMouseDraggedEvent(mouseEvent);
    }

    public void mouseWheelMoved(MouseEvent mouseEvent)
    {
        activeController().processMouseWheelEvent(mouseEvent);
    }
}
