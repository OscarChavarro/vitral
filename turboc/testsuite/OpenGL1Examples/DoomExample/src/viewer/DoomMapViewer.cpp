#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "java/io/File.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/scene/doom/DoomBspLineSegmentElevation.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevation.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapWallPicker.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"
#include "vsdk/toolkit/media/doom/DoomPictureAnimationRange.h"
#include "vsdk/toolkit/physics/doom/DoomDemo.h"
#include "vsdk/toolkit/physics/doom/DoomPlayerMotion.h"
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
      qualityController(&quality), scene(NULL), things(), vertices(), lines(), sectors(), elevation(NULL),
      labelImageProvider(), elevationRenderer(&labelImageProvider), flatsRenderer(&labelImageProvider),
      nodes(&labelImageProvider), leaves(&labelImageProvider), segs(&labelImageProvider), reach(&labelImageProvider),
      blockGrid(&labelImageProvider),
      animationTic(0),
      qualityBeforePlan(), modeBeforePlan(GAME_MODE), planBeforePlan(PLAN_OF_VERTICES), hasBeforePlan(FALSE), planFramed(FALSE), drawn(FALSE), problem(), demo(NULL)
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
    delete elevation;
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

BOOLEAN DoomMapViewer::showMapNamed(const String& mapName, BOOLEAN keepsThePlan)
{
    const long index = indexOfMap(mapName);

    problem = "";
    if ( index < 0 ) {
        return FALSE;
    }
    if ( index != current && demo == NULL ) {
        const BOOLEAN hadBeforePlan = hasBeforePlan;
        const long modeBefore = modeBeforePlan;
        const long planBefore = planBeforePlan;
        RendererConfiguration qualityBefore;
        RendererConfiguration qualityNow;
        qualityBefore.cloneFrom(qualityBeforePlan);
        qualityNow.cloneFrom(quality);
        if ( show(index) && keepsThePlan && hadBeforePlan ) {
            hasBeforePlan = TRUE;
            qualityBeforePlan.cloneFrom(qualityBefore);
            modeBeforePlan = modeBefore;
            planBeforePlan = planBefore;
            quality.cloneFrom(qualityNow);
        }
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
        leaveThePlan();
        return FALSE;
    }
    if ( vertices.isSelected(vertex) ) {
        return TRUE;
    }
    lines.unselectAll();
    sectors.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    forgetTheElevation();
    segs.unselectAll();
    reach.unselectAll();
    blockGrid.unselectAll();
    enterThePlan(PLAN_OF_VERTICES);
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
        leaveThePlan();
        return FALSE;
    }
    if ( lines.isLineSelected(line) ) {
        return TRUE;
    }
    vertices.unselectAllVertices();
    sectors.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    enterThePlan(PLAN_OF_LINES);
    forgetTheElevation();
    segs.unselectAll();
    reach.unselectAll();
    blockGrid.unselectAll();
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
    if ( !lines.hasLineSelection() || mode != FREE_MODE ) {
        return -1;
    }
    return lines.pickLine(&camera, *scene, x, y);
}

BOOLEAN DoomMapViewer::selectLineSides(const String& mapName, long lineSide)
{
    if ( indexOfMap(mapName) != current || demo != NULL || lineSide >= scene->getMap().getLineSides().size() ) {
        leaveThePlan();
        return FALSE;
    }
    if ( lines.isLineSideSelected(lineSide) ) {
        return TRUE;
    }
    vertices.unselectAllVertices();
    sectors.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    const BOOLEAN staysAtTheEyes = !enterThePlan(PLAN_OF_LINE_SIDES) && mode == GAME_MODE;
    forgetTheElevation();
    segs.unselectAll();
    reach.unselectAll();
    blockGrid.unselectAll();
    if ( lineSide < 0 ) {
        lines.selectAllLineSides();
    }
    else {
        lines.selectLineSide(lineSide);
        elevation = DoomLineSideElevation::ofLineSide(scene->getMap(), scene->getMedia(), lineSide);
    }
    if ( !lines.hasSelection() ) {
        leaveThePlan();
        return FALSE;
    }
    if ( !staysAtTheEyes ) {
        setMode(FREE_MODE);
    }
    return TRUE;
}

