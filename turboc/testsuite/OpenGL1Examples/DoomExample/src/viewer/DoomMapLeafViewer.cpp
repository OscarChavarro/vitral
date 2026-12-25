#include "vsdk/toolkit/common/VSDK.h"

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
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomSurfaceListRenderer.h"
#include "viewer/DoomMapLeafViewer.h"

const double DoomMapLeafViewer::LEAF_MARGIN = 256.0;

DoomMapLeafViewer::DoomMapLeafViewer(LabelImageProvider *provider)
    : renderer(provider), map(NULL), media(NULL), images(NULL), tree(NULL), boundaries(NULL), selected(NONE),
      leaves(NULL), rest(NULL), stale()
{
}

DoomMapLeafViewer::~DoomMapLeafViewer()
{
    long i;

    delete tree;
    delete boundaries;
    delete leaves;
    delete rest;
    for ( i = 0; i < stale.size(); i++ ) {
        delete stale.get(i);
    }
}

void DoomMapLeafViewer::setMap(const DoomMap &inMap, const DoomMapMedia &inMedia, OpenGL1DoomImageRenderer &inImages)
{
    unselectAll();
    map = &inMap;
    media = &inMedia;
    images = &inImages;
    delete tree;
    tree = new DoomBspTree(inMap.getNodes());
    delete boundaries;
    boundaries = NULL;
}

void DoomMapLeafViewer::selectAllLeaves()
{
    unselectAll();
    selected = ALL;
    prepareTheSurfaces();
}

void DoomMapLeafViewer::selectLeaf(long index)
{
    unselectAll();
    if ( map == NULL || index < 0 || index >= map->getLeaves().size() ) {
        return;
    }
    selected = index;
    prepareTheSurfaces();
}

void DoomMapLeafViewer::prepareTheSurfaces()
{
    ArrayList<long> chosen;
    long i;

    if ( map == NULL || media == NULL || images == NULL ) {
        return;
    }
    ensureBoundaries();
    if ( selected == ALL ) {
        for ( i = 0; i < map->getLeaves().size(); i++ ) {
            chosen.add(i);
        }
    }
    else {
        chosen.add(selected);
    }
    leaves = new OpenGL1DoomSurfaceListRenderer(DoomMapSurfaces::ofLeaves(*map, *media, chosen), *images);
    rest = new OpenGL1DoomSurfaceListRenderer(DoomMapSurfaces::withoutLeaves(*map, *media, chosen), *images);
}

void DoomMapLeafViewer::ensureBoundaries()
{
    long i;

    if ( boundaries != NULL || map == NULL ) {
        return;
    }
    const DoomBspLeafPolygons polygons(*map);
    boundaries = new ArrayList<DoomBspLeafBoundary>();
    for ( i = 0; i < map->getLeaves().size(); i++ ) {
        boundaries->add(DoomBspLeafBoundary(*map, *tree, polygons.getPolygon(i), i));
    }
}

void DoomMapLeafViewer::unselectAll()
{
    selected = NONE;
    if ( leaves != NULL ) {
        stale.add(leaves);
    }
    if ( rest != NULL ) {
        stale.add(rest);
    }
    leaves = NULL;
    rest = NULL;
}

BOOLEAN DoomMapLeafViewer::hasSelection() const
{
    return selected != NONE;
}

BOOLEAN DoomMapLeafViewer::drawsTheMap() const
{
    return leaves != NULL && rest != NULL;
}

BOOLEAN DoomMapLeafViewer::isSelected(long leaf) const
{
    return hasSelection() && selected == (leaf < 0 ? (long)ALL : leaf);
}

const DoomBspLeafBoundary *DoomMapLeafViewer::getSelectedBoundary() const
{
    if ( boundaries == NULL || selected < 0 ) {
        return NULL;
    }
    return &boundaries->get(selected);
}

BOOLEAN DoomMapLeafViewer::hasScrollingSurfaces() const
{
    return leaves != NULL && leaves->hasScrollingSurfaces();
}

BOOLEAN DoomMapLeafViewer::hasAnimatedImages() const
{
    return leaves != NULL && leaves->hasAnimatedImages();
}

long DoomMapLeafViewer::pick(Camera *camera, double x, double y) const
{
    if ( map == NULL || media == NULL ) {
        return -1;
    }
    DoomMapWallPicker picker(*map, *media);
    return picker.pickLeaf(camera, x, y);
}

void DoomMapLeafViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const
{
    const DoomBspLeafBoundary *boundary = getSelectedBoundary();
    double lowX = Double::MAX_VALUE;
    double lowY = Double::MAX_VALUE;
    double highX = -Double::MAX_VALUE;
    double highY = -Double::MAX_VALUE;
    long i;

    if ( boundary == NULL || boundary->getEdgeCount() == 0 ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    for ( i = 0; i < boundary->getEdgeCount(); i++ ) {
        const Vector2Dd &corner = boundary->getEdgeStart(i);
        lowX = Math::min(lowX, corner.x());
        lowY = Math::min(lowY, corner.y());
        highX = Math::max(highX, corner.x());
        highY = Math::max(highY, corner.y());
    }
    DoomViewerPlanView::frame(camera,
        Vector3Dd(lowX - LEAF_MARGIN, lowY - LEAF_MARGIN, minimum.z()),
        Vector3Dd(highX + LEAF_MARGIN, highY + LEAF_MARGIN, maximum.z()));
}

void DoomMapLeafViewer::drawMap(Camera *camera, const RendererConfiguration *quality, long tic)
{
    releaseStale();
    if ( leaves == NULL || rest == NULL ) {
        return;
    }
    RendererConfiguration surfaces;
    surfacesOf(*quality, &surfaces);
    leaves->draw(camera, &surfaces, tic);
    rest->draw(camera, quality, tic);
}

void DoomMapLeafViewer::draw(Camera *camera, long selectedLineSegment)
{
    if ( map == NULL || boundaries == NULL || selected == NONE ) {
        return;
    }
    if ( selected == ALL ) {
        renderer.draw(camera, *map, *boundaries, FALSE);
        return;
    }
    ArrayList<DoomBspLeafBoundary> alone;
    alone.add(boundaries->get(selected));
    renderer.draw(camera, *map, alone, TRUE, selectedLineSegment);
}

void DoomMapLeafViewer::surfacesOf(const RendererConfiguration &quality, RendererConfiguration *outSurfaces)
{
    outSurfaces->cloneFrom(quality);
    outSurfaces->setSurfaces(TRUE);
    outSurfaces->setWires(FALSE);
    outSurfaces->setPoints(FALSE);
    outSurfaces->setBoundingVolume(FALSE);
    outSurfaces->setNormals(FALSE);
    outSurfaces->setTrianglesNormals(FALSE);
    outSurfaces->setSelectionCorners(FALSE);
}

void DoomMapLeafViewer::releaseStale()
{
    long i;

    for ( i = 0; i < stale.size(); i++ ) {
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
