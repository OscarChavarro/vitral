#include "vsdk/toolkit/common/VSDK.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapWallPicker.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomSurfaceListRenderer.h"
#include "viewer/DoomMapSectorViewer.h"

const double DoomMapSectorViewer::SECTOR_MARGIN = 256.0;

DoomMapSectorViewer::DoomMapSectorViewer()
    : map(NULL), media(NULL), images(NULL), selected(NONE), sector(NULL), rest(NULL), stale()
{
}

DoomMapSectorViewer::~DoomMapSectorViewer()
{
    long i;

    delete sector;
    delete rest;
    for ( i = 0; i < stale.size(); i++ ) {
        delete stale.get(i);
    }
}

void DoomMapSectorViewer::setMap(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                 OpenGL1DoomImageRenderer &inImages)
{
    unselectAll();
    map = &inMap;
    media = &inMedia;
    images = &inImages;
}

void DoomMapSectorViewer::selectAllSectors()
{
    unselectAll();
    selected = ALL;
}

void DoomMapSectorViewer::selectSector(long index)
{
    unselectAll();
    if ( map == NULL || media == NULL || images == NULL || index < 0 ) {
        return;
    }
    if ( index >= map->getSectors().size() ) {
        return;
    }
    selected = index;
    sector = new OpenGL1DoomSurfaceListRenderer(DoomMapSurfaces::ofSector(*map, *media, index), *images);
    rest = new OpenGL1DoomSurfaceListRenderer(DoomMapSurfaces::withoutSector(*map, *media, index), *images);
}

void DoomMapSectorViewer::unselectAll()
{
    selected = NONE;
    if ( sector != NULL ) {
        stale.add(sector);
    }
    if ( rest != NULL ) {
        stale.add(rest);
    }
    sector = NULL;
    rest = NULL;
}

BOOLEAN DoomMapSectorViewer::hasSelection() const
{
    return selected != NONE;
}

BOOLEAN DoomMapSectorViewer::drawsTheMap() const
{
    return selected >= 0;
}

const DoomSector *DoomMapSectorViewer::getSelectedSector() const
{
    if ( map == NULL || selected < 0 ) {
        return NULL;
    }
    return &map->getSectors().get(selected);
}

BOOLEAN DoomMapSectorViewer::isSelected(long sectorIndex) const
{
    return hasSelection() && selected == (sectorIndex < 0 ? (long)ALL : sectorIndex);
}

BOOLEAN DoomMapSectorViewer::hasScrollingSurfaces() const
{
    return sector != NULL && sector->hasScrollingSurfaces();
}

BOOLEAN DoomMapSectorViewer::hasAnimatedImages() const
{
    return sector != NULL && sector->hasAnimatedImages();
}

long DoomMapSectorViewer::pick(Camera *camera, double x, double y) const
{
    if ( map == NULL || media == NULL ) {
        return -1;
    }
    DoomMapWallPicker picker(*map, *media);
    return picker.pickSector(camera, x, y);
}

void DoomMapSectorViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const
{
    long i;
    long k;
    BOOLEAN found = FALSE;
    double lowX = 0.0;
    double lowY = 0.0;
    double highX = 0.0;
    double highY = 0.0;

    if ( selected < 0 || map == NULL ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    for ( i = 0; i < map->getLines().size(); i++ ) {
        const DoomLine &line = map->getLines().get(i);
        if ( map->getLineSector(i, 0) != selected && map->getLineSector(i, 1) != selected ) {
            continue;
        }
        for ( k = 0; k < 2; k++ ) {
            const Vector2Di &point = map->getVertices().get(k == 0 ? line.getStartVertex() : line.getEndVertex());
            if ( !found || point.x() < lowX ) {
                lowX = point.x();
            }
            if ( !found || point.y() < lowY ) {
                lowY = point.y();
            }
            if ( !found || point.x() > highX ) {
                highX = point.x();
            }
            if ( !found || point.y() > highY ) {
                highY = point.y();
            }
            found = TRUE;
        }
    }
    if ( !found ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    DoomViewerPlanView::frame(camera, Vector3Dd(lowX - SECTOR_MARGIN, lowY - SECTOR_MARGIN, minimum.z()),
                              Vector3Dd(highX + SECTOR_MARGIN, highY + SECTOR_MARGIN, maximum.z()));
}

void DoomMapSectorViewer::draw(Camera *camera, const RendererConfiguration *quality, long tic)
{
    releaseStale();
    if ( sector == NULL || rest == NULL ) {
        return;
    }
    RendererConfiguration surfaces;
    surfacesOf(*quality, &surfaces);
    sector->draw(camera, &surfaces, tic);
    rest->draw(camera, quality, tic);
}

void DoomMapSectorViewer::surfacesOf(const RendererConfiguration &quality, RendererConfiguration *outSurfaces)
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

void DoomMapSectorViewer::releaseStale()
{
    long i;

    for ( i = 0; i < stale.size(); i++ ) {
        stale.get(i)->release();
        delete stale.get(i);
    }
    stale.clear();
}

void DoomMapSectorViewer::dispose()
{
    unselectAll();
    releaseStale();
}
