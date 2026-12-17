#include <glad/gl.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
#include "vsdk/toolkit/environment/scene/doom/DoomBspLineSegmentElevation.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapLinePicker.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapWallPicker.h"
#include "viewer/DoomMapLineSegmentViewer.h"
#include "viewer/DoomMapScene.h"

constexpr int DoomMapLineSegmentViewer::NONE;
constexpr int DoomMapLineSegmentViewer::ALL;

DoomMapLineSegmentViewer::DoomMapLineSegmentViewer()
    : leaves(), labelImageProvider(), edgeRenderer(&labelImageProvider), elevationRenderer(&labelImageProvider),
      map(nullptr), media(nullptr), edges(), selected(NONE), selectedEdge(), elevation(nullptr), picker(nullptr),
      noted(), hasNote(false)
{
}

DoomMapLineSegmentViewer::~DoomMapLineSegmentViewer()
{
    unselectAll();
    delete picker;
}

void DoomMapLineSegmentViewer::setMap(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                      OpenGL4DoomImageRenderer &inImages)
{
    unselectAll();
    map = &inMap;
    media = &inMedia;
    edges.clear();
    delete picker;
    picker = nullptr;
    leaves.setMap(inMap, inMedia, inImages);
}

void DoomMapLineSegmentViewer::selectAllLineSegments()
{
    unselectAll();
    if ( map == nullptr ) {
        return;
    }
    if ( edges.isEmpty() ) {
        edges = DoomMapLineSideFrame::framesOfLineSegments(*map);
    }
    selected = ALL;
    leaves.selectAllLeaves();
}

void DoomMapLineSegmentViewer::selectLineSegment(int index)
{
    unselectAll();
    if ( map == nullptr || media == nullptr || index < 0 || index >= map->getLineSegments().size() ) {
        return;
    }
    const int leaf = map->getLineSegmentLeaf(index);
    if ( leaf < 0 ) {
        return;
    }
    selected = index;
    selectedEdge.add(DoomMapLineSideFrame::ofLineSegment(*map, index));
    elevation = new DoomBspLineSegmentElevation(*map, *media, index);
    leaves.selectLeaf(leaf);
}

void DoomMapLineSegmentViewer::unselectAll()
{
    selected = NONE;
    selectedEdge.clear();
    delete elevation;
    elevation = nullptr;
    hasNote = false;
    leaves.unselectAll();
}

bool DoomMapLineSegmentViewer::hasSelection() const
{
    return selected != NONE;
}

bool DoomMapLineSegmentViewer::isSelected(int lineSegment) const
{
    return hasSelection() && selected == (lineSegment < 0 ? ALL : lineSegment);
}

bool DoomMapLineSegmentViewer::drawsTheMap() const
{
    return leaves.drawsTheMap();
}

const DoomBspLineSegmentElevation *DoomMapLineSegmentViewer::getElevation() const
{
    return elevation;
}

bool DoomMapLineSegmentViewer::hasScrollingSurfaces() const
{
    return leaves.hasScrollingSurfaces();
}

bool DoomMapLineSegmentViewer::hasAnimatedImages() const
{
    return leaves.hasAnimatedImages();
}

int DoomMapLineSegmentViewer::pick(Camera *camera, const DoomMapScene &scene, double x, double y, bool atTheEyes)
{
    if ( map == nullptr || media == nullptr ) {
        return -1;
    }
    hasNote = false;
    if ( atTheEyes ) {
        return DoomMapWallPicker(*map, *media).pickLineSegment(camera, x, y);
    }
    if ( picker == nullptr ) {
        const DoomMapSurfaces surfaces = scene.createSurfaces();
        picker = new DoomMapLinePicker(DoomMapLineFrame::framesOf(*map));
        for ( int i = 0; i < surfaces.getSurfaceCount(); i++ ) {
            picker->addSurface(surfaces.getSurface(i));
        }
    }
    DoomMapLinePick found;
    if ( !picker->pickSide(camera, x, y, &found) ) {
        return -1;
    }
    if ( found.getKind() != DoomMapLinePick::MAP_LINE ) {
        noted = found;
        hasNote = true;
        return -1;
    }
    const DoomLine &line = map->getLines().get(found.getLine());
    const int side = line.hasSide(found.getSide()) ? found.getSide() : 1 - found.getSide();
    const Vector3Dd &position = found.getPosition();
    const int lineSegment = map->findLineSegment(found.getLine(), side, position.x(), position.y());
    if ( lineSegment >= 0 && isSelected(lineSegment) && line.hasSide(1 - side) ) {
        const int other = map->findLineSegment(found.getLine(), 1 - side, position.x(), position.y());
        return other >= 0 ? other : lineSegment;
    }
    return lineSegment;
}

void DoomMapLineSegmentViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const
{
    leaves.lookFromAbove(camera, minimum, maximum);
}

void DoomMapLineSegmentViewer::drawMap(Camera *camera, const RendererConfiguration &quality, int tic)
{
    leaves.drawMap(camera, quality, tic);
}

void DoomMapLineSegmentViewer::draw(Camera *camera, bool overTheScene)
{
    if ( !hasSelection() ) {
        return;
    }
    const Vector3Dd *position = hasNote ? &noted.getPosition() : nullptr;
    const java::String note = hasNote ? noted.getNote("segs") : java::String();
    if ( !selectedEdge.isEmpty() ) {
        leaves.draw(camera, selected);
    }
    if ( overTheScene ) {
        glClear(GL_DEPTH_BUFFER_BIT);
    }
    if ( !selectedEdge.isEmpty() ) {
        edgeRenderer.drawSide(camera, selectedEdge, java::ArrayList<DoomMapLineSideFrame>(), position, note);
    }
    else if ( !edges.isEmpty() ) {
        edgeRenderer.drawAllSides(camera, edges, java::ArrayList<DoomMapVertexColumn>(), position, note);
    }
}

void DoomMapLineSegmentViewer::drawHud(OpenGL4DoomImageRenderer &images, int tic, int viewportWidth,
                                       int viewportHeight)
{
    if ( elevation != nullptr ) {
        elevationRenderer.draw(*elevation, images, tic, viewportWidth, viewportHeight);
    }
}

void DoomMapLineSegmentViewer::dispose()
{
    unselectAll();
    leaves.dispose();
    edgeRenderer.disposeGlResources();
    elevationRenderer.disposeGlResources();
}
