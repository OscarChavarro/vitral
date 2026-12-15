#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "java/io/File.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"
#include "vsdk/toolkit/physics/doom/DoomDemo.h"
#include "vsdk/toolkit/physics/doom/DoomSceneWalker.h"
#include "viewer/DoomMapScene.h"
#include "viewer/DoomMapViewer.h"

const double DoomMapViewer::CAMERA_STEP = 32.0;
const double DoomMapViewer::GAME_FIELD_OF_VIEW = 64.0107;

DoomMapViewer::PlayingDemo::PlayingDemo(const String& inName, const DoomDemo* inDemo, long inPreviousMode)
    : name(inName), playback(inDemo), eyes(), player(NULL), previousMode(inPreviousMode),
      paused(FALSE)
{
}

DoomMapViewer::PlayingDemo::~PlayingDemo()
{
    delete player;
}

DoomMapViewer::DoomMapViewer(const String &wadPath,
                             const String &mapName, const String &inSkyFlat,
                             const String &inSkyTexture)
    : wadName(File(wadPath).getName()), wad(NULL), directory(),
      maps(), skyFlat(inSkyFlat), skyTexture(inSkyTexture), current(0),
      mode(GAME_MODE), camera(), controller(&camera), walker(NULL), gameController(NULL), quality(),
      qualityController(&quality), scene(NULL), things(), vertices(), lines(), qualityBeforePlan(),
      modeBeforePlan(GAME_MODE), hasBeforePlan(FALSE), planFramed(FALSE), drawn(FALSE), problem(), demo(NULL)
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
    releaseGameController();
    delete demo;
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
    if ( demo != NULL ) {
        title += " - ";
        title += demo->name;
        title += ", tic ";
        title += String::valueOf(demo->playback.getTic());
        title += " of ";
        title += String::valueOf(demo->playback.getDemo()->getTicCount());
        if ( demo->paused ) {
            title += " (paused)";
        }
    }
    return title;
}

BOOLEAN DoomMapViewer::playDemo(const String& name, const DoomDemo* inDemo, long firstTic)
{
    leaveThePlan();

    const String mapName = inDemo->getMapName(hasEpisodes());
    const long index = indexOfMap(mapName);
    const long previousMode = demo == NULL ? mode : demo->previousMode;
    const long newMode = demo == NULL ? (long)GAME_MODE : mode;
    long tic;

    problem = "";
    if ( index < 0 ) {
        problem = wadName;
        problem += " has no map ";
        problem += mapName;
        return FALSE;
    }
    releaseGameController();
    delete demo;
    demo = NULL;
    mode = newMode;
    if ( index == current ) {
        startThePlayer();
    }
    else if ( !show(index) ) {
        setMode(previousMode);
        return FALSE;
    }
    PlayingDemo* playing = new PlayingDemo(name, inDemo, previousMode);
    for ( tic = 0; tic < firstTic; tic++ ) {
        const WalkCommand* command = playing->playback.nextCommand();
        if ( command == NULL ) {
            break;
        }
        walker->tic(*command);
    }
    playing->player = new CameraControllerWalker(&playing->eyes, walker);
    playing->player->setCommandSource(&playing->playback);
    demo = playing;
    if ( mode == GAME_MODE ) {
        lookAsThePlayer();
    }
    return TRUE;
}

BOOLEAN DoomMapViewer::pauseDemoAt(const String& name, const DoomDemo* inDemo, long tics)
{
    if ( demo == NULL || !demo->name.equals(name) || tics < demo->playback.getTic() ) {
        if ( !playDemo(name, inDemo, tics) ) {
            return FALSE;
        }
    }
    else {
        while ( demo->playback.getTic() < tics ) {
            const WalkCommand* command = demo->playback.nextCommand();
            if ( command == NULL ) {
                break;
            }
            walker->tic(*command);
        }
    }
    demo->paused = TRUE;
    demo->player->setCamera(mode == GAME_MODE ? &camera : &demo->eyes);
    return TRUE;
}

BOOLEAN DoomMapViewer::showMapNamed(const String& mapName)
{
    const long index = indexOfMap(mapName);

    problem = "";
    if ( index < 0 ) {
        return FALSE;
    }
    if ( index != current && demo == NULL ) {
        show(index);
    }
    return TRUE;
}

