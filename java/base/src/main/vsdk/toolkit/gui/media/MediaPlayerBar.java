package vsdk.toolkit.gui.media;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerConstructions;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.media.sound.PcmSoundPlayer;

/**
The control bar of a media player, made in 3D: a small SimpleScene with a base plate and, from left to right, the
button that plays and pauses, a timeline (a track, the part of it already played and a knob at the position) and
the button that stops, each one a PolyhedralBoundedSolid made with the Euler operators of VITRAL (`mvfs`, `smev`,
`smef`, [MANT1988] 12.2) and a translational sweep of its face ([MANT1988] 12.3.1). The scene lies on the plane
z = 0, the bar along +X. The button that plays shows a triangle while the player does not play, and two bars, the
button that pauses, while it plays.

It is seen from its front with an orthogonal camera a little over it (VIEW_ELEVATION), so that the fronts of its
blocks show that it is made in 3D; the view does not turn. It is drawn over the surface, without a background of
its own, in a view at the bottom of the surface, with its texts at its right (`MediaPlayerBarPainter`).

The parts under the pointer are found with the ray of the pointer against the bodies of the scene that are shown
(`SimpleBody.doIntersectionFirstHit`), the nearest one winning; out of the bodies there is no part, so that the
pointer there belongs to what the surface shows under the bar. While the knob or the track is dragged, the position
follows the point where the ray of the pointer meets the plane of the top of the track (`InfinitePlane`), also out
of the track. The pressed button sinks, the part under the pointer is lighter, and the triangle is amber while the
player is paused.

This class is the model of the bar: it shows the state of a player, but plays nothing. `MediaPlayerBarController`
joins it with a `PcmSoundPlayer` and with the mouse events of the toolkit. The backends that draw it are the
`MediaPlayerBarRenderer`s of each adapter (`WebGLMediaPlayerBarRenderer`...), with the texts of
`MediaPlayerBarPainter`.
*/
public class MediaPlayerBar
{
    public static final int STOPPED = PcmSoundPlayer.STOPPED;
    public static final int PLAYING = PcmSoundPlayer.PLAYING;
    public static final int PAUSED = PcmSoundPlayer.PAUSED;

    public static final int NONE = 0;
    /// The button that plays, or pauses while the player plays
    public static final int PLAY_PAUSE = 1;
    public static final int STOP = 2;
    public static final int TRACK = 3;
    public static final int KNOB = 4;
    public static final int BASE = 5;

    /// The angle of the view over the bar, in radians, seen from its front
    public static final double VIEW_ELEVATION = Math.toRadians(70.0);

    /// The view of the scene: its height in the surface, at most a part of the height of the surface, and the
    /// space at its right for the texts, centered with them at the bottom of the surface
    public static final int PANEL_HEIGHT = 96;
    public static final double PANEL_HEIGHT_PART = 0.2;
    public static final int TEXT_SPACE = 280;
    public static final int MARGIN = 12;
    /// The part of the view of the scene that the scene takes
    public static final double FILL = 0.95;

    /// The scene, in its units: the plate, the buttons, the track and the knob, from left to right
    public static final double PLATE_LENGTH = 18.7;
    public static final double PLATE_DEPTH = 2.4;
    public static final double PLATE_THICKNESS = 0.4;
    public static final double BUTTON_HEIGHT = 0.5;
    public static final double PRESSED_DEPTH = 0.3;
    public static final double PLAY_PAUSE_CENTER = 1.5;
    /// Half the width of the part of the plate that a button takes, around its middle
    public static final double BUTTON_HALF_WIDTH = 0.8;
    public static final double TRACK_START = 3.5;
    public static final double TRACK_END = 15.5;
    public static final double TRACK_WIDTH = 0.5;
    public static final double TRACK_HEIGHT = 0.2;
    public static final double PLAYED_HEIGHT = 0.25;
    public static final double KNOB_RADIUS = 0.45;
    public static final double KNOB_HEIGHT = 0.6;
    public static final double STOP_CENTER = 17.2;
    private static final int KNOB_SIDES = 12;
    private static final double CAMERA_DISTANCE = 50.0;

