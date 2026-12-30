#include <glad/gl.h>

#include "java/io/File.h"
#include "java/io/IOException.h"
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
#include "vsdk/toolkit/physics/doom/DoomDemoPlayback.h"
#include "vsdk/toolkit/physics/doom/DoomPlayerMotion.h"
#include "vsdk/toolkit/physics/doom/DoomSceneWalker.h"
#include "viewer/DoomMapScene.h"
#include "viewer/DoomMapViewer.h"

const double DoomMapViewer::CAMERA_STEP = 32.0;
const double DoomMapViewer::GAME_FIELD_OF_VIEW = 64.0107;
const int DoomMapViewer::FREE_MODE;
const int DoomMapViewer::GAME_MODE;
const int DoomMapViewer::PLAN_OF_VERTICES;
const int DoomMapViewer::PLAN_OF_LINES;
const int DoomMapViewer::PLAN_OF_LINE_SIDES;
const int DoomMapViewer::PLAN_OF_SECTORS;
const int DoomMapViewer::PLAN_OF_NODES;
const int DoomMapViewer::PLAN_OF_LEAVES;
const int DoomMapViewer::PLAN_OF_LINE_SEGMENTS;
const int DoomMapViewer::PLAN_OF_SECTOR_REACH;
const int DoomMapViewer::PLAN_OF_BLOCK_GRID;

DoomMapViewer::DoomMapViewer(const java::String &wadPath,
                             const java::String &mapName, const java::String &inSkyFlat,
                             const java::String &inSkyTexture)
    : wadName(java::File(wadPath).getName()), wad(nullptr), directory(),
      maps(), skyFlat(inSkyFlat), skyTexture(inSkyTexture), current(0),
      mode(GAME_MODE), camera(), controller(&camera), walker(nullptr), gameController(nullptr), quality(),
      qualityController(&quality), scene(nullptr), things(), vertices(), lines(), sectors(), nodes(), leaves(),
      segs(), reach(), blockGrid(), elevation(nullptr), labelImageProvider(), elevationRenderer(&labelImageProvider),
      flatsRenderer(&labelImageProvider), animationTic(0),
      qualityBeforePlan(), modeBeforePlan(GAME_MODE), planKind(PLAN_OF_VERTICES), hasBeforePlan(false),
      planFramed(false), drawn(false), demo(nullptr)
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
    releaseDemo();
    releaseElevation();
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
        " triangles" + (demo == nullptr ? java::String() : java::String(" - ") + demo->name + ", tic " +
        java::String::valueOf(static_cast<long>(demo->playback->getTic())) + " of " +
        java::String::valueOf(static_cast<long>(demo->demo->getTicCount())) +
        (demo->paused ? " (paused)" : ""));
}

void DoomMapViewer::playDemo(const java::String& name, const DoomDemo& inDemo, int firstTic)
{
    const java::String mapName = inDemo.getMapName(hasEpisodes());
    const int index = indexOfMap(mapName);
    if ( index < 0 ) {
        throw java::IOException(wadName + " has no map " + mapName);
    }
    leaveThePlan();
    const int previousMode = demo == nullptr ? mode : demo->previousMode;
    const int nextMode = demo == nullptr ? GAME_MODE : mode;
    releaseDemo();
    mode = nextMode;
    if ( index == current ) {
        startThePlayer();
    }
    else {
        try {
            show(index);
        }
        catch ( ... ) {
            setMode(previousMode);
            throw;
        }
    }
    DoomMapViewerDemo* next = new DoomMapViewerDemo();
    next->name = name;
    next->demo = new DoomDemo(inDemo);
    next->playback = new DoomDemoPlayback(next->demo);
    for ( int tic = 0; tic < firstTic; tic++ ) {
        const WalkCommand* command = next->playback->nextCommand();
        if ( command == nullptr ) {
            break;
        }
        walker->tic(*command);
    }
    next->eyes = new Camera();
    next->player = new CameraControllerWalker(next->eyes, walker);
    next->player->setCommandSource(next->playback);
    next->previousMode = previousMode;
    next->paused = false;
    demo = next;
    if ( nextMode == GAME_MODE ) {
        lookAsThePlayer();
    }
}

void DoomMapViewer::pauseDemoAt(const java::String& name, const DoomDemo& inDemo, int tics)
{
    if ( demo == nullptr || !demo->name.equals(name) || tics < demo->playback->getTic() ) {
        playDemo(name, inDemo, tics);
    }
    else {
        while ( demo->playback->getTic() < tics ) {
            const WalkCommand* command = demo->playback->nextCommand();
            if ( command == nullptr ) {
                break;
            }
            walker->tic(*command);
        }
    }
    demo->paused = true;
    demo->player->setCamera(mode == GAME_MODE ? &camera : demo->eyes);
}

