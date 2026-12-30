#ifndef __MEDIA_PLAYER_BAR__
#define __MEDIA_PLAYER_BAR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"

class Camera;
class PointLight;
class PolyhedralBoundedSolid;
class SimpleBody;
class SimpleMaterial;
class SimpleScene;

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
(`SimpleBody::doIntersectionFirstHit`), the nearest one winning; out of the bodies there is no part, so that the
pointer there belongs to what the surface shows under the bar. While the knob or the track is dragged, the position
follows the point where the ray of the pointer meets the plane of the top of the track (`InfinitePlane`), also out
of the track. The pressed button sinks, the part under the pointer is lighter, and the triangle is amber while the
player is paused.

This class is the model of the bar: it shows the state of a player, but plays nothing. `MediaPlayerBarController`
joins it with a `PcmSoundPlayer` and with the mouse events of the toolkit. The backends that draw it are the
`MediaPlayerBarRenderer`s of each adapter (`OpenGL1MediaPlayerBarRenderer`...),
with the texts of `MediaPlayerBarPainter`.

C++ port of Java's `vsdk.toolkit.gui.media.MediaPlayerBar`.
C++ port note: the scene owns the bodies, the camera and the light, and each body its solid and its material; the
bar owns the scene, so it is not copied.
*/
class MediaPlayerBar {
public:
    enum { STOPPED = PcmSoundPlayer::STOPPED };
    enum { PLAYING = PcmSoundPlayer::PLAYING };
    enum { PAUSED = PcmSoundPlayer::PAUSED };

    enum { NONE = 0 };
    /// The button that plays, or pauses while the player plays
    enum { PLAY_PAUSE = 1 };
    enum { STOP = 2 };
    enum { TRACK = 3 };
    enum { KNOB = 4 };
    enum { BASE = 5 };

    /// The angle of the view over the bar, in degrees, seen from its front
    static const double VIEW_ELEVATION;

    /// The view of the scene: its height in the surface, at most a part of the height of the surface, and the
    /// space at its right for the texts, centered with them at the bottom of the surface
    enum { PANEL_HEIGHT = 96 };
    static const double PANEL_HEIGHT_PART;
    enum { TEXT_SPACE = 280 };
    enum { MARGIN = 12 };
    /// The part of the view of the scene that the scene takes
    static const double FILL;

    /// The scene, in its units: the plate, the buttons, the track and the knob, from left to right
    static const double PLATE_LENGTH;
    static const double PLATE_DEPTH;
    static const double PLATE_THICKNESS;
    static const double BUTTON_HEIGHT;
    static const double PRESSED_DEPTH;
    static const double PLAY_PAUSE_CENTER;
    /// Half the width of the part of the plate that a button takes, around its middle
    static const double BUTTON_HALF_WIDTH;
    static const double TRACK_START;
    static const double TRACK_END;
    static const double TRACK_WIDTH;
    static const double TRACK_HEIGHT;
    static const double PLAYED_HEIGHT;
    static const double KNOB_RADIUS;
    static const double KNOB_HEIGHT;
    static const double STOP_CENTER;

private:
    enum { KNOB_SIDES = 12 };
    static const double CAMERA_DISTANCE;

    /// OWN: deleted in `MediaPlayerBar::~MediaPlayerBar`.
    SimpleScene* scene;
    /// BORROW: camera in the `cameras` list of `scene`; deleted with the scene.
    Camera* cameraRef;
    /// BORROW: light in the `lights` list of `scene`; deleted with the scene.
    PointLight* lightRef;
    RendererConfiguration quality;
    /// ARENA: bodies in the `simpleBodies` list of `scene`; deleted with the scene.
    ArrayList<SimpleBody*> bodies;
    ArrayList<long> parts;
    /// ARENA: body in the `simpleBodies` list of `scene`; deleted with the scene.
    SimpleBody* playBodyRef;
    /// ARENA: bodies in the `simpleBodies` list of `scene`; deleted with the scene.
    ArrayList<SimpleBody*> pauseBodies;
    /// ARENA: body in the `simpleBodies` list of `scene`; deleted with the scene.
    SimpleBody* playedBodyRef;
    /// ARENA: body in the `simpleBodies` list of `scene`; deleted with the scene.
    SimpleBody* knobBodyRef;