    /// OWN: part of this object; released with it.
    private final SimpleScene scene;
    /// BORROW: camera in the `cameras` list of `scene`; released with the scene.
    private final Camera cameraRef;
    /// BORROW: light in the `lights` list of `scene`; released with the scene.
    private final PointLight lightRef;
    private final RendererConfiguration quality;
    /// ARENA: bodies in the `simpleBodies` list of `scene`; released with the scene.
    private final ArrayList<SimpleBody> bodies;
    private final ArrayList<Integer> parts;
    /// ARENA: body in the `simpleBodies` list of `scene`; released with the scene.
    private final SimpleBody playBodyRef;
    /// ARENA: bodies in the `simpleBodies` list of `scene`; released with the scene.
    private final ArrayList<SimpleBody> pauseBodies;
    /// ARENA: body in the `simpleBodies` list of `scene`; released with the scene.
    private final SimpleBody playedBodyRef;
    /// ARENA: body in the `simpleBodies` list of `scene`; released with the scene.
    private final SimpleBody knobBodyRef;

    private String title;
    private double duration;
    private double position;
    private int state;
    private int hoveredPart;
    private int pressedPart;
    private boolean scrubbing;

    private int surfaceWidth;
    private int surfaceHeight;
    private int panelX;
    private int panelY;
    private int panelWidth;
    private int panelHeight;

    public MediaPlayerBar()
    {
        scene = new SimpleScene();
        cameraRef = new Camera();
        cameraRef.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        scene.addCamera(cameraRef);
        scene.setActiveCameraIndex(0);
        lightRef = new PointLight(new Vector3Dd(), new ColorRgb(1.0, 1.0, 1.0));
        scene.addLight(lightRef);
        quality = new RendererConfiguration();
        quality.setShadingType(RendererConfiguration.SHADING_TYPE_FLAT);
        quality.setSurfaces(true);
        quality.setWires(false);
        quality.setTexture(false);
        bodies = new ArrayList<SimpleBody>();
        parts = new ArrayList<Integer>();

        addBody(box(0.0, -PLATE_DEPTH / 2.0, -PLATE_THICKNESS, PLATE_LENGTH, PLATE_DEPTH, PLATE_THICKNESS), BASE);
        ArrayList<Vector3Dd> triangle = new ArrayList<Vector3Dd>();
        triangle.add(new Vector3Dd(PLAY_PAUSE_CENTER - 0.7, -0.8, 0.0));
        triangle.add(new Vector3Dd(PLAY_PAUSE_CENTER + 0.7, 0.0, 0.0));
        triangle.add(new Vector3Dd(PLAY_PAUSE_CENTER - 0.7, 0.8, 0.0));
        playBodyRef = addBody(PolyhedralBoundedSolidEulerConstructions.createExtrudedLamina(triangle, BUTTON_HEIGHT),
            PLAY_PAUSE);
        pauseBodies = new ArrayList<SimpleBody>();
        pauseBodies.add(addBody(box(PLAY_PAUSE_CENTER - 0.65, -0.8, 0.0, 0.45, 1.6, BUTTON_HEIGHT), PLAY_PAUSE));
        pauseBodies.add(addBody(box(PLAY_PAUSE_CENTER + 0.2, -0.8, 0.0, 0.45, 1.6, BUTTON_HEIGHT), PLAY_PAUSE));
        addBody(box(TRACK_START, -TRACK_WIDTH / 2.0, 0.0, TRACK_END - TRACK_START, TRACK_WIDTH, TRACK_HEIGHT),
            TRACK);
        playedBodyRef = addBody(box(0.0, -TRACK_WIDTH / 2.0, 0.0, 1.0, TRACK_WIDTH, PLAYED_HEIGHT), TRACK);
        knobBodyRef = addBody(PolyhedralBoundedSolidEulerConstructions.createExtrudedLamina(
            circle(KNOB_RADIUS, KNOB_SIDES), KNOB_HEIGHT), KNOB);
        addBody(box(STOP_CENTER - 0.7, -0.7, 0.0, 1.4, 1.4, BUTTON_HEIGHT), STOP);

        title = "";
        duration = 0.0;
        position = 0.0;
        state = STOPPED;
        hoveredPart = NONE;
        pressedPart = NONE;
        reshape(640, 480);
        updateScene();
    }

