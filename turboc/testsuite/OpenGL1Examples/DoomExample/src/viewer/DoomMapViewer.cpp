#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "java/io/File.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"
#include "vsdk/toolkit/physics/doom/DoomSceneWalker.h"
#include "viewer/DoomMapScene.h"
#include "viewer/DoomMapViewer.h"

const double DoomMapViewer::CAMERA_STEP = 32.0;
const double DoomMapViewer::GAME_FIELD_OF_VIEW = 64.0107;

DoomMapViewer::DoomMapViewer(const String &wadPath,
                             const String &mapName, const String &inSkyFlat,
                             const String &inSkyTexture)
    : wadName(File(wadPath).getName()), wad(NULL), directory(),
      maps(), skyFlat(inSkyFlat), skyTexture(inSkyTexture), current(0),
      mode(GAME_MODE), camera(), controller(&camera), walker(NULL), gameController(NULL), quality(),
      qualityController(&quality), scene(NULL), arrow(), drawn(FALSE), problem()
{
    long first = 0;
    long i;

    // C++ port note: a failure leaves its message in `problem` (the
    // IOException of the cpp port) and returns, with the WAD file closed
    wad = FilePersistenceElement::open(wadPath.c_str(),
        FilePersistenceElement::OPEN_READ);
    if ( wad == NULL ) {
        problem = wadPath;
        problem += " (No such file or directory)";
        return;
    }
    if ( WadArchivePersistence::importDirectory(*wad, &directory, &problem) ) {
        maps = DoomMapPersistence::findMaps(directory);
        if ( maps.size() == 0 ) {
            problem = wadPath;
            problem += " has no maps";
        }
    }
    if ( problem.isEmpty() && !mapName.isEmpty() ) {
        first = -1;
        for ( i = 0; i < maps.size(); i++ ) {
            if ( directory.getLump(maps.get(i)).getName().equalsIgnoreCase(mapName) ) {
                first = i;
            }
        }
        if ( first < 0 ) {
            problem = wadPath;
            problem += " has no map ";
            problem += mapName;
        }
    }
    if ( problem.isEmpty() ) {
        controller.setDeltaMovement(CAMERA_STEP);
        quality.setShadingType(RendererConfiguration::SHADING_TYPE_NOLIGHT);
        quality.setSurfaces(TRUE);
        quality.setWires(FALSE);
        quality.setTexture(TRUE);
        show(first);
    }
    if ( !problem.isEmpty() ) {
        delete gameController;
        delete walker;
        delete scene;
        gameController = NULL;
        walker = NULL;
        scene = NULL;
        wad->close();
        delete wad;
        wad = NULL;
    }
}

DoomMapViewer::~DoomMapViewer()
{
    delete gameController;
    delete walker;
    delete scene;
    if ( wad != NULL ) {
        wad->close();
        delete wad;
    }
}

String DoomMapViewer::getTitle() const
{
    // C++ port note: one String temporary per statement (gcc 2.7.2)
    String title("DoomExample - ");

    title += wadName;
    title += " - ";
    title += directory.getLump(maps.get(current)).getName();
    title += " (";
    title += String::valueOf(((long)(current + 1)));
    title += " of ";
    title += String::valueOf(((long)(maps.size())));
    title += "), ";
    title += String::valueOf(((long)(scene->getRenderer().getTriangleCount())));
    title += " triangles";
    return title;
}

String DoomMapViewer::skyTextureOf(const String& mapName)
{
    const String name = mapName.toUpperCase();
    if ( name.length() == 4 && name.charAt(0) == 'E' && name.charAt(2) == 'M' &&
         name.charAt(1) >= '1' && name.charAt(1) <= '9' ) {
        String sky("SKY");

        sky += name.substring(1, 2);
        return sky;
    }
    if ( name.length() == 5 && name.startsWith("MAP") ) {
        const long number = (name.charAt(3) - '0') * 10 + (name.charAt(4) - '0');
        const char *sky = number <= 11 ? "SKY1" : (number <= 20 ? "SKY2" : "SKY3");

        return String(sky);
    }
    return String("SKY1");
}

void DoomMapViewer::setMode(long inMode)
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
Reads a map and its images and builds its scene; the scene of the previous map
leaves the GPU, so a context must be current once a map was drawn
*/
BOOLEAN DoomMapViewer::show(long index)
{
    const String name = directory.getLump(maps.get(index)).getName();
    // C++ port note: no String temporaries in a conditional (gcc 2.7.2)
    String texture = skyTexture;
    if ( texture.isEmpty() ) {
        texture = skyTextureOf(name);
    }
    const DoomSkyBackground sky(skyFlat, texture);
    DoomMap map;
    ArrayList<DoomMapThing> things;
    DoomMapMedia *media = NULL;

    // C++ port note: a map that can not be read leaves its message in
    // `problem` (the IOException of the cpp port), and the scene shown stays
    problem = "";
    if ( !DoomMapPersistence::importMap(*wad, directory, maps.get(index), sky, &map, &problem) ||
         !DoomMapPersistence::importMapThings(*wad, directory, maps.get(index), &things, &problem) ) {
        return FALSE;
    }
    media = DoomMapMediaPersistence::importMedia(*wad, directory, map, &problem);
    if ( media == NULL ) {
        return FALSE;
    }
    DoomMapScene *next = new DoomMapScene(map, things, media, &camera);
    if ( drawn ) {
        scene->dispose();
        drawn = FALSE;
    }
    delete scene;
    scene = next;
    current = index;
    startThePlayer();
    if ( mode == GAME_MODE ) {
        lookAsThePlayer();
    }
    else {
        lookAtTheWholeMap();
    }
    return TRUE;
}