void DoomMapViewer::resumeDemo()
{
    if ( demo == nullptr || !demo->paused ) {
        return;
    }
    demo->paused = false;
    CameraControllerWalker* previous = demo->player;
    demo->player = new CameraControllerWalker(mode == GAME_MODE ? &camera : demo->eyes, walker);
    demo->player->setCommandSource(demo->playback);
    if ( gameController == previous ) {
        gameController = nullptr;
    }
    if ( mode == GAME_MODE ) {
        gameController = demo->player;
    }
    delete previous;
}

bool DoomMapViewer::isDemoPaused() const
{
    return demo != nullptr && demo->paused;
}

bool DoomMapViewer::isDemoPlaying() const
{
    return demo != nullptr && !demo->paused && !demo->playback->isFinished();
}

double DoomMapViewer::getDemoSeconds() const
{
    return demo == nullptr ? 0.0 : static_cast<double>(demo->playback->getTic()) / DoomPlayerMotion::TICS_PER_SECOND;
}

void DoomMapViewer::stopDemo()
{
    if ( demo == nullptr ) {
        return;
    }
    const int previousMode = demo->previousMode;
    releaseDemo();
    setMode(previousMode);
}

bool DoomMapViewer::showMapNamed(const java::String& mapName, bool keepsThePlan)
{
    const int index = indexOfMap(mapName);
    if ( index < 0 ) {
        return false;
    }
    if ( index != current && demo == nullptr ) {
        const bool hadBeforePlan = hasBeforePlan;
        RendererConfiguration qualityInThePlan;
        qualityInThePlan.cloneFrom(quality);
        show(index);
        if ( keepsThePlan && hadBeforePlan ) {
            hasBeforePlan = true;
            quality.cloneFrom(qualityInThePlan);
        }
    }
    return true;
}

bool DoomMapViewer::selectThings(const java::String& mapName, int thing)
{
    if ( indexOfMap(mapName) != current ) {
        things.unselectAllThings();
        return false;
    }
    if ( thing < 0 ) {
        things.selectAllThings();
    }
    else {
        things.selectThing(thing);
    }
    return true;
}

void DoomMapViewer::unselectAllThings()
{
    things.unselectAllThings();
}

bool DoomMapViewer::selectVertices(const java::String& mapName, int vertex)
{
    if ( indexOfMap(mapName) != current || demo != nullptr || vertex >= scene->getMap().getVertices().size() ) {
        leaveThePlan();
        return false;
    }
    if ( vertices.isSelected(vertex) ) {
        return true;
    }
    lines.unselectAll();
    sectors.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    releaseElevation();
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
    return true;
}

int DoomMapViewer::pickVertexAt(double x, double y)
{
    if ( !vertices.hasSelection() || mode != FREE_MODE ) {
        return -1;
    }
    return vertices.pick(&camera, *scene, x, y);
}

bool DoomMapViewer::selectLines(const java::String& mapName, int line)
{
    if ( indexOfMap(mapName) != current || demo != nullptr || line >= scene->getMap().getLines().size() ) {
        leaveThePlan();
        return false;
    }
    if ( lines.isLineSelected(line) ) {
        return true;
    }
    vertices.unselectAllVertices();
    sectors.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    enterThePlan(PLAN_OF_LINES);
    releaseElevation();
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
    return true;
}

int DoomMapViewer::pickLineAt(double x, double y)
{
    if ( !lines.hasLineSelection() || mode != FREE_MODE ) {
        return -1;
    }
    return lines.pickLine(&camera, *scene, x, y);
}

bool DoomMapViewer::selectLineSides(const java::String& mapName, int lineSide)
{
    if ( indexOfMap(mapName) != current || demo != nullptr || lineSide >= scene->getMap().getLineSides().size() ) {
        leaveThePlan();
        return false;
    }
    if ( lines.isLineSideSelected(lineSide) ) {
        return true;
    }
    vertices.unselectAllVertices();
    sectors.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    const bool staysAtTheEyes = !enterThePlan(PLAN_OF_LINE_SIDES) && mode == GAME_MODE;
    releaseElevation();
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
        return false;
    }
    if ( !staysAtTheEyes ) {
        setMode(FREE_MODE);
    }
    return true;
}

