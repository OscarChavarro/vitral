#include <cstdio>

#include <glad/gl.h>

#include "java/io/File.h"
#include "java/io/IOException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerElementPath.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometry.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/Md2Persistence.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/processing/ImageProcessing.h"
#include "viewer/Md2AssetViewer.h"

const double Md2AssetViewer::TEXTURE_GAMMA_CORRECTION = 2.0;
const char* const Md2AssetViewer::SKIN_EXTENSIONS[] = {"jpg", "png", "pcx", "tga"};
const int Md2AssetViewer::SKIN_EXTENSION_COUNT = 4;
const double Md2AssetViewer::CAMERA_MOVE_MILLISECONDS = 250;
const double Md2AssetViewer::CAMERA_MOVE_EPSILON = 1.0e-6;
const Vector3Dd Md2AssetViewer::MODEL_UP(0, 0, 1);

Md2AssetViewer::Request::Request(const java::String& elementName,
    const java::String& type)
    : elementName(elementName), type(type)
{
}

Md2AssetViewer::CameraMove::CameraMove(long long startNanoseconds,
    const Vector3Dd& fromFocus, const Vector3Dd& shift,
    const Vector3Dd& fromDirection, const Vector3Dd& turn, double angle,
    double distance)
    : startNanoseconds(startNanoseconds), fromFocus(fromFocus), shift(shift),
      fromDirection(fromDirection), turn(turn), angle(angle),
      distance(distance)
{
}

Md2AssetViewer::Md2AssetViewer(LabelImageProvider* labels)
    : model(),
      orbiter(&model.camera),
      qualityController(&model.qualitySelection),
      keyboardInteractionTechniques(&model),
      mouseInteractionTechniques(&model),
      renderer(&model, labels),
      animationController(),
      commandQueue(),
      repaintRequest(),
      attached(false),
      glInitialized(false),
      rendererReset(false),
      disposed(false),
      loaded(false),
      request(nullptr),
      cameraMove(nullptr)
{
    orbiter.setDeltaMovement(10);
}

Md2AssetViewer::~Md2AssetViewer()
{
    animationController.stop();
    delete request;
    delete cameraMove;
}

void Md2AssetViewer::attachTo(const java::Runnable& repaint)
{
    repaintRequest = repaint;
    attached = true;
}

GuiViewerCommandQueue* Md2AssetViewer::getCommandQueue()
{
    return &commandQueue;
}

DebuggerModel* Md2AssetViewer::getModel()
{
    return &model;
}

void Md2AssetViewer::load(PersistenceElement* primary,
    const java::String& primaryName, const java::String& folder)
{
    animationController.stop();
    loaded = false;
    delete request;
    request = nullptr;
    model.setSelection(nullptr);
    Md2Mesh* mesh = new Md2Mesh();
    Md2Persistence reader;
    bool read = reader.read(primary, nullptr, mesh);
    if ( reader.getReadStatus() == PERSISTENCE_END_OF_STREAM ) {
        delete mesh;
        throw java::IOException(java::String("MD2 file \"") + primaryName +
            "\" ends before its data");
    }
    if ( reader.getReadStatus() != PERSISTENCE_OK ) {
        delete mesh;
        throw java::IOException(java::String("MD2 file \"") + primaryName +
            "\" cannot be read");
    }
    if ( !read || mesh->getNumFrames() == 0 ) {
        delete mesh;
        throw java::IOException(java::String("\"") + primaryName +
            "\" is not a Quake II MD2 model of version 8");
    }
    Image* skin = loadSkin(folder, primaryName, mesh->getSkinNames());
    RGBImageUncompressed* rgbSkin = dynamic_cast<RGBImageUncompressed*>(skin);
    if ( rgbSkin != nullptr ) {
        ImageProcessing::gammaCorrection(rgbSkin, TEXTURE_GAMMA_CORRECTION);
    }
    if ( skin != nullptr ) {
        mesh->getSkins().clear();
        mesh->getSkins().add(skin);
    }
    mesh->setCurrentAnimationInd((short)0);
    if ( glInitialized ) {
        // C++ port note: the textures of the previous mesh are released
        // before it is deleted (Java lets `display` do it, later)
        renderer.dispose();
    }
    model.setMd2Mesh(mesh);
    rendererReset = glInitialized;
    loaded = true;
    applyRequest();
    if ( attached && glInitialized ) {
        animationController.start(mesh, repaintRequest);
    }
    repaint();
}

