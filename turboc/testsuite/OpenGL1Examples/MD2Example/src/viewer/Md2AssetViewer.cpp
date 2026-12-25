#include <math.h>
#include <stddef.h>
#include <sys/time.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/io/File.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerElementPath.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometry.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/Md2Persistence.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/processing/ImageProcessing.h"
#include "viewer/Md2AssetViewer.h"

const double Md2AssetViewer::CAMERA_MOVE_MILLISECONDS = 250.0;

static const double TEXTURE_GAMMA_CORRECTION = 2.0;
static const double CAMERA_MOVE_EPSILON = 1.0e-6;
#define SKIN_EXTENSION_COUNT 4
static const char *const SKIN_EXTENSIONS[SKIN_EXTENSION_COUNT] = {"jpg", "png", "pcx", "tga"};

/** The vertical of MD2 models, which the camera keeps upright while it moves to a selection */
static Vector3Dd
modelUp()
{
    return Vector3Dd(0, 0, 1);
}

static double
currentMilliseconds()
{
    struct timeval now;

    gettimeofday(&now, NULL);
    return (double)now.tv_sec * 1000.0 + (double)now.tv_usec / 1000.0;
}

static void
addCandidate(ArrayList<String> *candidates, const String &name)
{
    long i;

    for ( i = 0; i < candidates->size(); i++ ) {
        if ( candidates->get(i).equals(name) ) {
            return;
        }
    }
    candidates->add(name);
}

static String
withoutExtension(const String &fileName)
{
    int dot = fileName.lastIndexOf('.');

    return dot < 0 ? fileName : fileName.substring(0, dot);
}

Md2AssetViewer::Md2AssetViewer(LabelImageProvider *provider):
    model(),
    orbiter(&model.camera),
    qualityController(&model.qualitySelection),
    keyboardInteractionTechniques(&model),
    renderer(&model, provider),
    commandQueue(),
    loadProblem(),
    glInitialized(FALSE),
    disposed(FALSE),
    loaded(FALSE),
    animationStartMilliseconds(0.0),
    requested(FALSE),
    requestedElementName(),
    requestedType(),
    moving(FALSE),
    moveStartMilliseconds(0.0),
    moveFromFocus(),
    moveShift(),
    moveFromDirection(),
    moveTurn(),
    moveAngle(0.0),
    moveDistance(0.0)
{
    orbiter.setDeltaMovement(10);
}

Md2AssetViewer::~Md2AssetViewer()
{
}

GuiViewerCommandQueue *
Md2AssetViewer::getCommandQueue()
{
    return &commandQueue;
}

DebuggerModel *
Md2AssetViewer::getModel()
{
    return &model;
}

const String &
Md2AssetViewer::getLoadProblem() const
{
    return loadProblem;
}

BOOLEAN
Md2AssetViewer::load(PersistenceElement *primary, const String &primaryName,
                     const String &folder)
{
    Md2Mesh *mesh;
    Md2Persistence persistence;
    BOOLEAN read;
    Image *skin;

    loaded = FALSE;
    requested = FALSE;
    model.setSelection(NULL);
    mesh = new Md2Mesh();
    read = persistence.read(primary, NULL, mesh);
    if ( !read && persistence.getStatus() == PERSISTENCE_END_OF_STREAM ) {
        loadProblem = String("MD2 file \"") + primaryName + "\" ends before its data";
        delete mesh;
        return FALSE;
    }
    if ( !read && persistence.getStatus() != PERSISTENCE_OK ) {
        loadProblem = persistence.getProblem();
        delete mesh;
        return FALSE;
    }
    if ( !read || mesh->getNumFrames() == 0 ) {
        loadProblem = String("\"") + primaryName + "\" is not a Quake II MD2 model of version 8";
        delete mesh;
        return FALSE;
    }
    skin = loadSkin(folder, primaryName, mesh->getSkinNames());
    if ( skin != NULL && RGBImageUncompressed::CLASS.isAssignableFrom(skin->getClass()) ) {
        ImageProcessing::gammaCorrection((RGBImageUncompressed *)skin, TEXTURE_GAMMA_CORRECTION);
    }
    if ( skin != NULL ) {
        mesh->getSkins().clear();
        mesh->getSkins().add(skin);
    }
    else {
        // The model reads NULL skins: none is drawn
        mesh->getSkins().clear();
    }
    mesh->setCurrentAnimationInd((short)0);
    model.setMd2Mesh(mesh);
    loadProblem = String("");
    loaded = TRUE;
    animationStartMilliseconds = currentMilliseconds();
    applyRequest();
    return TRUE;
}

void
Md2AssetViewer::selectElement(const String &elementName, const String &type)
{
    requested = TRUE;
    requestedElementName = elementName;
    requestedType = type;
    applyRequest();
}

void
Md2AssetViewer::unselectAllElements()
{
    requested = FALSE;
    applyRequest();
}