BOOLEAN DoomMapViewer::selectThings(const String& mapName, long thing)
{
    if ( indexOfMap(mapName) != current ) {
        things.unselectAllThings();
        return FALSE;
    }
    if ( thing < 0 ) {
        things.selectAllThings();
    }
    else {
        things.selectThing(thing);
    }
    return TRUE;
}

void DoomMapViewer::unselectAllThings()
{
    things.unselectAllThings();
}

BOOLEAN DoomMapViewer::selectVertices(const String& mapName, long vertex)
{
    if ( indexOfMap(mapName) != current || demo != NULL || vertex >= scene->getMap().getVertices().size() ) {
        unselectAllVertices();
        return FALSE;
    }
    if ( vertices.isSelected(vertex) ) {
        return TRUE;
    }
    lines.unselectAllLines();
    enterThePlan(FALSE);
    if ( vertex < 0 ) {
        vertices.selectAllVertices();
    }
    else {
        vertices.selectVertex(vertex);
    }
    setMode(FREE_MODE);
    return TRUE;
}

long DoomMapViewer::pickVertexAt(double x, double y)
{
    if ( !vertices.hasSelection() || mode != FREE_MODE ) {
        return -1;
    }
    return vertices.pick(&camera, *scene, x, y);
}

const String& DoomMapViewer::getMapName() const
{
    return directory.getLump(maps.get(current)).getName();
}

void DoomMapViewer::unselectAllVertices()
{
    if ( vertices.hasSelection() ) {
        leaveThePlan();
    }
}

BOOLEAN DoomMapViewer::selectLines(const String& mapName, long line)
{
    if ( indexOfMap(mapName) != current || demo != NULL || line >= scene->getMap().getLines().size() ) {
        unselectAllLines();
        return FALSE;
    }
    if ( lines.isSelected(line) ) {
        return TRUE;
    }
    vertices.unselectAllVertices();
    enterThePlan(TRUE);
    if ( line < 0 ) {
        lines.selectAllLines();
    }
    else {
        lines.selectLine(line);
    }
    setMode(FREE_MODE);
    return TRUE;
}

long DoomMapViewer::pickLineAt(double x, double y)
{
    if ( !lines.hasSelection() || mode != FREE_MODE ) {
        return -1;
    }
    return lines.pick(&camera, *scene, x, y);
}

void DoomMapViewer::unselectAllLines()
{
    if ( lines.hasSelection() ) {
        leaveThePlan();
    }
}

BOOLEAN DoomMapViewer::isInThePlan() const
{
    return vertices.hasSelection() || lines.hasSelection();
}

void DoomMapViewer::enterThePlan(BOOLEAN withWires)
{
    if ( !hasBeforePlan ) {
        qualityBeforePlan.cloneFrom(quality);
        modeBeforePlan = mode;
        hasBeforePlan = TRUE;
    }
    quality.setPoints(TRUE);
    quality.setWires(withWires);
    quality.setSurfaces(FALSE);
    quality.setBoundingVolume(FALSE);
    quality.setNormals(FALSE);
    quality.setTrianglesNormals(FALSE);
    quality.setSelectionCorners(FALSE);
}

void DoomMapViewer::leaveThePlan()
{
    if ( forgetThePlan() ) {
        setMode(mode);
    }
}

BOOLEAN DoomMapViewer::forgetThePlan()
{
    if ( !hasBeforePlan ) {
        return FALSE;
    }
    hasBeforePlan = FALSE;
    vertices.unselectAllVertices();
    lines.unselectAllLines();
    quality.cloneFrom(qualityBeforePlan);
    mode = modeBeforePlan;
    return TRUE;
}

void DoomMapViewer::resumeDemo()
{
    CameraControllerWalker* previous;

    if ( demo == NULL || !demo->paused ) {
        return;
    }
    demo->paused = FALSE;
    previous = demo->player;
    demo->player = new CameraControllerWalker(mode == GAME_MODE ? &camera : &demo->eyes, walker);
    demo->player->setCommandSource(&demo->playback);
    if ( mode == GAME_MODE ) {
        gameController = demo->player;
    }
    delete previous;
}