    String title;
    double duration;
    double position;
    int state;
    int hoveredPart;
    int pressedPart;
    BOOLEAN scrubbing;

    int surfaceWidth;
    int surfaceHeight;
    int panelX;
    int panelY;
    int panelWidth;
    int panelHeight;

    MediaPlayerBar(const MediaPlayerBar& other);
    MediaPlayerBar& operator=(const MediaPlayerBar& other);

    /// OWN: `solid`: ownership passes to the new body; deleted with the scene.
    /// ARENA (return): new body in the `simpleBodies` list of `scene`; deleted with the scene;
    /// never deleted by the caller.
    SimpleBody* addBody(PolyhedralBoundedSolid* solid, int part);

    /**
    Puts the camera in front of the bar and a little over it, looking at the middle of the plate
    */
    void placeCamera();

    /**
    The half width and the half height of the box of the plate and the knob, seen by the camera, in the units of
    the scene
    */
    /// BORROW: `halfWidthRef`, `halfHeightRef`: valid during the call; never deleted here.
    void sceneExtent(double* halfWidthRef, double* halfHeightRef) const;

    BOOLEAN scrub(double x, double y);

    /// OWN (return): new object; the caller deletes it.
    static SimpleMaterial* materialOf(const ColorRgb& color);

    /**
    Moves the knob and the played part of the track to the position, sinks the pressed button and colors the parts
    */
    void updateScene();

public:
    MediaPlayerBar();
    ~MediaPlayerBar();

    /**
    A box from a corner, as the block of a rectangle, owned by the caller
    */
    /// OWN (return): new object; the caller deletes it.
    static PolyhedralBoundedSolid* box(double x, double y, double z, double length, double depth, double height);

    /**
    A regular polygon of some sides around the origin, counterclockwise on the plane z = 0
    */
    static ArrayList<Vector3Dd> circle(double radius, int sides);

    /// BORROW (return): attribute `scene`; never deleted by the caller.
    SimpleScene* getScene() const;
    /// BORROW (return): attribute `cameraRef`; never deleted by the caller.
    Camera* getCamera() const;
    /// BORROW (return): attribute `lightRef`; never deleted by the caller.
    PointLight* getLight() const;

    /**
    Flat faces, each with one color, so that the top and the sides of a block look different
    */
    const RendererConfiguration& getQuality() const;

    long getBodyCount() const;
    /// BORROW (return): element of `bodies`; never deleted by the caller.
    SimpleBody* getBody(long index) const;

    /**
    The bodies to draw now, each one a PolyhedralBoundedSolid with its material and its placement
    */
    ArrayList<SimpleBody*> getVisibleBodies() const;

    /**
    The part that a body of the scene is (PLAY_PAUSE, STOP, TRACK, KNOB or BASE)
    */
    int getPartOf(long index) const;

    /**
    Whether a body of the scene is shown: the triangle of the button that plays while the player does not play, and
    its two bars while it plays; the other bodies always
    */
    BOOLEAN isBodyVisible(long index) const;

    const String& getTitle() const;
    void setTitle(const String& inTitle);
    double getDuration() const;

    /**
    The length of what is played, in seconds; the position is kept inside it
    */
    void setDuration(double inDuration);
    double getPosition() const;

    /**
    The position shown by the knob, in seconds from the start, kept between 0 and the duration
    */
    void setPosition(double inPosition);
    int getState() const;

    /**
    STOPPED, PLAYING or PAUSED
    */
    void setState(int inState);
    int getHoveredPart() const;
    int getPressedPart() const;

    /**
    Whether the knob is being dragged
    */
    BOOLEAN isScrubbing() const;

    /**
    Places the view of the scene at the bottom of a surface, centered with the space of its texts at its right, as
    wide as the scene needs at its height, and frames the scene in it
    */
    void reshape(int inSurfaceWidth, int inSurfaceHeight);

    /**
    The view of the scene, from the upper left corner of the surface, in pixels: its left side
    */
    int getPanelX() const;