ArrayList<String>
Md2AssetViewer::skinCandidates(const String &primaryName, const ArrayList<String> &skinNames)
{
    ArrayList<String> candidates;
    String base;
    long i;
    int e;

    for ( i = 0; i < skinNames.size(); i++ ) {
        const String &name = skinNames.get(i);
        String fileName = name.substring(name.lastIndexOf('/') + 1);
        base = withoutExtension(fileName);
        addCandidate(&candidates, fileName);
        for ( e = 0; e < SKIN_EXTENSION_COUNT; e++ ) {
            addCandidate(&candidates, base + "." + SKIN_EXTENSIONS[e]);
        }
    }
    base = withoutExtension(primaryName);
    for ( e = 0; e < SKIN_EXTENSION_COUNT; e++ ) {
        addCandidate(&candidates, base + "." + SKIN_EXTENSIONS[e]);
    }
    return candidates;
}

Image *
Md2AssetViewer::loadSkin(const String &folder, const String &primaryName,
                         const ArrayList<String> &skinNames)
{
    ArrayList<String> candidates;
    String skinPath;
    RGBImageUncompressed *image;
    long i;

    if ( folder.isEmpty() ) {
        return NULL;
    }
    candidates = skinCandidates(primaryName, skinNames);
    for ( i = 0; i < candidates.size() && skinPath.isEmpty(); i++ ) {
        String path = folder + "/" + candidates.get(i);
        if ( File(path).isFile() ) {
            skinPath = path;
        }
    }
    if ( skinPath.isEmpty() ) {
        return NULL;
    }
    image = ImagePersistence::importRGB(File(skinPath));
    if ( image == NULL || image->getXSize() <= 0 || image->getYSize() <= 0 ) {
        Logger::reportMessage("Md2AssetViewer", Logger::WARNING, "loadSkin",
                              String("The skin could not be decoded, using a test pattern: ") +
                              skinPath);
        delete image;
        image = new RGBImageUncompressed();
        image->init(64, 64);
        image->createTestPattern();
    }
    return image;
}

//= OpenGL ===================================================================

void
Md2AssetViewer::init()
{
    glInitialized = TRUE;
}

BOOLEAN
Md2AssetViewer::display()
{
    BOOLEAN moveInProgress;

    if ( disposed ) {
        return FALSE;
    }
    commandQueue.applyPending(this);
    moveInProgress = stepCameraMove();
    if ( loaded ) {
        model.getMd2Mesh()->setElapsedTimeSeg(
            (float)((currentMilliseconds() - animationStartMilliseconds) / 1000.0));
    }
    renderer.display();
    return moveInProgress;
}

void
Md2AssetViewer::reshape(int width, int height)
{
    renderer.reshape(width, height);
}

void
Md2AssetViewer::dispose()
{
    if ( disposed ) {
        return;
    }
    disposed = TRUE;
    moving = FALSE;
    if ( glInitialized ) {
        renderer.dispose();
    }
    glInitialized = FALSE;
}

//= Selection ================================================================

/** Shows the element of the last command of the host, once the model is loaded */
void
Md2AssetViewer::applyRequest()
{
    Md2Mesh *mesh;
    Md2ViewerSelection *selection;
    Md2ViewerSelectionGeometry *geometry;
    Vector3Dd normal;

    if ( !loaded || disposed ) {
        return;
    }
    if ( !requested || Md2ViewerElementPath::isRoot(requestedElementName) ) {
        model.setSelection(NULL);
        moveCameraTo(Vector3Dd(), NULL);
        return;
    }
    mesh = model.getMd2Mesh();
    selection = Md2ViewerElementPath::parse(requestedElementName, requestedType, mesh);
    model.setSelection(selection);
    geometry = selection == NULL ? NULL : Md2ViewerSelectionGeometry::build(mesh, *selection);
    if ( geometry != NULL ) {
        normal = geometry->getNormal();
        moveCameraTo(geometry->getCenter(), geometry->hasNormal() ? &normal : (const Vector3Dd *)NULL);
    }
    delete geometry;
}

/**
Moves the camera, keeping its distance to the point of interest, until it
looks at the target, which the orbit then turns around. With a facing
direction, it also turns around the target until it looks at it from that
side, against that direction; without one, it keeps its direction. The
camera is kept upright, with the vertical of the model up; looking along
it, the camera keeps the side it had.
*/
void
Md2AssetViewer::moveCameraTo(const Vector3Dd &target, const Vector3Dd *facing)
{
    Vector3Dd fromFocus;
    Vector3Dd fromPosition;
    Vector3Dd fromDirection;
    Vector3Dd toDirection;
    Vector3Dd shift;
    double distance;
    double cosine;
    double angle;

    moving = FALSE;
    fromFocus = orbiter.getPointOfInterest();
    fromPosition = model.camera.getPosition();
    distance = fromPosition.distance(fromFocus);
    if ( distance < CAMERA_MOVE_EPSILON ) {
        return;
    }
    fromDirection = fromPosition.subtract(fromFocus).multiply(1 / distance);
    toDirection = facing != NULL ? *facing : fromDirection;
    cosine = fromDirection.dotProduct(toDirection);
    cosine = cosine < -1 ? -1 : (cosine > 1 ? 1 : cosine);
    angle = acos(cosine);
    shift = target.subtract(fromFocus);
    if ( shift.length() < CAMERA_MOVE_EPSILON && angle < CAMERA_MOVE_EPSILON ) {
        return;
    }
    moving = TRUE;
    moveStartMilliseconds = currentMilliseconds();
    moveFromFocus = fromFocus;
    moveShift = shift;
    moveFromDirection = fromDirection;
    moveTurn = turnAxis(fromDirection, toDirection);
    moveAngle = angle;
    moveDistance = distance;
}

