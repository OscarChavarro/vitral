#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBar.h"

const double MediaPlayerBar::VIEW_ELEVATION = 70.0;
const double MediaPlayerBar::PANEL_HEIGHT_PART = 0.2;
const double MediaPlayerBar::FILL = 0.95;
const double MediaPlayerBar::PLATE_LENGTH = 18.7;
const double MediaPlayerBar::PLATE_DEPTH = 2.4;
const double MediaPlayerBar::PLATE_THICKNESS = 0.4;
const double MediaPlayerBar::BUTTON_HEIGHT = 0.5;
const double MediaPlayerBar::PRESSED_DEPTH = 0.3;
const double MediaPlayerBar::PLAY_PAUSE_CENTER = 1.5;
const double MediaPlayerBar::BUTTON_HALF_WIDTH = 0.8;
const double MediaPlayerBar::TRACK_START = 3.5;
const double MediaPlayerBar::TRACK_END = 15.5;
const double MediaPlayerBar::TRACK_WIDTH = 0.5;
const double MediaPlayerBar::TRACK_HEIGHT = 0.2;
const double MediaPlayerBar::PLAYED_HEIGHT = 0.25;
const double MediaPlayerBar::KNOB_RADIUS = 0.45;
const double MediaPlayerBar::KNOB_HEIGHT = 0.6;
const double MediaPlayerBar::STOP_CENTER = 17.2;
const double MediaPlayerBar::CAMERA_DISTANCE = 50.0;

MediaPlayerBar::MediaPlayerBar()
    : scene(new SimpleScene()), cameraRef(new Camera()),
      lightRef(new PointLight(Vector3Dd(), ColorRgb(1.0, 1.0, 1.0))), quality(), bodies(), parts(), playBodyRef(NULL),
      pauseBodies(), playedBodyRef(NULL), knobBodyRef(NULL), title(), duration(0.0), position(0.0), state(STOPPED),
      hoveredPart(NONE), pressedPart(NONE), scrubbing(FALSE), surfaceWidth(1), surfaceHeight(1), panelX(0),
      panelY(0), panelWidth(1), panelHeight(1)
{
    cameraRef->setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    scene->addCamera(cameraRef);
    scene->setActiveCameraIndex(0);
    scene->addLight(lightRef);
    quality.setShadingType(RendererConfiguration::SHADING_TYPE_FLAT);
    quality.setSurfaces(TRUE);
    quality.setWires(FALSE);
    quality.setTexture(FALSE);

    addBody(box(0.0, -PLATE_DEPTH / 2.0, -PLATE_THICKNESS, PLATE_LENGTH, PLATE_DEPTH, PLATE_THICKNESS), BASE);
    ArrayList<Vector3Dd> triangle;
    triangle.add(Vector3Dd(PLAY_PAUSE_CENTER - 0.7, -0.8, 0.0));
    triangle.add(Vector3Dd(PLAY_PAUSE_CENTER + 0.7, 0.0, 0.0));
    triangle.add(Vector3Dd(PLAY_PAUSE_CENTER - 0.7, 0.8, 0.0));
    playBodyRef = addBody(PolyhedralBoundedSolidEulerConstructions::createExtrudedLamina(triangle, BUTTON_HEIGHT),
        PLAY_PAUSE);
    pauseBodies.add(addBody(box(PLAY_PAUSE_CENTER - 0.65, -0.8, 0.0, 0.45, 1.6, BUTTON_HEIGHT), PLAY_PAUSE));
    pauseBodies.add(addBody(box(PLAY_PAUSE_CENTER + 0.2, -0.8, 0.0, 0.45, 1.6, BUTTON_HEIGHT), PLAY_PAUSE));
    addBody(box(TRACK_START, -TRACK_WIDTH / 2.0, 0.0, TRACK_END - TRACK_START, TRACK_WIDTH, TRACK_HEIGHT), TRACK);
    playedBodyRef = addBody(box(0.0, -TRACK_WIDTH / 2.0, 0.0, 1.0, TRACK_WIDTH, PLAYED_HEIGHT), TRACK);
    knobBodyRef = addBody(PolyhedralBoundedSolidEulerConstructions::createExtrudedLamina(
        circle(KNOB_RADIUS, KNOB_SIDES), KNOB_HEIGHT), KNOB);
    addBody(box(STOP_CENTER - 0.7, -0.7, 0.0, 1.4, 1.4, BUTTON_HEIGHT), STOP);

    reshape(640, 480);
    updateScene();
}