    /// OWN: `solid`: ownership passes to the new body; released with the scene.
    /// ARENA (return): new body in the `simpleBodies` list of `scene`; released with the scene.
    private SimpleBody addBody(PolyhedralBoundedSolid solid, int part)
    {
        /// OWN: handed to list `bodies`, handed to list `simpleBodies`, returned to the caller.
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(solid);
        bodies.add(body);
        parts.add(part);
        scene.addBody(body);
        return body;
    }

    /**
    A box from a corner, as the block of a rectangle
    */
    /// OWN (return): new object; the caller holds it.
    public static PolyhedralBoundedSolid box(double x, double y, double z, double length, double depth,
                                             double height)
    {
        ArrayList<Vector3Dd> outline = new ArrayList<Vector3Dd>();
        outline.add(new Vector3Dd(x, y, z));
        outline.add(new Vector3Dd(x + length, y, z));
        outline.add(new Vector3Dd(x + length, y + depth, z));
        outline.add(new Vector3Dd(x, y + depth, z));
        return PolyhedralBoundedSolidEulerConstructions.createExtrudedLamina(outline, height);
    }

    /**
    A regular polygon of some sides around the origin, counterclockwise on the plane z = 0
    */
    public static ArrayList<Vector3Dd> circle(double radius, int sides)
    {
        ArrayList<Vector3Dd> outline = new ArrayList<Vector3Dd>();
        for ( int i = 0; i < sides; i++ ) {
            final double angle = 2.0 * Math.PI * i / sides;
            outline.add(new Vector3Dd(radius * Math.cos(angle), radius * Math.sin(angle), 0.0));
        }
        return outline;
    }

    /// BORROW (return): attribute `scene`.
    public SimpleScene getScene()
    {
        return scene;
    }

    /// BORROW (return): attribute `cameraRef`.
    public Camera getCamera()
    {
        return cameraRef;
    }

    /// BORROW (return): attribute `lightRef`.
    public PointLight getLight()
    {
        return lightRef;
    }

    /**
    Flat faces, each with one color, so that the top and the sides of a block look different
    */
    public RendererConfiguration getQuality()
    {
        return quality;
    }

    public int getBodyCount()
    {
        return bodies.size();
    }

    /// BORROW (return): element of `bodies`.
    public SimpleBody getBody(int index)
    {
        return bodies.get(index);
    }

    /**
    The bodies to draw now, each one a PolyhedralBoundedSolid with its material and its placement
    */
    public ArrayList<SimpleBody> getVisibleBodies()
    {
        ArrayList<SimpleBody> visible = new ArrayList<SimpleBody>();
        for ( int i = 0; i < bodies.size(); i++ ) {
            if ( isBodyVisible(i) ) {
                visible.add(bodies.get(i));
            }
        }
        return visible;
    }

    /**
    The part that a body of the scene is (PLAY_PAUSE, STOP, TRACK, KNOB or BASE)
    */
    public int getPartOf(int index)
    {
        return parts.get(index);
    }

    /**
    Whether a body of the scene is shown: the triangle of the button that plays while the player does not play, and
    its two bars while it plays; the other bodies always
    */
    public boolean isBodyVisible(int index)
    {
        /// BORROW: element of `bodies`; valid in this method.
        final SimpleBody bodyRef = bodies.get(index);
        if ( bodyRef == playBodyRef ) {
            return state != PLAYING;
        }
        if ( pauseBodies.contains(bodyRef) ) {
            return state == PLAYING;
        }
        return true;
    }

    public String getTitle()
    {
        return title;
    }

    public void setTitle(String inTitle)
    {
        title = inTitle == null ? "" : inTitle;
    }

    public double getDuration()
    {
        return duration;
    }

    /**
    The length of what is played, in seconds; the position is kept inside it
    */
    public void setDuration(double inDuration)
    {
        duration = Math.max(0.0, inDuration);
        setPosition(position);
    }

    public double getPosition()
    {
        return position;
    }

    /**
    The position shown by the knob, in seconds from the start, kept between 0 and the duration
    */
    public void setPosition(double inPosition)
    {
        position = Math.max(0.0, Math.min(duration, inPosition));
        updateScene();
    }

    public int getState()
    {
        return state;
    }

    /**
    STOPPED, PLAYING or PAUSED
    */
    public void setState(int inState)
    {
        state = inState;
        updateScene();
    }

    public int getHoveredPart()
    {
        return hoveredPart;
    }

    public int getPressedPart()
    {
        return pressedPart;
    }