void Md2AssetViewer::selectElement(const java::String& elementName,
    const java::String& type)
{
    delete request;
    request = new Request(elementName, type);
    applyRequest();
}

void Md2AssetViewer::unselectAllElements()
{
    delete request;
    request = nullptr;
    applyRequest();
}

void Md2AssetViewer::addCandidate(java::ArrayList<java::String>& candidates,
    const java::String& candidate)
{
    for ( long i = 0; i < candidates.size(); i++ ) {
        if ( candidates.get(i).equals(candidate) ) {
            return;
        }
    }
    candidates.add(candidate);
}

java::ArrayList<java::String> Md2AssetViewer::skinCandidates(
    const java::String& primaryName,
    const java::ArrayList<java::String>& skinNames)
{
    // Java: a `LinkedHashSet`
    java::ArrayList<java::String> candidates;
    for ( long i = 0; i < skinNames.size(); i++ ) {
        const java::String& name = skinNames.get(i);
        java::String fileName = name.substring(name.lastIndexOf('/') + 1);
        int dot = fileName.lastIndexOf('.');
        java::String base = dot < 0 ? fileName : fileName.substring(0, dot);
        addCandidate(candidates, fileName);
        for ( int e = 0; e < SKIN_EXTENSION_COUNT; e++ ) {
            addCandidate(candidates, base + "." + SKIN_EXTENSIONS[e]);
        }
    }
    int dot = primaryName.lastIndexOf('.');
    java::String base = dot < 0 ? primaryName : primaryName.substring(0, dot);
    for ( int e = 0; e < SKIN_EXTENSION_COUNT; e++ ) {
        addCandidate(candidates, base + "." + SKIN_EXTENSIONS[e]);
    }
    return candidates;
}

Image* Md2AssetViewer::loadSkin(const java::String& folder,
    const java::String& primaryName,
    const java::ArrayList<java::String>& skinNames)
{
    if ( folder.isEmpty() ) {
        return nullptr;
    }
    java::String skinPath;
    java::ArrayList<java::String> candidates = skinCandidates(primaryName, skinNames);
    for ( long i = 0; i < candidates.size(); i++ ) {
        java::String path = folder + "/" + candidates.get(i);
        java::File file(path);
        if ( file.isFile() ) {
            skinPath = path;
            break;
        }
    }
    if ( skinPath.isEmpty() ) {
        return nullptr;
    }
    // C++ port note: `importRGB` does not throw; an image without pixels is
    // one it could not decode
    RGBImageUncompressed* image = ImagePersistence::importRGB(java::File(skinPath));
    if ( image != nullptr && image->getXSize() > 0 && image->getYSize() > 0 ) {
        return image;
    }
    delete image;
    Logger::reportMessage(java::String(), Logger::WARNING, "Md2AssetViewer.loadSkin",
        java::String("The skin could not be decoded, using a test pattern: ") + skinPath);
    RGBImageUncompressed* pattern = new RGBImageUncompressed();
    pattern->init(64, 64);
    pattern->createTestPattern();
    return pattern;
}

//= Lifecycle ===============================================================

void Md2AssetViewer::init()
{
    const char* glVersion = (const char*)glGetString(GL_VERSION);
    java::String version(glVersion != nullptr ? glVersion : "");
    int major = 0;
    int minor = 0;
    if ( std::sscanf(version.c_str(), "%d.%d", &major, &minor) != 2 ) {
        throw java::IllegalStateException(
            java::String("Unable to parse OpenGL version string: ") + version);
    }
    if ( major < 4 || (major == 4 && minor < 1) ) {
        throw java::IllegalStateException(
            java::String("Md2AssetViewer requires OpenGL 4.1+. Current context is ") + version);
    }
    renderer.init();
    glInitialized = true;
    rendererReset = false;
    if ( loaded && attached &&
         animationController.getAnimatedMesh() != model.md2Mesh ) {
        animationController.start(model.md2Mesh, repaintRequest);
    }
}