MediaPlayerBar::~MediaPlayerBar()
{
    delete scene;
}

SimpleBody* MediaPlayerBar::addBody(PolyhedralBoundedSolid* solid, int part)
{
    /// OWN: handed to list `bodies`, handed to list `simpleBodies`, returned to the caller.
    SimpleBody* body = new SimpleBody();
    body->setGeometry(solid);
    bodies.add(body);
    parts.add(part);
    scene->addBody(body);
    return body;
}

PolyhedralBoundedSolid* MediaPlayerBar::box(double x, double y, double z, double length, double depth, double height)
{
    ArrayList<Vector3Dd> outline;
    outline.add(Vector3Dd(x, y, z));
    outline.add(Vector3Dd(x + length, y, z));
    outline.add(Vector3Dd(x + length, y + depth, z));
    outline.add(Vector3Dd(x, y + depth, z));
    return PolyhedralBoundedSolidEulerConstructions::createExtrudedLamina(outline, height);
}

ArrayList<Vector3Dd> MediaPlayerBar::circle(double radius, int sides)
{
    ArrayList<Vector3Dd> outline;
    int i;

    for ( i = 0; i < sides; i++ ) {
        const double angle = 2.0 * Math::PI * i / sides;
        outline.add(Vector3Dd(radius * Math::cos(angle), radius * Math::sin(angle), 0.0));
    }
    return outline;
}

long MediaPlayerBar::getBodyCount() const
{
    return bodies.size();
}

SimpleBody* MediaPlayerBar::getBody(long index) const
{
    return bodies.get(index);
}

ArrayList<SimpleBody*> MediaPlayerBar::getVisibleBodies() const
{
    ArrayList<SimpleBody*> visible;
    long i;

    for ( i = 0; i < bodies.size(); i++ ) {
        if ( isBodyVisible(i) ) {
            visible.add(bodies.get(i));
        }
    }
    return visible;
}

int MediaPlayerBar::getPartOf(long index) const
{
    return (int)(parts.get(index));
}

BOOLEAN MediaPlayerBar::isBodyVisible(long index) const
{
    /// BORROW: element of `bodies`; valid in this function; never deleted here.
    const SimpleBody* bodyRef = bodies.get(index);
    long i;

    if ( bodyRef == playBodyRef ) {
        return state != PLAYING;
    }
    for ( i = 0; i < pauseBodies.size(); i++ ) {
        if ( pauseBodies.get(i) == bodyRef ) {
            return state == PLAYING;
        }
    }
    return TRUE;
}

void MediaPlayerBar::setTitle(const String& inTitle)
{
    title = inTitle;
}

void MediaPlayerBar::setDuration(double inDuration)
{
    duration = Math::max(0.0, inDuration);
    setPosition(position);
}

void MediaPlayerBar::setPosition(double inPosition)
{
    position = Math::max(0.0, Math::min(duration, inPosition));
    updateScene();
}

void MediaPlayerBar::setState(int inState)
{
    state = inState;
    updateScene();
}

void MediaPlayerBar::reshape(int inSurfaceWidth, int inSurfaceHeight)
{
    surfaceWidth = Math::max(1, inSurfaceWidth);
    surfaceHeight = Math::max(1, inSurfaceHeight);
    placeCamera();
    double halfWidth = 0.0;
    double halfHeight = 0.0;
    sceneExtent(&halfWidth, &halfHeight);
    panelHeight = (int)(Math::max(1.0,
        Math::min((double)(PANEL_HEIGHT), surfaceHeight * PANEL_HEIGHT_PART)));
    panelWidth = (int)(Math::max(1.0,
        Math::min((double)(surfaceWidth - 2 * MARGIN - TEXT_SPACE),
                        Math::floor(panelHeight * halfWidth / halfHeight + 0.5))));
    panelX = Math::max(0, (surfaceWidth - panelWidth - TEXT_SPACE) / 2);
    panelY = surfaceHeight - MARGIN - panelHeight;
    cameraRef->updateViewportResize(panelWidth, panelHeight);
    const double aspect = (double)(panelWidth) / (double)(panelHeight);
    cameraRef->setOrthogonalZoom(FILL / Math::max(halfHeight, halfWidth / aspect));
}