int DoomMapViewer::pickLineSideAt(double x, double y)
{
    if ( !lines.hasLineSideSelection() ) {
        return -1;
    }
    if ( mode == GAME_MODE ) {
        return DoomMapWallPicker(scene->getMap(), scene->getMedia()).pick(&camera, x, y);
    }
    return lines.pickLineSide(&camera, *scene, x, y);
}

bool DoomMapViewer::selectSectors(const java::String& mapName, int sector)
{
    if ( indexOfMap(mapName) != current || demo != nullptr || sector >= scene->getMap().getSectors().size() ) {
        leaveThePlan();
        return false;
    }
    if ( sectors.isSelected(sector) ) {
        return true;
    }
    vertices.unselectAllVertices();
    lines.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    releaseElevation();
    segs.unselectAll();
    reach.unselectAll();
    blockGrid.unselectAll();
    const bool staysAtTheEyes = !enterThePlan(PLAN_OF_SECTORS) && mode == GAME_MODE;
    if ( sector < 0 ) {
        sectors.selectAllSectors();
    }
    else {
        sectors.selectSector(sector);
    }
    if ( !staysAtTheEyes ) {
        setMode(FREE_MODE);
    }
    return true;
}

bool DoomMapViewer::selectNodes(const java::String& mapName, int node)
{
    if ( indexOfMap(mapName) != current || demo != nullptr || node >= scene->getMap().getNodes().size() ) {
        leaveThePlan();
        return false;
    }
    if ( nodes.isSelected(node) ) {
        return true;
    }
    vertices.unselectAllVertices();
    lines.unselectAll();
    sectors.unselectAll();
    leaves.unselectAll();
    releaseElevation();
    segs.unselectAll();
    reach.unselectAll();
    blockGrid.unselectAll();
    const bool staysAtTheEyes = !enterThePlan(PLAN_OF_NODES) && mode == GAME_MODE;
    if ( node < 0 ) {
        nodes.selectAllNodes();
    }
    else {
        nodes.selectNode(node);
    }
    if ( !staysAtTheEyes ) {
        setMode(FREE_MODE);
    }
    return true;
}

bool DoomMapViewer::selectLeaves(const java::String& mapName, int leaf)
{
    if ( indexOfMap(mapName) != current || demo != nullptr || leaf >= scene->getMap().getLeaves().size() ) {
        leaveThePlan();
        return false;
    }
    if ( leaves.isSelected(leaf) ) {
        return true;
    }
    vertices.unselectAllVertices();
    lines.unselectAll();
    sectors.unselectAll();
    nodes.unselectAll();
    releaseElevation();
    segs.unselectAll();
    reach.unselectAll();
    blockGrid.unselectAll();
    const bool staysAtTheEyes = !enterThePlan(PLAN_OF_LEAVES) && mode == GAME_MODE;
    if ( leaf < 0 ) {
        leaves.selectAllLeaves();
    }
    else {
        leaves.selectLeaf(leaf);
    }
    if ( !staysAtTheEyes ) {
        setMode(FREE_MODE);
    }
    return true;
}

int DoomMapViewer::pickLeafAt(double x, double y)
{
    if ( !leaves.hasSelection() ) {
        return -1;
    }
    return leaves.pick(&camera, x, y);
}

bool DoomMapViewer::selectLineSegments(const java::String& mapName, int lineSegment)
{
    if ( indexOfMap(mapName) != current || demo != nullptr ||
         lineSegment >= scene->getMap().getLineSegments().size() ) {
        leaveThePlan();
        return false;
    }
    if ( segs.isSelected(lineSegment) ) {
        return true;
    }
    vertices.unselectAllVertices();
    lines.unselectAll();
    sectors.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    releaseElevation();
    reach.unselectAll();
    blockGrid.unselectAll();
    const bool staysAtTheEyes = !enterThePlan(PLAN_OF_LINE_SEGMENTS) && mode == GAME_MODE;
    if ( lineSegment < 0 ) {
        segs.selectAllLineSegments();
    }
    else {
        segs.selectLineSegment(lineSegment);
    }
    if ( !segs.hasSelection() ) {
        leaveThePlan();
        return false;
    }
    if ( !staysAtTheEyes ) {
        setMode(FREE_MODE);
    }
    return true;
}

int DoomMapViewer::pickLineSegmentAt(double x, double y)
{
    if ( !segs.hasSelection() ) {
        return -1;
    }
    return segs.pick(&camera, *scene, x, y, mode == GAME_MODE);
}