void Md2AssetViewer::display()
{
    if ( disposed ) {
        return;
    }
    commandQueue.applyPending(this);
    if ( rendererReset ) {
        renderer.dispose();
        renderer.init();
        rendererReset = false;
    }
    stepCameraMove();
    renderer.display();
}

void Md2AssetViewer::reshape(int width, int height)
{
    renderer.reshape(width, height);
}

void Md2AssetViewer::dispose()
{
    disposed = true;
    delete cameraMove;
    cameraMove = nullptr;
    animationController.stop();
    renderer.dispose();
    glInitialized = false;
}

//= Selection ===============================================================

/// Shows the element of the last command of the host, once the model is loaded
void Md2AssetViewer::applyRequest()
{
    if ( !loaded || disposed ) {
        return;
    }
    Request* current = request;
    if ( current == nullptr || Md2ViewerElementPath::isRoot(current->elementName) ) {
        model.setSelection(nullptr);
        moveCameraTo(Vector3Dd(), nullptr);
        repaint();
        return;
    }
    Md2Mesh* mesh = model.md2Mesh;
    Md2ViewerSelection* selection = Md2ViewerElementPath::parse(current->elementName,
        current->type, mesh);
    model.setSelection(selection);
    Md2ViewerSelectionGeometry* geometry = selection == nullptr ? nullptr :
        Md2ViewerSelectionGeometry::build(mesh, *selection);
    if ( geometry != nullptr ) {
        moveCameraTo(geometry->getCenter(), geometry->getNormal());
    }
    delete geometry;
    repaint();
}

/**
Moves the camera, keeping its distance to the point of interest, until it
looks at the target, which the orbit then turns around. With a facing
direction, it also turns around the target until it looks at it from that
side, against that direction; without one, it keeps its direction. The
camera is kept upright, with the vertical of the model up; looking along
it, the camera keeps the side it had.
*/
void Md2AssetViewer::moveCameraTo(const Vector3Dd& target, const Vector3Dd* facing)
{
    delete cameraMove;
    cameraMove = nullptr;
    Camera* camera = &model.camera;
    Vector3Dd fromFocus = orbiter.getPointOfInterest();
    Vector3Dd fromPosition = camera->getPosition();
    double distance = fromPosition.distance(fromFocus);
    if ( distance < CAMERA_MOVE_EPSILON ) {
        return;
    }
    Vector3Dd fromDirection = fromPosition.subtract(fromFocus).multiply(1 / distance);
    Vector3Dd toDirection = facing != nullptr ? *facing : fromDirection;
    double angle = java::Math::acos(java::Math::max(-1.0,
        java::Math::min(1.0, fromDirection.dotProduct(toDirection))));
    Vector3Dd shift = target.subtract(fromFocus);
    if ( shift.length() < CAMERA_MOVE_EPSILON && angle < CAMERA_MOVE_EPSILON ) {
        return;
    }
    Vector3Dd turn = turnAxis(fromDirection, toDirection);
    cameraMove = new CameraMove(java::System::nanoTime(), fromFocus, shift,
        fromDirection, turn, angle, distance);
}

/// Places the camera where the move in progress is at this time
void Md2AssetViewer::stepCameraMove()
{
    CameraMove* move = cameraMove;
    if ( move == nullptr ) {
        return;
    }
    double elapsed = (java::System::nanoTime() - move->startNanoseconds) / 1.0e6;
    double s = java::Math::min(1.0, elapsed / CAMERA_MOVE_MILLISECONDS);
    double eased = s * (2 - s);
    Camera* camera = &model.camera;
    Vector3Dd focus = move->fromFocus.add(move->shift.multiply(eased));
    Vector3Dd direction = move->fromDirection
        .multiply(java::Math::cos(eased * move->angle))
        .add(move->turn.multiply(java::Math::sin(eased * move->angle)));
    camera->setPosition(focus.add(direction.multiply(move->distance)));
    camera->setFocusedPositionMaintainingOrthogonality(focus);
    camera->setUpMaintainingOrthogonality(MODEL_UP);
    orbiter.setPointOfInterest(focus);
    if ( s < 1 ) {
        repaint();
    }
    else {
        delete cameraMove;
        cameraMove = nullptr;
    }
}

