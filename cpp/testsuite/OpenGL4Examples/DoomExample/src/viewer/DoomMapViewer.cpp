#include <glad/gl.h>

#include "java/io/File.h"
#include "java/io/IOException.h"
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
const int DoomMapViewer::FREE_MODE;
const int DoomMapViewer::GAME_MODE;

DoomMapViewer::DoomMapViewer(const java::String &wadPath,
                             const java::String &mapName, const java::String &inSkyFlat,
                             const java::String &inSkyTexture)
    : wadName(java::File(wadPath).getName()), wad(nullptr), directory(),
      maps(), skyFlat(inSkyFlat), skyTexture(inSkyTexture), current(0),
      mode(GAME_MODE), camera(), controller(&camera), walker(nullptr), gameController(nullptr), quality(),
      qualityController(&quality), scene(nullptr), arrow(), drawn(false)
{
    wad = FilePersistenceElement::open(wadPath.c_str(),
        FilePersistenceElement::OPEN_READ);
    if ( wad == nullptr ) {
        throw java::IOException(wadPath + " (No such file or directory)");
    }
    try {
        directory = WadArchivePersistence::importDirectory(*wad);
        maps = DoomMapPersistence::findMaps(directory);
        if ( maps.size() == 0 ) {
            throw java::IOException(wadPath + " has no maps");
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
                throw java::IOException(wadPath + " has no map " + mapName);
            }
        }
        controller.setDeltaMovement(CAMERA_STEP);
        quality.setShadingType(RendererConfiguration::SHADING_TYPE_NOLIGHT);
        quality.setSurfaces(true);
        quality.setWires(false);
        quality.setTexture(true);
        show(first);
    }
    catch ( ... ) {
        delete gameController;
        delete walker;
        delete scene;
        gameController = nullptr;
        walker = nullptr;
        scene = nullptr;
        wad->close();
        delete wad;
        wad = nullptr;
        throw;
    }
}

DoomMapViewer::~DoomMapViewer()
{
    delete gameController;
    delete walker;
    delete scene;
    if ( wad != nullptr ) {
        wad->close();
        delete wad;
    }
}

java::String DoomMapViewer::getTitle() const
{
    return java::String("DoomExample - ") + wadName + " - " +
        directory.getLump(maps.get(current)).getName() + " (" +
        java::String::valueOf(static_cast<long>(current + 1)) + " of " +
        java::String::valueOf(static_cast<long>(maps.size())) + "), " +
        java::String::valueOf(static_cast<long>(scene->getRenderer().getTriangleCount())) +
        " triangles";
}

java::String DoomMapViewer::skyTextureOf(const java::String& mapName)
{
    const java::String name = mapName.toUpperCase();
    if ( name.length() == 4 && name.charAt(0) == 'E' && name.charAt(2) == 'M' &&
         name.charAt(1) >= '1' && name.charAt(1) <= '9' ) {
        return java::String("SKY") + name.substring(1, 2);
    }
    if ( name.length() == 5 && name.startsWith("MAP") ) {
        const int number = (name.charAt(3) - '0') * 10 + (name.charAt(4) - '0');
        return java::String(number <= 11 ? "SKY1" : (number <= 20 ? "SKY2" : "SKY3"));
    }
    return java::String("SKY1");
}

void DoomMapViewer::setMode(int inMode)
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
void DoomMapViewer::show(int index)
{
    const java::String name = directory.getLump(maps.get(index)).getName();
    const DoomSkyBackground sky(skyFlat, skyTexture.isEmpty() ? skyTextureOf(name) : skyTexture);
    const DoomMap map = DoomMapPersistence::importMap(*wad, directory,
        maps.get(index), sky);
    DoomMapScene *next = new DoomMapScene(map,
                                          DoomMapPersistence::importMapThings(*wad, directory, maps.get(index)),
                                          DoomMapMediaPersistence::importMedia(*wad, directory, map), &camera);
    if ( drawn ) {
        scene->dispose();
        drawn = false;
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
}

/**
Puts the player that walks on the map of the scene at its start
*/
void DoomMapViewer::startThePlayer()
{
    delete gameController;
    delete walker;
    gameController = nullptr;
    walker = new DoomSceneWalker(scene->getMap(), scene->getThings());
}

/**
Puts the camera south of the map and over it, looking at its center
*/
void DoomMapViewer::lookAtTheWholeMap()
{
    delete gameController;
    gameController = nullptr;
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
    if ( gameController != nullptr ) {
        return *gameController;
    }
    return controller;
}

void DoomMapViewer::tick(double currentTime)
{
    if ( gameController != nullptr ) {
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
    drawn = true;
}

void DoomMapViewer::reshape(int width, int height)
{
    glViewport(0, 0, width, height);
    camera.updateViewportResize(width, height);
}

void DoomMapViewer::dispose()
{
    if ( drawn ) {
        scene->dispose();
        arrow.dispose();
        drawn = false;
    }
}

void DoomMapViewer::keyPressed(const KeyEvent& keyEvent)
{
    if ( qualityController.processKeyPressedEvent(keyEvent) ) {
        return;
    }
    switch ( keyEvent.keycode ) {
      case KeyEvent::KEY_PAGEDOWN:
        show((current + 1) % static_cast<int>(maps.size()));
        break;
      case KeyEvent::KEY_PAGEUP:
        show((current + static_cast<int>(maps.size()) - 1) % static_cast<int>(maps.size()));
        break;
      case KeyEvent::KEY_2:
        // Shift-2: the next map, none after the last one
        if ( (keyEvent.modifierMask & KeyEvent::MASK_SHIFT) == 0 ) {
            activeController().processKeyPressedEvent(keyEvent);
        }
        else if ( current + 1 < static_cast<int>(maps.size()) ) {
            show(current + 1);
        }
        break;
      case KeyEvent::KEY_1:
        // Shift-1: the previous map, none before the first one
        if ( (keyEvent.modifierMask & KeyEvent::MASK_SHIFT) == 0 ) {
            activeController().processKeyPressedEvent(keyEvent);
        }
        else if ( current > 0 ) {
            show(current - 1);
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