long DoomMapViewer::pickLineSideAt(double x, double y)
{
    if ( !lines.hasLineSideSelection() ) {
        return -1;
    }
    if ( mode == GAME_MODE ) {
        DoomMapWallPicker picker(scene->getMap(), scene->getMedia());
        return picker.pick(&camera, x, y);
    }
    return lines.pickLineSide(&camera, *scene, x, y);
}

BOOLEAN DoomMapViewer::selectSectors(const String& mapName, long sector)
{
    if ( indexOfMap(mapName) != current || demo != NULL || sector >= scene->getMap().getSectors().size() ) {
        leaveThePlan();
        return FALSE;
    }
    if ( sectors.isSelected(sector) ) {
        return TRUE;
    }
    vertices.unselectAllVertices();
    lines.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    forgetTheElevation();
    segs.unselectAll();
    reach.unselectAll();
    blockGrid.unselectAll();
    const BOOLEAN staysAtTheEyes = !enterThePlan(PLAN_OF_SECTORS) && mode == GAME_MODE;
    if ( sector < 0 ) {
        sectors.selectAllSectors();
    }
    else {
        sectors.selectSector(sector);
    }
    if ( !staysAtTheEyes ) {
        setMode(FREE_MODE);
    }
    return TRUE;
}

BOOLEAN DoomMapViewer::selectNodes(const String& mapName, long node)
{
    if ( indexOfMap(mapName) != current || demo != NULL || node >= scene->getMap().getNodes().size() ) {
        leaveThePlan();
        return FALSE;
    }
    if ( nodes.isSelected(node) ) {
        return TRUE;
    }
    vertices.unselectAllVertices();
    lines.unselectAll();
    sectors.unselectAll();
    leaves.unselectAll();
    forgetTheElevation();
    segs.unselectAll();
    reach.unselectAll();
    blockGrid.unselectAll();
    const BOOLEAN staysAtTheEyes = !enterThePlan(PLAN_OF_NODES) && mode == GAME_MODE;
    if ( node < 0 ) {
        nodes.selectAllNodes();
    }
    else {
        nodes.selectNode(node);
    }
    if ( !staysAtTheEyes ) {
        setMode(FREE_MODE);
    }
    return TRUE;
}

BOOLEAN DoomMapViewer::selectLeaves(const String& mapName, long leaf)
{
    if ( indexOfMap(mapName) != current || demo != NULL || leaf >= scene->getMap().getLeaves().size() ) {
        leaveThePlan();
        return FALSE;
    }
    if ( leaves.isSelected(leaf) ) {
        return TRUE;
    }
    vertices.unselectAllVertices();
    lines.unselectAll();
    sectors.unselectAll();
    nodes.unselectAll();
    forgetTheElevation();
    segs.unselectAll();
    reach.unselectAll();
    blockGrid.unselectAll();
    const BOOLEAN staysAtTheEyes = !enterThePlan(PLAN_OF_LEAVES) && mode == GAME_MODE;
    if ( leaf < 0 ) {
        leaves.selectAllLeaves();
    }
    else {
        leaves.selectLeaf(leaf);
    }
    if ( !staysAtTheEyes ) {
        setMode(FREE_MODE);
    }
    return TRUE;
}

long DoomMapViewer::pickLeafAt(double x, double y)
{
    if ( !leaves.hasSelection() ) {
        return -1;
    }
    return leaves.pick(&camera, x, y);
}

BOOLEAN DoomMapViewer::selectLineSegments(const String& mapName, long lineSegment)
{
    if ( indexOfMap(mapName) != current || demo != NULL ||
         lineSegment >= scene->getMap().getLineSegments().size() ) {
        leaveThePlan();
        return FALSE;
    }
    if ( segs.isSelected(lineSegment) ) {
        return TRUE;
    }
    vertices.unselectAllVertices();
    lines.unselectAll();
    sectors.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    forgetTheElevation();
    reach.unselectAll();
    blockGrid.unselectAll();
    const BOOLEAN staysAtTheEyes = !enterThePlan(PLAN_OF_LINE_SEGMENTS) && mode == GAME_MODE;
    if ( lineSegment < 0 ) {
        segs.selectAllLineSegments();
    }
    else {
        segs.selectLineSegment(lineSegment);
    }
    if ( !segs.hasSelection() ) {
        leaveThePlan();
        return FALSE;
    }
    if ( !staysAtTheEyes ) {
        setMode(FREE_MODE);
    }
    return TRUE;
}