    /**
    Whether the knob is being dragged
    */
    public boolean isScrubbing()
    {
        return scrubbing;
    }

    /**
    Places the view of the scene at the bottom of a surface, centered with the space of its texts at its right, as
    wide as the scene needs at its height, and frames the scene in it
    */
    public void reshape(int inSurfaceWidth, int inSurfaceHeight)
    {
        surfaceWidth = Math.max(1, inSurfaceWidth);
        surfaceHeight = Math.max(1, inSurfaceHeight);
        placeCamera();
        final double[] extent = sceneExtent();
        panelHeight = (int)Math.max(1, Math.min(PANEL_HEIGHT, surfaceHeight * PANEL_HEIGHT_PART));
        panelWidth = (int)Math.max(1, Math.min(surfaceWidth - 2 * MARGIN - TEXT_SPACE,
            Math.round(panelHeight * extent[0] / extent[1])));
        panelX = Math.max(0, (surfaceWidth - panelWidth - TEXT_SPACE) / 2);
        panelY = surfaceHeight - MARGIN - panelHeight;
        cameraRef.updateViewportResize(panelWidth, panelHeight);
        final double aspect = (double)panelWidth / (double)panelHeight;
        cameraRef.setOrthogonalZoom(FILL / Math.max(extent[1], extent[0] / aspect));
    }

    /**
    The view of the scene, from the upper left corner of the surface, in pixels: its left side
    */
    public int getPanelX()
    {
        return panelX;
    }

    /**
    The view of the scene, from the upper left corner of the surface, in pixels: its top
    */
    public int getPanelY()
    {
        return panelY;
    }

    public int getPanelWidth()
    {
        return panelWidth;
    }

    public int getPanelHeight()
    {
        return panelHeight;
    }

    /**
    The bottom of the view of the scene, from the lower left corner of the surface (as the viewports of OpenGL), in
    pixels
    */
    public int getViewportY()
    {
        return surfaceHeight - panelY - panelHeight;
    }

    /**
    Whether a point of the surface, from its upper left corner, in pixels, is in the view of the scene
    */
    public boolean contains(double x, double y)
    {
        return x >= panelX && x < panelX + panelWidth && y >= panelY && y < panelY + panelHeight;
    }

    /**
    Puts the camera in front of the bar and a little over it, looking at the middle of the plate
    */
    private void placeCamera()
    {
        final Vector3Dd center = new Vector3Dd(PLATE_LENGTH / 2.0, 0.0, 0.0);
        final Vector3Dd towardsCamera = new Vector3Dd(0.0, -Math.cos(VIEW_ELEVATION), Math.sin(VIEW_ELEVATION));
        cameraRef.setPosition(center.add(towardsCamera.multiply(CAMERA_DISTANCE)));
        cameraRef.setUpDirect(new Vector3Dd(0.0, 0.0, 1.0));
        cameraRef.setFocusedPositionMaintainingOrthogonality(center);
        cameraRef.setNearPlaneDistance(1.0);
        cameraRef.setFarPlaneDistance(2.0 * CAMERA_DISTANCE);
        lightRef.setPosition(center.add(new Vector3Dd(-CAMERA_DISTANCE / 2.0, -CAMERA_DISTANCE,
            CAMERA_DISTANCE * 2.0)));
    }

    /**
    The half width and the half height of the box of the plate and the knob, seen by the camera, in the units of
    the scene
    */
    private double[] sceneExtent()
    {
        final Vector3Dd center = new Vector3Dd(PLATE_LENGTH / 2.0, 0.0, 0.0);
        final Vector3Dd left = cameraRef.getLeft();
        final Vector3Dd up = cameraRef.getUp();
        double halfWidth = 0.0;
        double halfHeight = 0.0;
        for ( int i = 0; i < 8; i++ ) {
            final Vector3Dd corner = new Vector3Dd((i & 1) == 0 ? 0.0 : PLATE_LENGTH,
                (i & 2) == 0 ? -PLATE_DEPTH / 2.0 : PLATE_DEPTH / 2.0,
                (i & 4) == 0 ? -PLATE_THICKNESS : KNOB_HEIGHT).subtract(center);
            halfWidth = Math.max(halfWidth, Math.abs(corner.dotProduct(left)));
            halfHeight = Math.max(halfHeight, Math.abs(corner.dotProduct(up)));
        }
        return new double[] {halfWidth, halfHeight};
    }