BOOLEAN MediaPlayerBar::contains(double x, double y) const
{
    return x >= panelX && x < panelX + panelWidth && y >= panelY && y < panelY + panelHeight;
}

void MediaPlayerBar::placeCamera()
{
    const double elevation = Math::toRadians(VIEW_ELEVATION);
    const Vector3Dd center(PLATE_LENGTH / 2.0, 0.0, 0.0);
    const Vector3Dd towardsCamera(0.0, -Math::cos(elevation), Math::sin(elevation));
    cameraRef->setPosition(center.add(towardsCamera.multiply(CAMERA_DISTANCE)));
    cameraRef->setUpDirect(Vector3Dd(0.0, 0.0, 1.0));
    cameraRef->setFocusedPositionMaintainingOrthogonality(center);
    cameraRef->setNearPlaneDistance(1.0);
    cameraRef->setFarPlaneDistance(2.0 * CAMERA_DISTANCE);
    lightRef->setPosition(center.add(Vector3Dd(-CAMERA_DISTANCE / 2.0, -CAMERA_DISTANCE, CAMERA_DISTANCE * 2.0)));
}

void MediaPlayerBar::sceneExtent(double* halfWidthRef, double* halfHeightRef) const
{
    const Vector3Dd center(PLATE_LENGTH / 2.0, 0.0, 0.0);
    const Vector3Dd left = cameraRef->getLeft();
    const Vector3Dd up = cameraRef->getUp();
    int i;

    *halfWidthRef = 0.0;
    *halfHeightRef = 0.0;
    for ( i = 0; i < 8; i++ ) {
        const Vector3Dd corner = Vector3Dd((i & 1) == 0 ? 0.0 : PLATE_LENGTH,
            (i & 2) == 0 ? -PLATE_DEPTH / 2.0 : PLATE_DEPTH / 2.0,
            (i & 4) == 0 ? -PLATE_THICKNESS : KNOB_HEIGHT).subtract(center);
        *halfWidthRef = Math::max(*halfWidthRef, Math::abs(corner.dotProduct(left)));
        *halfHeightRef = Math::max(*halfHeightRef, Math::abs(corner.dotProduct(up)));
    }
}

Ray MediaPlayerBar::rayAt(double x, double y) const
{
    const double viewX = x - panelX;
    const double viewY = y - panelY;
    return CameraRaySampler(*cameraRef).generateRay(viewX, viewY);
}

int MediaPlayerBar::pickPart(double x, double y) const
{
    if ( !contains(x, y) ) {
        return NONE;
    }
    const Ray ray = rayAt(x, y);
    int nearestPart = NONE;
    double nearest = Double::MAX_VALUE;
    long i;

    for ( i = 0; i < bodies.size(); i++ ) {
        if ( !isBodyVisible(i) ) {
            continue;
        }
        RayHit hit(RayHit::DETAIL_NONE, TRUE);
        if ( bodies.get(i)->doIntersectionFirstHit(ray, &hit) && hit.getHitDistance() < nearest ) {
            nearest = hit.getHitDistance();
            nearestPart = (int)(parts.get(i));
        }
    }
    if ( nearestPart == BASE ) {
        return controlOfPlateAt(ray.getOrigin().x() + ray.getDirection().x() * nearest);
    }
    return nearestPart;
}

int MediaPlayerBar::controlOfPlateAt(double x)
{
    if ( Math::abs(x - PLAY_PAUSE_CENTER) <= BUTTON_HALF_WIDTH ) {
        return PLAY_PAUSE;
    }
    if ( Math::abs(x - STOP_CENTER) <= BUTTON_HALF_WIDTH ) {
        return STOP;
    }
    if ( x >= TRACK_START - KNOB_RADIUS && x <= TRACK_END + KNOB_RADIUS ) {
        return TRACK;
    }
    return BASE;
}

double MediaPlayerBar::positionAt(double x, double y) const
{
    const InfinitePlane top(Vector3Dd(0.0, 0.0, 1.0), Vector3Dd(0.0, 0.0, TRACK_HEIGHT));
    RayHit hit(RayHit::DETAIL_NONE, TRUE);
    const Ray ray = rayAt(x, y);
    if ( !top.doIntersectionFirstHit(ray, &hit) ) {
        return -1.0;
    }
    const double along = ray.getOrigin().x() + ray.getDirection().x() * hit.getHitDistance();
    const double fraction =
        Math::max(0.0, Math::min(1.0, (along - TRACK_START) / (TRACK_END - TRACK_START)));
    return fraction * duration;
}