/**
Puts the player that walks on the map of the scene at its start
*/
void DoomMapViewer::startThePlayer()
{
    delete gameController;
    delete walker;
    gameController = NULL;
    walker = new DoomSceneWalker(scene->getMap(), scene->getThings());
}

/**
Puts the camera south of the map and over it, looking at its center
*/
void DoomMapViewer::lookAtTheWholeMap()
{
    delete gameController;
    gameController = NULL;
    const Vector3Dd& minimum = scene->getRenderer().getMinimum();
    const Vector3Dd& maximum = scene->getRenderer().getMaximum();
    const Vector3Dd center = minimum.add(maximum).multiply(0.5);
    const Vector3Dd size = maximum.subtract(minimum);
    const double extent = size.x() > size.y() ? size.x() : size.y();
    camera.setUpDirect(Vector3Dd(0, 0, 1));
    camera.setPosition(center.add(Vector3Dd(0, -0.6 * extent, 0.8 * extent)));
    camera.setFocusedPositionMaintainingOrthogonality(center);
    camera.setFov(60.0);
    camera.setNearPlaneDistance(4.0);
    camera.setFarPlaneDistance(4.0 * extent + 1000.0);
}

/**
Puts the camera at the eyes of the player of the map, where it is (at the start
of the first player when the map was just shown)
*/
void DoomMapViewer::lookAsThePlayer()
{
    const Vector3Dd& minimum = scene->getRenderer().getMinimum();
    const Vector3Dd &maximum = scene->getRenderer().getMaximum();
    const Vector3Dd size = maximum.subtract(minimum);
    const double extent = size.x() > size.y() ? size.x() : size.y();
    camera.setFov(GAME_FIELD_OF_VIEW);
    camera.setNearPlaneDistance(1.0);
    camera.setFarPlaneDistance(2.0 * extent + 1000.0);
    delete gameController;
    gameController = new CameraControllerWalker(&camera, walker);
}

CameraController& DoomMapViewer::activeController()
{
    if ( gameController != NULL ) {
        return *gameController;
    }
    return controller;
}

void DoomMapViewer::tick(double currentTime)
{
    if ( gameController != NULL ) {
        gameController->tick(currentTime);
    }
}

void DoomMapViewer::display()
{
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.45f, 0.6f, 0.85f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    scene->draw(&camera, &quality);
    if ( mode == FREE_MODE ) {
        arrow.draw(&camera, walker->getMotion());
    }
    drawn = TRUE;
}

void DoomMapViewer::reshape(long width, long height)
{
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
    camera.updateViewportResize((int)width, (int)height);
}

void DoomMapViewer::dispose()
{
    if ( drawn ) {
        scene->dispose();
        arrow.dispose();
        drawn = FALSE;
    }
}

BOOLEAN DoomMapViewer::keyPressed(const KeyEvent& keyEvent)
{
    BOOLEAN shown = TRUE;

    if ( qualityController.processKeyPressedEvent(keyEvent) ) {
        return TRUE;
    }
    switch ( keyEvent.keycode ) {
      case KeyEvent::KEY_PAGEDOWN:
        shown = show((current + 1) % ((long)(maps.size())));
        break;
      case KeyEvent::KEY_PAGEUP:
        shown = show((current + ((long)(maps.size())) - 1) % ((long)(maps.size())));
        break;
      case KeyEvent::KEY_2:
        // Shift-2: the next map, none after the last one
        if ( (keyEvent.modifierMask & KeyEvent::MASK_SHIFT) == 0 ) {
            activeController().processKeyPressedEvent(keyEvent);
        }
        else if ( current + 1 < ((long)(maps.size())) ) {
            shown = show(current + 1);
        }
        break;
      case KeyEvent::KEY_1:
        // Shift-1: the previous map, none before the first one
        if ( (keyEvent.modifierMask & KeyEvent::MASK_SHIFT) == 0 ) {
            activeController().processKeyPressedEvent(keyEvent);
        }
        else if ( current > 0 ) {
            shown = show(current - 1);
        }
        break;
      case KeyEvent::KEY_HOME:
        if ( mode == GAME_MODE ) {
            startThePlayer();
            lookAsThePlayer();
        }
        else {
            lookAtTheWholeMap();
        }
        break;
      case KeyEvent::KEY_TAB:
        setMode(mode == GAME_MODE ? FREE_MODE : GAME_MODE);
        break;
      default:
        activeController().processKeyPressedEvent(keyEvent);
        break;
    }
    return shown;
}

void DoomMapViewer::keyReleased(const KeyEvent& keyEvent)
{
    activeController().processKeyReleasedEvent(keyEvent);
}

void DoomMapViewer::mousePressed(const MouseEvent& mouseEvent)
{
    activeController().processMousePressedEvent(mouseEvent);
}

void DoomMapViewer::mouseReleased(const MouseEvent& mouseEvent)
{
    activeController().processMouseReleasedEvent(mouseEvent);
}

void DoomMapViewer::mouseClicked(const MouseEvent& mouseEvent)
{
    activeController().processMouseClickedEvent(mouseEvent);
}

void DoomMapViewer::mouseMoved(const MouseEvent& mouseEvent)
{
    activeController().processMouseMovedEvent(mouseEvent);
}

void DoomMapViewer::mouseDragged(const MouseEvent& mouseEvent)
{
    activeController().processMouseDraggedEvent(mouseEvent);
}

void DoomMapViewer::mouseWheelMoved(const MouseEvent& mouseEvent)
{
    activeController().processMouseWheelEvent(mouseEvent);
}