    /**
    The ray of the pointer at a point of the surface, from its upper left corner, in pixels
    */
    public Ray rayAt(double x, double y)
    {
        final double viewX = x - panelX;
        final double viewY = y - panelY;
        return new CameraRaySampler(cameraRef).generateRay(viewX, viewY);
    }

    /**
    The part under a point of the surface, from its upper left corner, in pixels: the nearest body shown that the
    ray of the pointer hits, NONE out of the bodies. The plate under a control, its top and its front, is that
    control (`controlOfPlateAt`), so that the gap between the bars of pause, the corners of the triangle and the
    plate around the thin track act as the control does.
    */
    public int pickPart(double x, double y)
    {
        if ( !contains(x, y) ) {
            return NONE;
        }
        final Ray ray = rayAt(x, y);
        int nearestPart = NONE;
        double nearest = Double.MAX_VALUE;
        for ( int i = 0; i < bodies.size(); i++ ) {
            if ( !isBodyVisible(i) ) {
                continue;
            }
            RayHit hit = new RayHit(RayHit.DETAIL_NONE, true);
            if ( bodies.get(i).doIntersectionFirstHit(new Ray(ray), hit) && hit.getHitDistance() < nearest ) {
                nearest = hit.getHitDistance();
                nearestPart = parts.get(i);
            }
        }
        if ( nearestPart == BASE ) {
            return controlOfPlateAt(ray.getOrigin().x() + ray.getDirection().x() * nearest);
        }
        return nearestPart;
    }

    /**
    The control over a point of the plate, along the bar: the button that plays and pauses and the one that stops
    over BUTTON_HALF_WIDTH around their middles, the track over its length and the radius of the knob at its ends,
    BASE between them
    */
    public static int controlOfPlateAt(double x)
    {
        if ( Math.abs(x - PLAY_PAUSE_CENTER) <= BUTTON_HALF_WIDTH ) {
            return PLAY_PAUSE;
        }
        if ( Math.abs(x - STOP_CENTER) <= BUTTON_HALF_WIDTH ) {
            return STOP;
        }
        if ( x >= TRACK_START - KNOB_RADIUS && x <= TRACK_END + KNOB_RADIUS ) {
            return TRACK;
        }
        return BASE;
    }

    /**
    The position of the timeline under a point of the surface, from its upper left corner, in pixels: where the ray
    of the pointer meets the plane of the top of the track, along the track, in seconds; -1 when it does not meet it
    */
    public double positionAt(double x, double y)
    {
        final InfinitePlane top = new InfinitePlane(new Vector3Dd(0.0, 0.0, 1.0),
            new Vector3Dd(0.0, 0.0, TRACK_HEIGHT));
        RayHit hit = new RayHit(RayHit.DETAIL_NONE, true);
        final Ray ray = rayAt(x, y);
        if ( !top.doIntersectionFirstHit(ray, hit) ) {
            return -1.0;
        }
        final double along = ray.getOrigin().x() + ray.getDirection().x() * hit.getHitDistance();
        final double fraction = Math.max(0.0, Math.min(1.0, (along - TRACK_START) / (TRACK_END - TRACK_START)));
        return fraction * duration;
    }

    /**
    The pointer is pressed at a point of the surface, from its upper left corner, in pixels. A button is pressed;
    on the track or the knob the knob goes there and is dragged; the plate takes the pointer and does nothing. Gives
    the part pressed, NONE out of the bodies, where the pointer is not for the bar.
    */
    public int press(double x, double y)
    {
        pressedPart = pickPart(x, y);
        scrubbing = pressedPart == TRACK || pressedPart == KNOB;
        if ( scrubbing ) {
            scrub(x, y);
        }
        updateScene();
        return pressedPart;
    }

    /**
    The pressed pointer moves to a point of the surface: the knob follows it. Gives whether the bar changed.
    */
    public boolean drag(double x, double y)
    {
        return scrubbing && scrub(x, y);
    }

    private boolean scrub(double x, double y)
    {
        final double at = positionAt(x, y);
        if ( at < 0.0 || at == position ) {
            return false;
        }
        setPosition(at);
        return true;
    }