BOOLEAN DoomMapViewer::selectSectorReach(const String& mapName, long from, long to)
{
    if ( indexOfMap(mapName) != current || demo != NULL ) {
        leaveThePlan();
        return FALSE;
    }
    if ( reach.isSelected(from, to) ) {
        return TRUE;
    }
    blockGrid.unselectAll();
    vertices.unselectAllVertices();
    lines.unselectAll();
    sectors.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    forgetTheElevation();
    segs.unselectAll();
    const BOOLEAN staysAtTheEyes = !enterThePlan(PLAN_OF_SECTOR_REACH) && mode == GAME_MODE;
    if ( from < 0 || to < 0 ) {
        reach.selectTable();
    }
    else {
        reach.selectPair(from, to);
    }
    if ( !staysAtTheEyes ) {
        setMode(FREE_MODE);
    }
    return TRUE;
}

BOOLEAN DoomMapViewer::selectBlockGrid(const String& mapName, long block, long list, long word)
{
    if ( indexOfMap(mapName) != current || demo != NULL ) {
        leaveThePlan();
        return FALSE;
    }
    if ( blockGrid.isSelected(block, list, word) ) {
        return TRUE;
    }
    vertices.unselectAllVertices();
    lines.unselectAll();
    sectors.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    forgetTheElevation();
    segs.unselectAll();
    reach.unselectAll();
    const BOOLEAN staysAtTheEyes = !enterThePlan(PLAN_OF_BLOCK_GRID) && mode == GAME_MODE;
    blockGrid.select(block, list, word);
    if ( !staysAtTheEyes ) {
        setMode(FREE_MODE);
    }
    return TRUE;
}

long DoomMapViewer::pickLineSegmentAt(double x, double y)
{
    if ( !segs.hasSelection() ) {
        return -1;
    }
    return segs.pick(&camera, *scene, x, y, mode == GAME_MODE);
}

long DoomMapViewer::pickSectorAt(double x, double y)
{
    if ( !sectors.hasSelection() ) {
        return -1;
    }
    return sectors.pick(&camera, x, y);
}

void DoomMapViewer::unselectAllLines()
{
    if ( lines.hasLineSelection() ) {
        leaveThePlan();
    }
}

void DoomMapViewer::unselectAllLineSides()
{
    if ( lines.hasLineSideSelection() ) {
        leaveThePlan();
    }
}

void DoomMapViewer::unselectAllSectors()
{
    if ( sectors.hasSelection() ) {
        leaveThePlan();
    }
}

void DoomMapViewer::unselectAllNodes()
{
    if ( nodes.hasSelection() ) {
        leaveThePlan();
    }
}

void DoomMapViewer::unselectAllLeaves()
{
    if ( leaves.hasSelection() ) {
        leaveThePlan();
    }
}

void DoomMapViewer::unselectAllLineSegments()
{
    if ( segs.hasSelection() ) {
        leaveThePlan();
    }
}

void DoomMapViewer::unselectAllSectorReach()
{
    if ( reach.hasSelection() ) {
        leaveThePlan();
    }
}

void DoomMapViewer::unselectAllBlockGrid()
{
    if ( blockGrid.hasSelection() ) {
        leaveThePlan();
    }
}

void DoomMapViewer::forgetTheElevation()
{
    delete elevation;
    elevation = NULL;
}

BOOLEAN DoomMapViewer::isInThePlan() const
{
    return vertices.hasSelection() || lines.hasSelection() || sectors.hasSelection() || nodes.hasSelection() ||
           leaves.hasSelection() || segs.hasSelection() || reach.hasSelection() || blockGrid.hasSelection();
}

