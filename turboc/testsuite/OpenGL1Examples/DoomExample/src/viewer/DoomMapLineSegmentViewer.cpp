#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/environment/scene/doom/DoomBspLineSegmentElevation.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapLinePicker.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapWallPicker.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "viewer/DoomMapLineSegmentViewer.h"
#include "viewer/DoomMapScene.h"

DoomMapLineSegmentViewer::DoomMapLineSegmentViewer(LabelImageProvider *provider)
    : leaves(provider), edgeRenderer(provider), elevationRenderer(provider), map(NULL), media(NULL), edges(NULL),
      selected(NONE), selectedEdge(), elevation(NULL), picker(NULL), noted(), hasNote(FALSE)
{
}

DoomMapLineSegmentViewer::~DoomMapLineSegmentViewer()
{
    delete edges;
    delete elevation;
    delete picker;
}

void DoomMapLineSegmentViewer::setMap(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                      OpenGL1DoomImageRenderer &inImages)
{
    unselectAll();
    map = &inMap;
    media = &inMedia;
    delete edges;
    edges = NULL;
    delete picker;
    picker = NULL;
    leaves.setMap(inMap, inMedia, inImages);
}

void DoomMapLineSegmentViewer::selectAllLineSegments()
{
    unselectAll();
    if ( map == NULL ) {
        return;
    }
    if ( edges == NULL ) {
        edges = new ArrayList<DoomMapLineSideFrame>(DoomMapLineSideFrame::framesOfLineSegments(*map));
    }
    selected = ALL;
    leaves.selectAllLeaves();
}

void DoomMapLineSegmentViewer::selectLineSegment(long index)
{
    unselectAll();
    if ( map == NULL || media == NULL || index < 0 || index >= map->getLineSegments().size() ) {
        return;
    }
    const long leaf = map->getLineSegmentLeaf(index);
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
    elevation = NULL;
    hasNote = FALSE;
    leaves.unselectAll();
}

BOOLEAN DoomMapLineSegmentViewer::hasSelection() const
{
    return selected != NONE;
}

BOOLEAN DoomMapLineSegmentViewer::isSelected(long lineSegment) const
{
    return hasSelection() && selected == (lineSegment < 0 ? (long)ALL : lineSegment);
}

BOOLEAN DoomMapLineSegmentViewer::drawsTheMap() const
{
    return leaves.drawsTheMap();
}

const DoomBspLineSegmentElevation *DoomMapLineSegmentViewer::getElevation() const
{
    return elevation;
}

BOOLEAN DoomMapLineSegmentViewer::hasScrollingSurfaces() const
{
    return leaves.hasScrollingSurfaces();
}

BOOLEAN DoomMapLineSegmentViewer::hasAnimatedImages() const
{
    return leaves.hasAnimatedImages();
}

long DoomMapLineSegmentViewer::pick(Camera *camera, const DoomMapScene &scene, double x, double y,
                                    BOOLEAN atTheEyes)
{
    long i;
    DoomMapLinePick found;

    if ( map == NULL || media == NULL ) {
        return -1;
    }
    hasNote = FALSE;
    if ( atTheEyes ) {
        DoomMapWallPicker wallPicker(*map, *media);
        return wallPicker.pickLineSegment(camera, x, y);
    }
    if ( picker == NULL ) {
        const DoomMapSurfaces surfaces = scene.createSurfaces();
        picker = new DoomMapLinePicker(DoomMapLineFrame::framesOf(*map));
        for ( i = 0; i < surfaces.getSurfaceCount(); i++ ) {
            picker->addSurface(surfaces.getSurface(i));
        }
    }
    if ( !picker->pickSide(camera, x, y, &found) ) {
        return -1;
    }
    if ( found.getKind() != DoomMapLinePick::MAP_LINE ) {
        noted = found;
        hasNote = TRUE;
        return -1;
    }
    const DoomLine &line = map->getLines().get(found.getLine());
    const long side = line.hasSide(found.getSide()) ? found.getSide() : 1 - found.getSide();
    const Vector3Dd &position = found.getPosition();
    const long lineSegment = map->findLineSegment(found.getLine(), side, position.x(), position.y());
    if ( lineSegment >= 0 && isSelected(lineSegment) && line.hasSide(1 - side) ) {
        const long other = map->findLineSegment(found.getLine(), 1 - side, position.x(), position.y());
        return other >= 0 ? other : lineSegment;
    }
    return lineSegment;
}

void DoomMapLineSegmentViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum,
                                             const Vector3Dd &maximum) const
{
    leaves.lookFromAbove(camera, minimum, maximum);
}

void DoomMapLineSegmentViewer::drawMap(Camera *camera, const RendererConfiguration *quality, long tic)
{
    leaves.drawMap(camera, quality, tic);
}

void DoomMapLineSegmentViewer::draw(Camera *camera, BOOLEAN overTheScene)
{
    if ( !hasSelection() ) {
        return;
    }
    // C++ port note: no String temporaries in a conditional (gcc 2.7.2)
    String note;
    const Vector3Dd *notePosition = NULL;
    if ( hasNote ) {
        const String array("segs");
        note = noted.getNote(array);
        notePosition = &noted.getPosition();
    }
    if ( selectedEdge.size() > 0 ) {
        leaves.draw(camera, selected);
    }
    if ( overTheScene ) {
        glClear(GL_DEPTH_BUFFER_BIT);
    }
    if ( selectedEdge.size() > 0 ) {
        const ArrayList<DoomMapLineSideFrame> none;
        edgeRenderer.drawSide(camera, selectedEdge, none, notePosition, note);
    }
    else if ( edges != NULL ) {
        const ArrayList<DoomMapVertexColumn> noColumns;
        edgeRenderer.drawAllSides(camera, *edges, noColumns, notePosition, note);
    }
}

void DoomMapLineSegmentViewer::drawHud(OpenGL1DoomImageRenderer &images, long tic, int viewportWidth,
                                       int viewportHeight)
{
    if ( elevation != NULL ) {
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