    /**
    The pointer is released at a point of the surface. Gives the button clicked (PLAY_PAUSE or STOP, when it is
    released on the button where it was pressed), TRACK or KNOB when the knob was dragged, or NONE.
    */
    public int release(double x, double y)
    {
        final int pressed = pressedPart;
        final boolean wasScrubbing = scrubbing;
        pressedPart = NONE;
        scrubbing = false;
        // The button rises before the pointer is checked against it
        updateScene();
        hoveredPart = pickPart(x, y);
        updateScene();
        if ( wasScrubbing ) {
            return pressed;
        }
        if ( (pressed == PLAY_PAUSE || pressed == STOP) && hoveredPart == pressed ) {
            return pressed;
        }
        return NONE;
    }

    /**
    The pointer moves, not pressed, to a point of the surface. Gives whether the part under it changed.
    */
    public boolean hover(double x, double y)
    {
        final int part = pickPart(x, y);
        if ( part == hoveredPart ) {
            return false;
        }
        hoveredPart = part;
        updateScene();
        return true;
    }

    /**
    The color of a part, from the state of the player, the part under the pointer and the part pressed
    */
    public ColorRgb getColor(int part)
    {
        ColorRgb color;
        switch ( part ) {
            case PLAY_PAUSE:
                color = state == PAUSED ? new ColorRgb(1.0, 0.7, 0.1) : new ColorRgb(0.8, 0.8, 0.83);
                break;
            case STOP:
                color = new ColorRgb(0.85, 0.25, 0.2);
                break;
            case TRACK:
                color = new ColorRgb(0.25, 0.25, 0.3);
                break;
            case KNOB:
                color = new ColorRgb(1.0, 1.0, 1.0);
                break;
            default:
                color = new ColorRgb(0.12, 0.12, 0.15);
                break;
        }
        if ( part != BASE && (part == hoveredPart || part == pressedPart) ) {
            color = new ColorRgb(Math.min(1.0, color.r() * 0.6 + 0.4), Math.min(1.0, color.g() * 0.6 + 0.4),
                Math.min(1.0, color.b() * 0.6 + 0.4));
        }
        return color;
    }

    /// OWN (return): new object; the caller holds it.
    private static SimpleMaterial materialOf(ColorRgb color)
    {
        return new SimpleMaterial("mediaPlayerBar", color.multiply(0.45), color, new ColorRgb(0.0, 0.0, 0.0),
            false, 0.0, 0.0, 1.0, 1.0);
    }

    /**
    Moves the knob and the played part of the track to the position, sinks the pressed button and colors the parts
    */
    private void updateScene()
    {
        if ( knobBodyRef == null ) {
            return;
        }
        final double fraction = duration > 0.0 ? position / duration : 0.0;
        final double knobX = TRACK_START + fraction * (TRACK_END - TRACK_START);
        knobBodyRef.setPosition(new Vector3Dd(knobX, 0.0, 0.0));
        playedBodyRef.setPosition(new Vector3Dd(TRACK_START, 0.0, 0.0));
        playedBodyRef.setScale(new Vector3Dd(Math.max(1.0e-3, knobX - TRACK_START), 1.0, 1.0));
        for ( int i = 0; i < bodies.size(); i++ ) {
            final int part = parts.get(i);
            /// BORROW: element of `bodies`; valid in this method.
            SimpleBody bodyRef = bodies.get(i);
            if ( part == PLAY_PAUSE || part == STOP ) {
                bodyRef.setPosition(new Vector3Dd(0.0, 0.0, part == pressedPart ? -PRESSED_DEPTH : 0.0));
            }
            ColorRgb color = getColor(part);
            if ( bodyRef == playedBodyRef ) {
                color = new ColorRgb(0.0, 0.8, 1.0);
            }
            bodyRef.setMaterial(materialOf(color));
        }
    }

    /**
    A time in seconds as minutes, seconds and hundredths: 0:01.25
    */
    public static String formatTime(double seconds)
    {
        final long hundredths = Math.round(Math.max(0.0, seconds) * 100.0);
        final long minutes = hundredths / 6000;
        final long rest = hundredths % 6000;
        final long wholeSeconds = rest / 100;
        final long fraction = rest % 100;
        return minutes + ":" + (wholeSeconds < 10 ? "0" : "") + wholeSeconds + "." + (fraction < 10 ? "0" : "") +
            fraction;
    }
}