/**
Places the camera where the move in progress is at this time.
@return TRUE while the move goes on
*/
BOOLEAN
Md2AssetViewer::stepCameraMove()
{
    double elapsed;
    double s;
    double eased;
    Vector3Dd focus;
    Vector3Dd direction;

    if ( !moving ) {
        return FALSE;
    }
    elapsed = currentMilliseconds() - moveStartMilliseconds;
    s = elapsed / CAMERA_MOVE_MILLISECONDS;
    s = s < 1 ? s : 1;
    eased = s * (2 - s);
    focus = moveFromFocus.add(moveShift.multiply(eased));
    direction = moveFromDirection.multiply(cos(eased * moveAngle))
        .add(moveTurn.multiply(sin(eased * moveAngle)));
    model.camera.setPosition(focus.add(direction.multiply(moveDistance)));
    model.camera.setFocusedPositionMaintainingOrthogonality(focus);
    model.camera.setUpMaintainingOrthogonality(modelUp());
    orbiter.setPointOfInterest(focus);
    if ( s >= 1 ) {
        moving = FALSE;
    }
    return moving;
}

/**
@return the unit vector perpendicular to `from`, in the plane of `from` and
`to`, toward `to`; any perpendicular one when they are parallel
*/
Vector3Dd
Md2AssetViewer::turnAxis(const Vector3Dd &from, const Vector3Dd &to)
{
    Vector3Dd toward = to.subtract(from.multiply(from.dotProduct(to)));
    Vector3Dd axis;

    if ( toward.length() > CAMERA_MOVE_EPSILON ) {
        return toward.normalized();
    }
    axis = Vector3Dd(0, 1, 0);
    if ( fabs(from.x()) < 0.9 ) {
        axis = Vector3Dd(1, 0, 0);
    }
    return from.crossProduct(axis).normalized();
}

//= Mouse ====================================================================

BOOLEAN
Md2AssetViewer::mousePressed(const MouseEvent &mouseEvent)
{
    return orbiter.processMousePressedEvent(mouseEvent);
}

BOOLEAN
Md2AssetViewer::mouseReleased(const MouseEvent &mouseEvent)
{
    return orbiter.processMouseReleasedEvent(mouseEvent);
}

BOOLEAN
Md2AssetViewer::mouseMoved(const MouseEvent &mouseEvent)
{
    return orbiter.processMouseMovedEvent(mouseEvent);
}

BOOLEAN
Md2AssetViewer::mouseDragged(const MouseEvent &mouseEvent)
{
    return orbiter.processMouseDraggedEvent(mouseEvent);
}

BOOLEAN
Md2AssetViewer::mouseWheelMoved(const MouseEvent &mouseEvent)
{
    return orbiter.processMouseWheelEvent(mouseEvent);
}

//= Keys =====================================================================

BOOLEAN
Md2AssetViewer::keyPressed(const KeyEvent &keyEvent)
{
    BOOLEAN repaint = FALSE;
    BOOLEAN redirectToCamera;

    if ( keyEvent.getKeycode() == KeyEvent::KEY_ESC ) {
        return FALSE;
    }
    if ( keyboardInteractionTechniques.processKeyPressedEvent(keyEvent) ) {
        repaint = TRUE;
    }
    redirectToCamera = !(KeyboardInteractionTechniques::isMovementKey(keyEvent) &&
                         model.selectedObject >= 0);
    if ( redirectToCamera && orbiter.processKeyPressedEvent(keyEvent) ) {
        repaint = TRUE;
    }
    if ( qualityController.processKeyPressedEvent(keyEvent) ) {
        repaint = TRUE;
    }
    return repaint;
}

BOOLEAN
Md2AssetViewer::keyReleased(const KeyEvent &keyEvent)
{
    BOOLEAN repaint = FALSE;

    if ( keyboardInteractionTechniques.processKeyReleasedEvent(keyEvent) ) {
        repaint = TRUE;
    }
    if ( orbiter.processKeyReleasedEvent(keyEvent) ) {
        repaint = TRUE;
    }
    if ( qualityController.processKeyReleasedEvent(keyEvent) ) {
        repaint = TRUE;
    }
    return repaint;
}