/**
@return the unit vector perpendicular to `from`, in the plane of `from`
and `to`, toward `to`; any perpendicular one when they are parallel
*/
Vector3Dd Md2AssetViewer::turnAxis(const Vector3Dd& from, const Vector3Dd& to)
{
    Vector3Dd toward = to.subtract(from.multiply(from.dotProduct(to)));
    if ( toward.length() > CAMERA_MOVE_EPSILON ) {
        return toward.normalized();
    }
    Vector3Dd axis = java::Math::abs(from.x()) < 0.9 ? Vector3Dd(1, 0, 0) : Vector3Dd(0, 1, 0);
    return from.crossProduct(axis).normalized();
}

void Md2AssetViewer::repaint()
{
    if ( attached ) {
        repaintRequest.run();
    }
}

//= Mouse ===================================================================

void Md2AssetViewer::mouseEntered(const MouseEvent& mouseEvent)
{
    mouseInteractionTechniques.processMouseEnteredEvent(mouseEvent);
}

void Md2AssetViewer::mouseExited(const MouseEvent& mouseEvent)
{
    mouseInteractionTechniques.processMouseExitedEvent(mouseEvent);
}

void Md2AssetViewer::mousePressed(const MouseEvent& mouseEvent)
{
    if ( mouseInteractionTechniques.processMousePressedEvent(mouseEvent) ) {
        repaint();
    }
    if ( orbiter.processMousePressedEvent(mouseEvent) ) {
        repaint();
    }
}

void Md2AssetViewer::mouseReleased(const MouseEvent& mouseEvent)
{
    if ( mouseInteractionTechniques.processMouseReleasedEvent(mouseEvent) ) {
        repaint();
    }
    if ( orbiter.processMouseReleasedEvent(mouseEvent) ) {
        repaint();
    }
}

void Md2AssetViewer::mouseClicked(const MouseEvent& mouseEvent)
{
    if ( mouseInteractionTechniques.processMouseClickedEvent(mouseEvent) ) {
        repaint();
    }
    if ( orbiter.processMouseClickedEvent(mouseEvent) ) {
        repaint();
    }
}

void Md2AssetViewer::mouseMoved(const MouseEvent& mouseEvent)
{
    if ( mouseInteractionTechniques.processMouseMovedEvent(mouseEvent) ) {
        repaint();
    }
    if ( orbiter.processMouseMovedEvent(mouseEvent) ) {
        repaint();
    }
}

void Md2AssetViewer::mouseDragged(const MouseEvent& mouseEvent)
{
    if ( mouseInteractionTechniques.processMouseDraggedEvent(mouseEvent) ) {
        repaint();
    }
    if ( orbiter.processMouseDraggedEvent(mouseEvent) ) {
        repaint();
    }
}

void Md2AssetViewer::mouseWheelMoved(const MouseEvent& mouseEvent)
{
    if ( mouseInteractionTechniques.processMouseWheelEvent(mouseEvent) ) {
        repaint();
    }
    if ( orbiter.processMouseWheelEvent(mouseEvent) ) {
        repaint();
    }
}

//= Keys ====================================================================

void Md2AssetViewer::keyPressed(const KeyEvent& keyEvent)
{
    if ( keyEvent.getKeycode() == KeyEvent::KEY_ESC ) {
        return;
    }

    if ( keyboardInteractionTechniques.processKeyPressedEvent(keyEvent) ) {
        repaint();
    }
    bool redirectToCamera = !(KeyboardInteractionTechniques::isMovementKey(keyEvent) &&
        model.selectedObject >= 0);
    if ( redirectToCamera && orbiter.processKeyPressedEvent(keyEvent) ) {
        repaint();
    }
    if ( qualityController.processKeyPressedEvent(keyEvent) ) {
        repaint();
    }
}

void Md2AssetViewer::keyReleased(const KeyEvent& keyEvent)
{
    if ( keyboardInteractionTechniques.processKeyReleasedEvent(keyEvent) ) {
        repaint();
    }
    if ( orbiter.processKeyReleasedEvent(keyEvent) ) {
        repaint();
    }
    if ( qualityController.processKeyReleasedEvent(keyEvent) ) {
        repaint();
    }
}

void Md2AssetViewer::keyTyped(const KeyEvent& /*keyEvent*/)
{
}