BOOLEAN DoomMapViewer::enterThePlan(long plan)
{
    if ( hasBeforePlan && planBeforePlan == plan ) {
        return FALSE;
    }
    if ( !hasBeforePlan ) {
        qualityBeforePlan.cloneFrom(quality);
        modeBeforePlan = mode;
        hasBeforePlan = TRUE;
    }
    planBeforePlan = plan;
    quality.setPoints(plan == PLAN_OF_VERTICES || plan == PLAN_OF_LINES);
    quality.setWires(plan == PLAN_OF_LINES || plan == PLAN_OF_SECTORS || plan == PLAN_OF_NODES ||
                     plan == PLAN_OF_LEAVES || plan == PLAN_OF_LINE_SEGMENTS || plan == PLAN_OF_SECTOR_REACH ||
                     plan == PLAN_OF_BLOCK_GRID);
    quality.setSurfaces(plan == PLAN_OF_LINE_SIDES);
    quality.setBoundingVolume(FALSE);
    quality.setNormals(FALSE);
    quality.setTrianglesNormals(FALSE);
    quality.setSelectionCorners(FALSE);
    return TRUE;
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
    lines.unselectAll();
    sectors.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    forgetTheElevation();
    segs.unselectAll();
    reach.unselectAll();
    blockGrid.unselectAll();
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

BOOLEAN DoomMapViewer::isDemoPlaying() const
{
    return demo != NULL && !demo->paused && !demo->playback.isFinished();
}

double DoomMapViewer::getDemoSeconds() const
{
    return demo == NULL ? 0.0 : (double)demo->playback.getTic() / DoomPlayerMotion::TICS_PER_SECOND;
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
        // C++ port note: the copy of the sky of the HUD of the flats goes with the media of the scene
        flatsRenderer.disposeGlResources();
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
    sectors.setMap(next->getMap(), next->getMedia(), next->getRenderer().getImages());
    nodes.setMap(next->getMap(), next->getMedia(), next->getRenderer().getImages());
    leaves.setMap(next->getMap(), next->getMedia(), next->getRenderer().getImages());
    segs.setMap(next->getMap(), next->getMedia(), next->getRenderer().getImages());
    reach.setMap(next->getMap(), next->getMedia(), next->getRenderer().getImages());
    blockGrid.setMap(next->getMap());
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
the plan view of the selected elements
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
        else if ( sectors.hasSelection() ) {
            sectors.lookFromAbove(&camera, minimum, maximum);
        }
        else if ( nodes.hasSelection() ) {
            nodes.lookFromAbove(&camera, minimum, maximum);
        }
        else if ( leaves.hasSelection() ) {
            leaves.lookFromAbove(&camera, minimum, maximum);
        }
        else if ( segs.hasSelection() ) {
            segs.lookFromAbove(&camera, minimum, maximum);
        }
        else if ( reach.hasSelection() ) {
            reach.lookFromAbove(&camera, minimum, maximum);
        }
        else if ( blockGrid.hasSelection() ) {
            blockGrid.lookFromAbove(&camera, minimum, maximum);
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

BOOLEAN DoomMapViewer::isAnimated() const
{
    return isWalking() || hasScrollingImages() || hasAnimatedImages();
}

BOOLEAN DoomMapViewer::isFrameDue(double currentTime) const
{
    if ( isWalking() ) {
        return TRUE;
    }
    const long tic = ticOf(currentTime);
    if ( hasScrollingImages() ) {
        return tic != animationTic;
    }
    const long ticsPerFrame = DoomPictureAnimationRange::TICS_PER_FRAME;
    return hasAnimatedImages() && tic / ticsPerFrame != animationTic / ticsPerFrame;
}

long DoomMapViewer::ticOf(double currentTime)
{
    return (long)Math::floor(currentTime * DoomPlayerMotion::TICS_PER_SECOND);
}

BOOLEAN DoomMapViewer::isWalking() const
{
    return mode == GAME_MODE || demo != NULL;
}

BOOLEAN DoomMapViewer::showsImages() const
{
    return quality.isSurfacesSet() && quality.isTextureSet();
}

const ArrayList<DoomLineSideElevationPart>* DoomMapViewer::partsOfTheHud() const
{
    if ( elevation != NULL ) {
        return &elevation->getParts();
    }
    const DoomBspLineSegmentElevation* lineSegment = segs.getElevation();
    return lineSegment == NULL ? (const ArrayList<DoomLineSideElevationPart>*)NULL :
                                 &lineSegment->getSide().getParts();
}

BOOLEAN DoomMapViewer::hasScrollingImages() const
{
    long i;

    if ( showsImages() && scene->getRenderer().hasScrollingWalls() ) {
        return TRUE;
    }
    if ( sectors.hasScrollingSurfaces() || nodes.hasScrollingSurfaces() || leaves.hasScrollingSurfaces() ||
         segs.hasScrollingSurfaces() || reach.hasScrollingSurfaces() ) {
        return TRUE;
    }
    const ArrayList<DoomLineSideElevationPart>* parts = partsOfTheHud();
    for ( i = 0; parts != NULL && i < parts->size(); i++ ) {
        if ( parts->get(i).isScrolling() ) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOLEAN DoomMapViewer::hasAnimatedImages() const
{
    long i;
    const DoomMapMedia& media = scene->getMedia();

    if ( (showsImages() && media.getAnimations().size() > 0) || sectors.hasAnimatedImages() ||
         nodes.hasAnimatedImages() || leaves.hasAnimatedImages() || segs.hasAnimatedImages() ||
         reach.hasAnimatedImages() ) {
        return TRUE;
    }
    const ArrayList<DoomLineSideElevationPart>* parts = partsOfTheHud();
    for ( i = 0; parts != NULL && i < parts->size(); i++ ) {
        if ( media.findAnimation(parts->get(i).getImage(), FALSE) != NULL ) {
            return TRUE;
        }
    }
    const DoomSector* sector = sectors.getSelectedSector();
    return sector != NULL && (media.findAnimation(sector->getFloorFlat(), TRUE) != NULL ||
                              media.findAnimation(sector->getCeilingFlat(), TRUE) != NULL);
}

void DoomMapViewer::tick(double currentTime)
{
    animationTic = ticOf(currentTime);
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
    scene->getRenderer().setAnimationTic(animationTic);
    const BOOLEAN freeMode = mode == FREE_MODE;
    if ( isInThePlan() ) {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        if ( sectors.drawsTheMap() ) {
            sectors.draw(&camera, &quality, animationTic);
        }
        else if ( nodes.drawsTheMap() ) {
            nodes.drawMap(&camera, &quality, animationTic);
        }
        else if ( leaves.drawsTheMap() ) {
            leaves.drawMap(&camera, &quality, animationTic);
        }
        else if ( segs.drawsTheMap() ) {
            segs.drawMap(&camera, &quality, animationTic);
        }
        else if ( reach.drawsTheMap() ) {
            reach.drawMap(&camera, &quality, animationTic);
        }
        else {
            scene->drawWithoutSky(&camera, &quality);
        }
        vertices.draw(&camera, freeMode);
        lines.draw(&camera, freeMode);
        nodes.draw(&camera);
        leaves.draw(&camera);
        segs.draw(&camera, freeMode);
        reach.draw(&camera);
        reach.drawHud((int)camera.getViewportXSize(), (int)camera.getViewportYSize());
        blockGrid.draw(&camera);
        blockGrid.drawHud((int)camera.getViewportXSize(), (int)camera.getViewportYSize());
        segs.drawHud(scene->getRenderer().getImages(), animationTic, (int)camera.getViewportXSize(),
                     (int)camera.getViewportYSize());
        if ( elevation != NULL ) {
            elevationRenderer.draw(*elevation, scene->getRenderer().getImages(), animationTic,
                                   (int)camera.getViewportXSize(), (int)camera.getViewportYSize());
        }
        const DoomSector* sector = sectors.getSelectedSector();
        if ( sector != NULL ) {
            flatsRenderer.draw(*sector, scene->getMap().getSkyBackground(), scene->getMedia(),
                               scene->getRenderer().getImages(), animationTic, (int)camera.getViewportXSize(),
                               (int)camera.getViewportYSize());
        }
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
        sectors.dispose();
        nodes.dispose();
        leaves.dispose();
        segs.dispose();
        reach.dispose();
        blockGrid.dispose();
        elevationRenderer.disposeGlResources();
        flatsRenderer.disposeGlResources();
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
    switch ( keyEvent.getKeycode() ) {
      case KeyEvent::KEY_PAGEDOWN:
        shown = show((current + 1) % ((long)(maps.size())));
        break;
      case KeyEvent::KEY_PAGEUP:
        shown = show((current + ((long)(maps.size())) - 1) % ((long)(maps.size())));
        break;
      case KeyEvent::KEY_2:
        // Shift-2: the next map, none after the last one
        if ( (keyEvent.getModifierMask() & KeyEvent::MASK_SHIFT) == 0 ) {
            activeController().processKeyPressedEvent(keyEvent);
        }
        else if ( current + 1 < ((long)(maps.size())) ) {
            shown = show(current + 1);
        }
        break;
      case KeyEvent::KEY_1:
        // Shift-1: the previous map, none before the first one
        if ( (keyEvent.getModifierMask() & KeyEvent::MASK_SHIFT) == 0 ) {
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
    switch ( keyEvent.getKeycode() ) {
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