int MediaPlayerBar::press(double x, double y)
{
    pressedPart = pickPart(x, y);
    scrubbing = pressedPart == TRACK || pressedPart == KNOB;
    if ( scrubbing ) {
        scrub(x, y);
    }
    updateScene();
    return pressedPart;
}

BOOLEAN MediaPlayerBar::drag(double x, double y)
{
    return scrubbing && scrub(x, y);
}

BOOLEAN MediaPlayerBar::scrub(double x, double y)
{
    const double at = positionAt(x, y);
    if ( at < 0.0 || at == position ) {
        return FALSE;
    }
    setPosition(at);
    return TRUE;
}

int MediaPlayerBar::release(double x, double y)
{
    const int pressed = pressedPart;
    const BOOLEAN wasScrubbing = scrubbing;
    pressedPart = NONE;
    scrubbing = FALSE;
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

BOOLEAN MediaPlayerBar::hover(double x, double y)
{
    const int part = pickPart(x, y);
    if ( part == hoveredPart ) {
        return FALSE;
    }
    hoveredPart = part;
    updateScene();
    return TRUE;
}

ColorRgb MediaPlayerBar::getColor(int part) const
{
    ColorRgb color;
    switch ( part ) {
        case PLAY_PAUSE:
            color = state == PAUSED ? ColorRgb(1.0, 0.7, 0.1) : ColorRgb(0.8, 0.8, 0.83);
            break;
        case STOP:
            color = ColorRgb(0.85, 0.25, 0.2);
            break;
        case TRACK:
            color = ColorRgb(0.25, 0.25, 0.3);
            break;
        case KNOB:
            color = ColorRgb(1.0, 1.0, 1.0);
            break;
        default:
            color = ColorRgb(0.12, 0.12, 0.15);
            break;
    }
    if ( part != BASE && (part == hoveredPart || part == pressedPart) ) {
        color = ColorRgb(Math::min(1.0, color.r() * 0.6 + 0.4), Math::min(1.0, color.g() * 0.6 + 0.4),
            Math::min(1.0, color.b() * 0.6 + 0.4));
    }
    return color;
}

SimpleMaterial* MediaPlayerBar::materialOf(const ColorRgb& color)
{
    return new SimpleMaterial("mediaPlayerBar", color.multiply(0.45), color, ColorRgb(0.0, 0.0, 0.0), FALSE, 0.0,
        0.0, 1.0, 1.0);
}

void MediaPlayerBar::updateScene()
{
    long i;

    if ( knobBodyRef == NULL ) {
        return;
    }
    const double fraction = duration > 0.0 ? position / duration : 0.0;
    const double knobX = TRACK_START + fraction * (TRACK_END - TRACK_START);
    knobBodyRef->setPosition(Vector3Dd(knobX, 0.0, 0.0));
    playedBodyRef->setPosition(Vector3Dd(TRACK_START, 0.0, 0.0));
    playedBodyRef->setScale(Vector3Dd(Math::max(1.0e-3, knobX - TRACK_START), 1.0, 1.0));
    for ( i = 0; i < bodies.size(); i++ ) {
        const int part = (int)(parts.get(i));
        /// BORROW: element of `bodies`; valid in this function; never deleted here.
        SimpleBody* bodyRef = bodies.get(i);
        if ( part == PLAY_PAUSE || part == STOP ) {
            bodyRef->setPosition(Vector3Dd(0.0, 0.0, part == pressedPart ? -PRESSED_DEPTH : 0.0));
        }
        bodyRef->setMaterial(materialOf(bodyRef == playedBodyRef ? ColorRgb(0.0, 0.8, 1.0) : getColor(part)));
    }
}

String MediaPlayerBar::formatTime(double seconds)
{
    const long hundredths = (long)(Math::floor(Math::max(0.0, seconds) * 100.0 + 0.5));
    const long rest = hundredths % 6000;
    const long wholeSeconds = rest / 100;
    const long fraction = rest % 100;
    String text = String::valueOf(hundredths / 6000);

    text += wholeSeconds < 10 ? ":0" : ":";
    text += String::valueOf(wholeSeconds);
    text += fraction < 10 ? ".0" : ".";
    text += String::valueOf(fraction);
    return text;
}