    /**
    The view of the scene, from the upper left corner of the surface, in pixels: its top
    */
    int getPanelY() const;
    int getPanelWidth() const;
    int getPanelHeight() const;

    /**
    The bottom of the view of the scene, from the lower left corner of the surface (as the viewports of OpenGL), in
    pixels
    */
    int getViewportY() const;

    /**
    Whether a point of the surface, from its upper left corner, in pixels, is in the view of the scene
    */
    BOOLEAN contains(double x, double y) const;

    /**
    The ray of the pointer at a point of the surface, from its upper left corner, in pixels
    */
    Ray rayAt(double x, double y) const;

    /**
    The part under a point of the surface, from its upper left corner, in pixels: the nearest body shown that the
    ray of the pointer hits, NONE out of the bodies. The plate under a control, its top and its front, is that
    control (`controlOfPlateAt`), so that the gap between the bars of pause, the corners of the triangle and the
    plate around the thin track act as the control does.
    */
    int pickPart(double x, double y) const;

    /**
    The control over a point of the plate, along the bar: the button that plays and pauses and the one that stops
    over BUTTON_HALF_WIDTH around their middles, the track over its length and the radius of the knob at its ends,
    BASE between them
    */
    static int controlOfPlateAt(double x);

    /**
    The position of the timeline under a point of the surface, from its upper left corner, in pixels: where the ray
    of the pointer meets the plane of the top of the track, along the track, in seconds; -1 when it does not meet it
    */
    double positionAt(double x, double y) const;

    /**
    The pointer is pressed at a point of the surface, from its upper left corner, in pixels. A button is pressed;
    on the track or the knob the knob goes there and is dragged; the plate takes the pointer and does nothing. Gives
    the part pressed, NONE out of the bodies, where the pointer is not for the bar.
    */
    int press(double x, double y);

    /**
    The pressed pointer moves to a point of the surface: the knob follows it. Gives whether the bar changed.
    */
    BOOLEAN drag(double x, double y);

    /**
    The pointer is released at a point of the surface. Gives the button clicked (PLAY_PAUSE or STOP, when it is
    released on the button where it was pressed), TRACK or KNOB when the knob was dragged, or NONE.
    */
    int release(double x, double y);

    /**
    The pointer moves, not pressed, to a point of the surface. Gives whether the part under it changed.
    */
    BOOLEAN hover(double x, double y);

    /**
    The color of a part, from the state of the player, the part under the pointer and the part pressed
    */
    ColorRgb getColor(int part) const;

    /**
    A time in seconds as minutes, seconds and hundredths: 0:01.25
    */
    static String formatTime(double seconds);
};

inline SimpleScene* MediaPlayerBar::getScene() const
{
    return scene;
}

inline Camera* MediaPlayerBar::getCamera() const
{
    return cameraRef;
}

inline PointLight* MediaPlayerBar::getLight() const
{
    return lightRef;
}

inline const RendererConfiguration& MediaPlayerBar::getQuality() const
{
    return quality;
}

inline const String& MediaPlayerBar::getTitle() const
{
    return title;
}

inline double MediaPlayerBar::getDuration() const
{
    return duration;
}

inline double MediaPlayerBar::getPosition() const
{
    return position;
}

inline int MediaPlayerBar::getState() const
{
    return state;
}

inline int MediaPlayerBar::getHoveredPart() const
{
    return hoveredPart;
}

inline int MediaPlayerBar::getPressedPart() const
{
    return pressedPart;
}

inline BOOLEAN MediaPlayerBar::isScrubbing() const
{
    return scrubbing;
}

inline int MediaPlayerBar::getPanelX() const
{
    return panelX;
}

inline int MediaPlayerBar::getPanelY() const
{
    return panelY;
}

inline int MediaPlayerBar::getPanelWidth() const
{
    return panelWidth;
}

inline int MediaPlayerBar::getPanelHeight() const
{
    return panelHeight;
}

inline int MediaPlayerBar::getViewportY() const
{
    return surfaceHeight - panelY - panelHeight;
}

#endif
