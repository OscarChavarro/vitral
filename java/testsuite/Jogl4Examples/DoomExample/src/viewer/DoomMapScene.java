package viewer;

import java.util.ArrayList;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.environment.background.CubemapBackground;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.geometry.doom.DoomMapThing;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfaces;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.media.doom.DoomSkyFaces;
import vsdk.toolkit.render.jogl.Jogl4CubemapBackgroundRenderer;
import vsdk.toolkit.render.jogl.doom.Jogl4DoomRenderer;

/**
A map that the viewer shows: the map and its things, its state, which does
not change (the doors stay closed and the lifts up: there is no game), and
what is drawn of it, as a chain of renderers: its sky, a `CubemapBackground`
made from the sky texture (`DoomSkyFaces`), and then its surfaces with their
images (`Jogl4DoomRenderer`, a chain of the walls, the floors and the
ceilings, none of them movable nor outlined).
*/
public class DoomMapScene
{
    /// The size of each face of the sky, in texels: a quarter of a turn of the sky texture
    public static final int SKY_FACE_SIZE = 256;

    private final DoomMap map;
    private final ArrayList<DoomMapThing> things;
    private final DoomMapMedia media;
    private final DoomMapDynamicState state;
    private final Jogl4DoomRenderer renderer;
    private final DoomSkyFaces skyFaces;
    private final CubemapBackground background;
    private final Jogl4CubemapBackgroundRenderer backgroundRenderer;

    /**
    A list of flags, all of them false
    */
    private static ArrayList<Boolean> noneOf(long count)
    {
        ArrayList<Boolean> flags = new ArrayList<Boolean>();
        for ( long i = 0; i < count; i++ ) {
            flags.add(false);
        }
        return flags;
    }

    /**
    @param media the images of the map, taken by the scene
    @param camera the camera of the background
    */
    public DoomMapScene(DoomMap inMap, ArrayList<DoomMapThing> inThings, DoomMapMedia inMedia, Camera camera)
    {
        map = inMap;
        things = inThings;
        media = inMedia;
        state = new DoomMapDynamicState(map);
        renderer = new Jogl4DoomRenderer(map, inMedia, state, noneOf(inMap.getSectors().size()),
            noneOf(inMap.getLines().size()), null);
        skyFaces = new DoomSkyFaces(inMedia.getSky(), inMedia.getPalette(), SKY_FACE_SIZE);
        background = new CubemapBackground(camera, skyFaces.getFace(DoomSkyFaces.FRONT),
            skyFaces.getFace(DoomSkyFaces.RIGHT), skyFaces.getFace(DoomSkyFaces.BACK),
            skyFaces.getFace(DoomSkyFaces.LEFT), skyFaces.getFace(DoomSkyFaces.DOWN),
            skyFaces.getFace(DoomSkyFaces.UP));
        backgroundRenderer = new Jogl4CubemapBackgroundRenderer(background, renderer);
    }

    public DoomMap getMap()
    {
        return map;
    }

    public ArrayList<DoomMapThing> getThings()
    {
        return things;
    }

    public DoomMapMedia getMedia()
    {
        return media;
    }

    public Jogl4DoomRenderer getRenderer()
    {
        return renderer;
    }

    /**
    The surfaces that the renderer draws, made again each time
    */
    public DoomMapSurfaces createSurfaces()
    {
        return new DoomMapSurfaces(map, media);
    }

    /**
    Draws the sky and then the map. PRE: an OpenGL 4 context is current.
    The sky is the first link of the chain of renderers, and the map the next one
    */
    public void draw(GL4 gl, Camera camera, RendererConfiguration quality)
    {
        backgroundRenderer.draw(gl, camera, quality);
    }

    /**
    Draws the map alone, over what is behind it. PRE: an OpenGL 4 context is current.
    */
    public void drawWithoutSky(GL4 gl, Camera camera, RendererConfiguration quality)
    {
        renderer.draw(gl, camera, quality);
    }

    /**
    Releases the GPU copies of what was drawn. PRE: the OpenGL context that drew it is current.
    */
    public void dispose(GL4 gl)
    {
        backgroundRenderer.release(gl);
        Jogl4DoomRenderer.dispose(gl);
    }
}