bool DoomMapViewer::selectSectorReach(const java::String& mapName, int from, int to)
{
    if ( indexOfMap(mapName) != current || demo != nullptr ) {
        leaveThePlan();
        return false;
    }
    if ( reach.isSelected(from, to) ) {
        return true;
    }
    blockGrid.unselectAll();
    vertices.unselectAllVertices();
    lines.unselectAll();
    sectors.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    releaseElevation();
    segs.unselectAll();
    const bool staysAtTheEyes = !enterThePlan(PLAN_OF_SECTOR_REACH) && mode == GAME_MODE;
    if ( from < 0 || to < 0 ) {
        reach.selectTable();
    }
    else {
        reach.selectPair(from, to);
    }
    if ( !staysAtTheEyes ) {
        setMode(FREE_MODE);
    }
    return true;
}

bool DoomMapViewer::selectBlockGrid(const java::String& mapName, int block, int list, int word)
{
    if ( indexOfMap(mapName) != current || demo != nullptr ) {
        leaveThePlan();
        return false;
    }
    if ( blockGrid.isSelected(block, list, word) ) {
        return true;
    }
    vertices.unselectAllVertices();
    lines.unselectAll();
    sectors.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    releaseElevation();
    segs.unselectAll();
    reach.unselectAll();
    const bool staysAtTheEyes = !enterThePlan(PLAN_OF_BLOCK_GRID) && mode == GAME_MODE;
    blockGrid.select(block, list, word);
    if ( !staysAtTheEyes ) {
        setMode(FREE_MODE);
    }
    return true;
}

int DoomMapViewer::pickSectorAt(double x, double y)
{
    if ( !sectors.hasSelection() ) {
        return -1;
    }
    return sectors.pick(&camera, x, y);
}

const java::String& DoomMapViewer::getMapName() const
{
    return directory.getLump(maps.get(current)).getName();
}