BOOLEAN DoomMapViewer::isDemoPaused() const
{
    return demo != NULL && demo->paused;
}

void DoomMapViewer::stopDemo()
{
    long previousMode;

    if ( demo == NULL ) {
        return;
    }
    previousMode = demo->previousMode;
    releaseGameController();
    delete demo;
    demo = NULL;
    setMode(previousMode);
}

String DoomMapViewer::getDemoName() const
{
    if ( demo == NULL ) {
        return String();
    }
    return demo->name;
}

/**
Whether the maps of the WAD are named ExMy, the maps of the games of episodes
*/
BOOLEAN DoomMapViewer::hasEpisodes() const
{
    long i;

    for ( i = 0; i < maps.size(); i++ ) {
        const String& name = directory.getLump(maps.get(i)).getName();
        if ( name.length() == 4 && (name.charAt(0) == 'E' || name.charAt(0) == 'e') &&
             (name.charAt(2) == 'M' || name.charAt(2) == 'm') &&
             name.charAt(1) >= '0' && name.charAt(1) <= '9' &&
             name.charAt(3) >= '0' && name.charAt(3) <= '9' ) {
            return TRUE;
        }
    }
    return FALSE;
}

/**
The index of a map among the maps of the WAD, or -1
*/
long DoomMapViewer::indexOfMap(const String& mapName) const
{
    long i;

    for ( i = 0; i < maps.size(); i++ ) {
        if ( directory.getLump(maps.get(i)).getName().equalsIgnoreCase(mapName) ) {
            return i;
        }
    }
    return -1;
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
    forgetThePlan();
    this->things.setMap(next->getMap(), next->getThings());
    vertices.setMap(next->getMap());
    lines.setMap(next->getMap());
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
    releaseGameController();
    delete walker;
    walker = new DoomSceneWalker(scene->getMap(), scene->getThings());
}

/**
Puts the camera south of the map and over it, looking at its center, or in
the plan view of the selected vertices or lines
*/
void DoomMapViewer::lookAtTheWholeMap()
{
    releaseGameController();
    const Vector3Dd& minimum = scene->getRenderer().getMinimum();
    const Vector3Dd& maximum = scene->getRenderer().getMaximum();
    if ( isInThePlan() ) {
        if ( lines.hasSelection() ) {
            lines.lookFromAbove(&camera, minimum, maximum);
        }
        else {
            vertices.lookFromAbove(&camera, minimum, maximum);
        }
        planFramed = TRUE;
        return;
    }
    const Vector3Dd center = minimum.add(maximum).multiply(0.5);
    const Vector3Dd size = maximum.subtract(minimum);
    const double extent = size.x() > size.y() ? size.x() : size.y();
    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.setUpDirect(Vector3Dd(0, 0, 1));
    camera.setPosition(center.add(Vector3Dd(0, -0.6 * extent, 0.8 * extent)));
    camera.setFocusedPositionMaintainingOrthogonality(center);
    camera.setFov(60.0);
    camera.setNearPlaneDistance(4.0);
    camera.setFarPlaneDistance(4.0 * extent + 1000.0);
    if ( demo != NULL ) {
        demo->player->setCamera(&demo->eyes);
    }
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
    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.setFov(GAME_FIELD_OF_VIEW);
    camera.setNearPlaneDistance(1.0);
    camera.setFarPlaneDistance(2.0 * extent + 1000.0);
    releaseGameController();
    if ( demo != NULL ) {
        demo->player->setCamera(&camera);
        gameController = demo->player;
    }
    else {
        gameController = new CameraControllerWalker(&camera, walker);
    }
}

void DoomMapViewer::releaseGameController()
{
    if ( demo == NULL || gameController != demo->player ) {
        delete gameController;
    }
    gameController = NULL;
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
    if ( demo != NULL ) {
        if ( !demo->paused ) {
            demo->player->tick(currentTime);
        }
    }
    else if ( gameController != NULL ) {
        gameController->tick(currentTime);
    }
}

