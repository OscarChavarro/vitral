#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafBoundary.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafPolygons.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapWallPicker.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomSurfaceListRenderer.h"
#include "viewer/DoomMapLeafViewer.h"

constexpr double DoomMapLeafViewer::LEAF_MARGIN;
constexpr int DoomMapLeafViewer::NONE;
constexpr int DoomMapLeafViewer::ALL;

DoomMapLeafViewer::DoomMapLeafViewer()
    : labelImageProvider(), renderer(&labelImageProvider), map(nullptr), media(nullptr), images(nullptr),
      tree(nullptr), boundaries(), selected(NONE), leaves(nullptr), rest(nullptr), stale()
{
}

DoomMapLeafViewer::~DoomMapLeafViewer()
{
    unselectAll();
    for ( int i = 0; i < stale.size(); i++ ) {
        delete stale.get(i);
    }
    deleteBoundaries();
    delete tree;
}

void DoomMapLeafViewer::setMap(const DoomMap &inMap, const DoomMapMedia &inMedia, OpenGL4DoomImageRenderer &inImages)
{
    unselectAll();
    map = &inMap;
    media = &inMedia;
    images = &inImages;
    delete tree;
    tree = new DoomBspTree(inMap.getNodes());
    deleteBoundaries();
}

void DoomMapLeafViewer::selectAllLeaves()
{
    unselectAll();
    selected = ALL;
    prepareTheSurfaces();
}

void DoomMapLeafViewer::selectLeaf(int index)
{
    unselectAll();
    if ( map == nullptr || index < 0 || index >= map->getLeaves().size() ) {
        return;
    }
    selected = index;
    prepareTheSurfaces();
}

void DoomMapLeafViewer::prepareTheSurfaces()
{
    if ( map == nullptr || media == nullptr || images == nullptr ) {
        return;
    }
    ensureBoundaries();
    java::ArrayList<int> selection;
    if ( selected == ALL ) {
        for ( int i = 0; i < map->getLeaves().size(); i++ ) {
            selection.add(i);
        }
    }
    else {
        selection.add(selected);
    }
    leaves = new OpenGL4DoomSurfaceListRenderer(DoomMapSurfaces::ofLeaves(*map, *media, selection), *images);
    rest = new OpenGL4DoomSurfaceListRenderer(DoomMapSurfaces::withoutLeaves(*map, *media, selection), *images);
}

void DoomMapLeafViewer::ensureBoundaries()
{
    if ( !boundaries.isEmpty() || map == nullptr ) {
        return;
    }
    const DoomBspLeafPolygons polygons(*map);
    for ( int i = 0; i < map->getLeaves().size(); i++ ) {
        boundaries.add(new DoomBspLeafBoundary(*map, *tree, polygons.getPolygon(i), i));
    }
}

void DoomMapLeafViewer::deleteBoundaries()
{
    for ( int i = 0; i < boundaries.size(); i++ ) {
        delete boundaries.get(i);
    }
    boundaries.clear();
}

void DoomMapLeafViewer::unselectAll()
{
    selected = NONE;
    if ( leaves != nullptr ) {
        stale.add(leaves);
    }
    if ( rest != nullptr ) {
        stale.add(rest);
    }
    leaves = nullptr;
    rest = nullptr;
}

bool DoomMapLeafViewer::hasSelection() const
{
    return selected != NONE;
}

bool DoomMapLeafViewer::drawsTheMap() const
{
    return leaves != nullptr && rest != nullptr;
}

bool DoomMapLeafViewer::isSelected(int leaf) const
{
    return hasSelection() && selected == (leaf < 0 ? ALL : leaf);
}

const DoomBspLeafBoundary *DoomMapLeafViewer::getSelectedBoundary() const
{
    return boundaries.isEmpty() || selected < 0 ? nullptr : boundaries.get(selected);
}

bool DoomMapLeafViewer::hasScrollingSurfaces() const
{
    return leaves != nullptr && leaves->hasScrollingSurfaces();
}

bool DoomMapLeafViewer::hasAnimatedImages() const
{
    return leaves != nullptr && leaves->hasAnimatedImages();
}

int DoomMapLeafViewer::pick(Camera *camera, double x, double y) const
{
    if ( map == nullptr || media == nullptr ) {
        return -1;
    }
    return DoomMapWallPicker(*map, *media).pickLeaf(camera, x, y);
}

void DoomMapLeafViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const
{
    const DoomBspLeafBoundary *boundary = getSelectedBoundary();
    if ( boundary == nullptr || boundary->getEdgeCount() == 0 ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    double lowX = java::Double::MAX_VALUE;
    double lowY = java::Double::MAX_VALUE;
    double highX = -java::Double::MAX_VALUE;
    double highY = -java::Double::MAX_VALUE;
    for ( int i = 0; i < boundary->getEdgeCount(); i++ ) {
        const Vector2Dd &corner = boundary->getEdgeStart(i);
        lowX = java::Math::min(lowX, corner.x());
        lowY = java::Math::min(lowY, corner.y());
        highX = java::Math::max(highX, corner.x());
        highY = java::Math::max(highY, corner.y());
    }
    DoomViewerPlanView::frame(camera, Vector3Dd(lowX - LEAF_MARGIN, lowY - LEAF_MARGIN, minimum.z()),
        Vector3Dd(highX + LEAF_MARGIN, highY + LEAF_MARGIN, maximum.z()));
}

void DoomMapLeafViewer::drawMap(Camera *camera, const RendererConfiguration &quality, int tic)
{
    releaseStale();
    if ( leaves == nullptr || rest == nullptr ) {
        return;
    }
    const RendererConfiguration surfaces = surfacesOf(quality);
    leaves->draw(camera, &surfaces, tic);
    rest->draw(camera, &quality, tic);
}

void DoomMapLeafViewer::draw(Camera *camera, int selectedLineSegment)
{
    if ( map == nullptr || boundaries.isEmpty() || selected == NONE ) {
        return;
    }
    if ( selected == ALL ) {
        renderer.draw(camera, *map, boundaries, false);
    }
    else {
        java::ArrayList<const DoomBspLeafBoundary *> alone;
        alone.add(boundaries.get(selected));
        renderer.draw(camera, *map, alone, true, selectedLineSegment);
    }
}

RendererConfiguration DoomMapLeafViewer::surfacesOf(const RendererConfiguration &quality)
{
    RendererConfiguration surfaces = quality.clone();
    surfaces.setSurfaces(true);
    surfaces.setWires(false);
    surfaces.setPoints(false);
    surfaces.setBoundingVolume(false);
    surfaces.setNormals(false);
    surfaces.setTrianglesNormals(false);
    surfaces.setSelectionCorners(false);
    return surfaces;
}

void DoomMapLeafViewer::releaseStale()
{
    for ( int i = 0; i < stale.size(); i++ ) {
        stale.get(i)->release();
        delete stale.get(i);
    }
    stale.clear();
}

void DoomMapLeafViewer::dispose()
{
    unselectAll();
    releaseStale();
    renderer.disposeGlResources();
}