void DoomMapViewer::unselectAllVertices()
{
    if ( vertices.hasSelection() ) {
        leaveThePlan();
    }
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

bool DoomMapViewer::isInThePlan() const
{
    return vertices.hasSelection() || lines.hasSelection() || sectors.hasSelection() || nodes.hasSelection() ||
        leaves.hasSelection() || segs.hasSelection() || reach.hasSelection() || blockGrid.hasSelection();
}

bool DoomMapViewer::enterThePlan(int plan)
{
    if ( hasBeforePlan && planKind == plan ) {
        return false;
    }
    if ( !hasBeforePlan ) {
        qualityBeforePlan.cloneFrom(quality);
        modeBeforePlan = mode;
        hasBeforePlan = true;
    }
    planKind = plan;
    quality.setPoints(plan == PLAN_OF_VERTICES || plan == PLAN_OF_LINES);
    quality.setWires(plan == PLAN_OF_LINES || plan == PLAN_OF_SECTORS || plan == PLAN_OF_NODES ||
        plan == PLAN_OF_LEAVES || plan == PLAN_OF_LINE_SEGMENTS || plan == PLAN_OF_SECTOR_REACH ||
        plan == PLAN_OF_BLOCK_GRID);
    quality.setSurfaces(plan == PLAN_OF_LINE_SIDES);
    quality.setBoundingVolume(false);
    quality.setNormals(false);
    quality.setTrianglesNormals(false);
    quality.setSelectionCorners(false);
    return true;
}

void DoomMapViewer::leaveThePlan()
{
    if ( forgetThePlan() ) {
        setMode(mode);
    }
}

bool DoomMapViewer::forgetThePlan()
{
    if ( !hasBeforePlan ) {
        return false;
    }
    hasBeforePlan = false;
    vertices.unselectAllVertices();
    lines.unselectAll();
    sectors.unselectAll();
    nodes.unselectAll();
    leaves.unselectAll();
    releaseElevation();
    segs.unselectAll();
    reach.unselectAll();
    blockGrid.unselectAll();
    quality.cloneFrom(qualityBeforePlan);
    mode = modeBeforePlan;
    return true;
}

void DoomMapViewer::releaseElevation()
{
    delete elevation;
    elevation = nullptr;
}

bool DoomMapViewer::isAnimated() const
{
    return isWalking() || hasScrollingImages() || hasAnimatedImages();
}

bool DoomMapViewer::isFrameDue(double currentTime) const
{
    if ( isWalking() ) {
        return true;
    }
    const int tic = ticOf(currentTime);
    if ( hasScrollingImages() ) {
        return tic != animationTic;
    }
    const int ticsPerFrame = DoomPictureAnimationRangeUtil::TICS_PER_FRAME;
    return hasAnimatedImages() && tic / ticsPerFrame != animationTic / ticsPerFrame;
}

int DoomMapViewer::ticOf(double currentTime)
{
    return static_cast<int>(java::Math::floor(currentTime * DoomPlayerMotion::TICS_PER_SECOND));
}

bool DoomMapViewer::isWalking() const
{
    return mode == GAME_MODE || demo != nullptr;
}

bool DoomMapViewer::showsImages() const
{
    return quality.isSurfacesSet() && quality.isTextureSet();
}

const java::ArrayList<DoomLineSideElevationPart>* DoomMapViewer::partsOfTheHud() const
{
    if ( elevation != nullptr ) {
        return &elevation->getParts();
    }
    const DoomBspLineSegmentElevation* lineSegment = segs.getElevation();
    return lineSegment == nullptr ? nullptr : &lineSegment->getSide().getParts();
}

bool DoomMapViewer::hasScrollingImages() const
{
    if ( showsImages() && scene->getRenderer().hasScrollingWalls() ) {
        return true;
    }
    if ( sectors.hasScrollingSurfaces() || nodes.hasScrollingSurfaces() || leaves.hasScrollingSurfaces() ||
         segs.hasScrollingSurfaces() || reach.hasScrollingSurfaces() ) {
        return true;
    }
    const java::ArrayList<DoomLineSideElevationPart>* parts = partsOfTheHud();
    for ( int i = 0; parts != nullptr && i < parts->size(); i++ ) {
        if ( parts->get(i).isScrolling() ) {
            return true;
        }
    }
    return false;
}

bool DoomMapViewer::hasAnimatedImages() const
{
    const DoomMapMedia& media = scene->getMedia();
    if ( (showsImages() && media.getAnimations().size() > 0) || sectors.hasAnimatedImages() ||
         nodes.hasAnimatedImages() || leaves.hasAnimatedImages() || segs.hasAnimatedImages() ||
         reach.hasAnimatedImages() ) {
        return true;
    }
    const java::ArrayList<DoomLineSideElevationPart>* parts = partsOfTheHud();
    for ( int i = 0; parts != nullptr && i < parts->size(); i++ ) {
        if ( media.findAnimation(parts->get(i).getImage(), false) != nullptr ) {
            return true;
        }
    }
    const DoomSector* sector = sectors.getSelectedSector();
    return sector != nullptr && (media.findAnimation(sector->getFloorFlat(), true) != nullptr ||
                                 media.findAnimation(sector->getCeilingFlat(), true) != nullptr);
}

java::String DoomMapViewer::getDemoName() const
{
    return demo == nullptr ? java::String() : demo->name;
}

bool DoomMapViewer::hasEpisodes() const
{
    for ( int i = 0; i < maps.size(); i++ ) {
        const java::String name = directory.getLump(maps.get(i)).getName().toUpperCase();
        if ( name.length() == 4 && name.charAt(0) == 'E' && name.charAt(1) >= '0' && name.charAt(1) <= '9' &&
             name.charAt(2) == 'M' && name.charAt(3) >= '0' && name.charAt(3) <= '9' ) {
            return true;
        }
    }
    return false;
}

int DoomMapViewer::indexOfMap(const java::String& mapName) const
{
    for ( int i = 0; i < maps.size(); i++ ) {
        if ( directory.getLump(maps.get(i)).getName().equalsIgnoreCase(mapName) ) {
            return i;
        }
    }
    return -1;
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
    forgetThePlan();
    things.setMap(next->getMap(), next->getThings());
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
        planFramed = true;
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
    if ( demo != nullptr ) {
        demo->player->setCamera(demo->eyes);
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
    if ( demo != nullptr ) {
        demo->player->setCamera(&camera);
        gameController = demo->player;
    }
    else {
        gameController = new CameraControllerWalker(&camera, walker);
    }
}

void DoomMapViewer::releaseGameController()
{
    if ( demo == nullptr || gameController != demo->player ) {
        delete gameController;
    }
    gameController = nullptr;
}

void DoomMapViewer::releaseDemo()
{
    if ( demo == nullptr ) {
        return;
    }
    if ( gameController == demo->player ) {
        gameController = nullptr;
    }
    delete demo->player;
    delete demo->eyes;
    delete demo->playback;
    delete demo->demo;
    delete demo;
    demo = nullptr;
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
    animationTic = ticOf(currentTime);
    if ( demo != nullptr ) {
        if ( !demo->paused ) {
            demo->player->tick(currentTime);
        }
    }
    else if ( gameController != nullptr ) {
        gameController->tick(currentTime);
    }
}

bool DoomMapViewer::isWatchingTheDemo() const
{
    return demo != nullptr && mode == GAME_MODE;
}

void DoomMapViewer::display()
{
    glEnable(GL_DEPTH_TEST);
    scene->getRenderer().setAnimationTic(animationTic);
    const bool free = mode == FREE_MODE;
    if ( isInThePlan() ) {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        if ( sectors.drawsTheMap() ) {
            sectors.draw(&camera, quality, animationTic);
        }
        else if ( nodes.drawsTheMap() ) {
            nodes.drawMap(&camera, quality, animationTic);
        }
        else if ( leaves.drawsTheMap() ) {
            leaves.drawMap(&camera, quality, animationTic);
        }
        else if ( segs.drawsTheMap() ) {
            segs.drawMap(&camera, quality, animationTic);
        }
        else if ( reach.drawsTheMap() ) {
            reach.drawMap(&camera, quality, animationTic);
        }
        else {
            scene->drawWithoutSky(&camera, &quality);
        }
        vertices.draw(&camera, free);
        lines.draw(&camera, free);
        nodes.draw(&camera);
        leaves.draw(&camera);
        segs.draw(&camera, free);
        reach.draw(&camera);
        reach.drawHud(static_cast<int>(camera.getViewportXSize()), static_cast<int>(camera.getViewportYSize()));
        blockGrid.draw(&camera);
        blockGrid.drawHud(static_cast<int>(camera.getViewportXSize()), static_cast<int>(camera.getViewportYSize()));
        segs.drawHud(scene->getRenderer().getImages(), animationTic, static_cast<int>(camera.getViewportXSize()),
            static_cast<int>(camera.getViewportYSize()));
        if ( elevation != nullptr ) {
            elevationRenderer.draw(*elevation, scene->getRenderer().getImages(), animationTic,
                static_cast<int>(camera.getViewportXSize()), static_cast<int>(camera.getViewportYSize()));
        }
        const DoomSector* sector = sectors.getSelectedSector();
        if ( sector != nullptr ) {
            flatsRenderer.draw(*sector, scene->getMap().getSkyBackground(), scene->getMedia(),
                scene->getRenderer().getImages(), animationTic, static_cast<int>(camera.getViewportXSize()),
                static_cast<int>(camera.getViewportYSize()));
        }
    }
    else {
        glClearColor(0.45f, 0.6f, 0.85f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        scene->draw(&camera, &quality);
        things.draw(&camera, free ? &walker->getMotion() : nullptr, free);
    }
    drawn = true;
}

void DoomMapViewer::reshape(int width, int height)
{
    const bool resized = camera.getViewportXSize() != width || camera.getViewportYSize() != height;
    glViewport(0, 0, width, height);
    camera.updateViewportResize(width, height);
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
        drawn = false;
    }
}

void DoomMapViewer::keyPressed(const KeyEvent& keyEvent)
{
    if ( qualityController.processKeyPressedEvent(keyEvent) ) {
        return;
    }
    if ( demo != nullptr ) {
        keyPressedInTheDemo(keyEvent);
        return;
    }
    switch ( keyEvent.getKeycode() ) {
      case KeyEvent::KEY_PAGEDOWN:
        show((current + 1) % static_cast<int>(maps.size()));
        break;
      case KeyEvent::KEY_PAGEUP:
        show((current + static_cast<int>(maps.size()) - 1) % static_cast<int>(maps.size()));
        break;
      case KeyEvent::KEY_2:
        // Shift-2: the next map, none after the last one
        if ( (keyEvent.getModifierMask() & KeyEvent::MASK_SHIFT) == 0 ) {
            activeController().processKeyPressedEvent(keyEvent);
        }
        else if ( current + 1 < static_cast<int>(maps.size()) ) {
            show(current + 1);
        }
        break;
      case KeyEvent::KEY_1:
        // Shift-1: the previous map, none before the first one
        if ( (keyEvent.getModifierMask() & KeyEvent::MASK_SHIFT) == 0 ) {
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
        noteTheMove(activeController().processKeyPressedEvent(keyEvent));
        break;
    }
}

void DoomMapViewer::noteTheMove(bool moved)
{
    if ( moved ) {
        planFramed = false;
    }
}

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