/**
Whether the events of the keys and the mouse are ignored: at the eyes of the
player of a demo
*/
BOOLEAN DoomMapViewer::isWatchingTheDemo() const
{
    return demo != NULL && mode == GAME_MODE;
}

void DoomMapViewer::display()
{
    glEnable(GL_DEPTH_TEST);
    const BOOLEAN freeMode = mode == FREE_MODE;
    if ( isInThePlan() ) {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        scene->drawWithoutSky(&camera, &quality);
        vertices.draw(&camera, freeMode);
        lines.draw(&camera, freeMode);
    }
    else {
        glClearColor(0.45f, 0.6f, 0.85f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        scene->draw(&camera, &quality);
        things.draw(&camera, freeMode ? &walker->getMotion() : (const DoomPlayerMotion *)NULL, freeMode);
    }
    drawn = TRUE;
}

void DoomMapViewer::reshape(long width, long height)
{
    const BOOLEAN resized = camera.getViewportXSize() != width || camera.getViewportYSize() != height;
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
    camera.updateViewportResize((int)width, (int)height);
    if ( resized && planFramed && isInThePlan() && mode == FREE_MODE ) {
        lookAtTheWholeMap();
    }
}

void DoomMapViewer::dispose()
{
    if ( drawn ) {
        scene->dispose();
        things.dispose();
        vertices.dispose();
        lines.dispose();
        drawn = FALSE;
    }
}

BOOLEAN DoomMapViewer::keyPressed(const KeyEvent& keyEvent)
{
    BOOLEAN shown = TRUE;

    if ( qualityController.processKeyPressedEvent(keyEvent) ) {
        return TRUE;
    }
    if ( demo != NULL ) {
        keyPressedInTheDemo(keyEvent);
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
        noteTheMove(activeController().processKeyPressedEvent(keyEvent));
        break;
    }
    return shown;
}

void DoomMapViewer::noteTheMove(BOOLEAN moved)
{
    if ( moved ) {
        planFramed = FALSE;
    }
}

/**
The keys while a demo plays: Tab changes the mode, and in the free mode the
camera flies and Home puts it over the map again; the maps do not change
*/
void DoomMapViewer::keyPressedInTheDemo(const KeyEvent& keyEvent)
{
    switch ( keyEvent.keycode ) {
      case KeyEvent::KEY_TAB:
        setMode(mode == GAME_MODE ? FREE_MODE : GAME_MODE);
        break;
      case KeyEvent::KEY_PAGEDOWN:
      case KeyEvent::KEY_PAGEUP:
        break;
      case KeyEvent::KEY_HOME:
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

void DoomMapViewer::keyReleased(const KeyEvent& keyEvent)
{
    if ( isWatchingTheDemo() ) {
        return;
    }
    activeController().processKeyReleasedEvent(keyEvent);
}

void DoomMapViewer::mousePressed(const MouseEvent& mouseEvent)
{
    if ( isWatchingTheDemo() ) {
        return;
    }
    activeController().processMousePressedEvent(mouseEvent);
}

void DoomMapViewer::mouseReleased(const MouseEvent& mouseEvent)
{
    if ( isWatchingTheDemo() ) {
        return;
    }
    activeController().processMouseReleasedEvent(mouseEvent);
}

void DoomMapViewer::mouseClicked(const MouseEvent& mouseEvent)
{
    if ( isWatchingTheDemo() ) {
        return;
    }
    activeController().processMouseClickedEvent(mouseEvent);
}

void DoomMapViewer::mouseMoved(const MouseEvent& mouseEvent)
{
    if ( isWatchingTheDemo() ) {
        return;
    }
    activeController().processMouseMovedEvent(mouseEvent);
}

void DoomMapViewer::mouseDragged(const MouseEvent& mouseEvent)
{
    if ( isWatchingTheDemo() ) {
        return;
    }
    noteTheMove(activeController().processMouseDraggedEvent(mouseEvent));
}

void DoomMapViewer::mouseWheelMoved(const MouseEvent& mouseEvent)
{
    if ( isWatchingTheDemo() ) {
        return;
    }
    noteTheMove(activeController().processMouseWheelEvent(mouseEvent));
}
