#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSectorReachPair.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomSurfaceListRenderer.h"
#include "viewer/DoomMapSectorReachViewer.h"
#include "viewer/DoomMapSectorViewer.h"

const double DoomMapSectorReachViewer::PAIR_MARGIN = 256.0;

DoomMapSectorReachViewer::DoomMapSectorReachViewer(LabelImageProvider *provider)
    : lineRenderer(provider), pairRenderer(provider), map(NULL), media(NULL), images(NULL), selected(FALSE),
      pair(NULL), sectors(NULL), rest(NULL), stale()
{
}

DoomMapSectorReachViewer::~DoomMapSectorReachViewer()
{
    long i;

    delete pair;
    delete sectors;
    delete rest;
    for ( i = 0; i < stale.size(); i++ ) {
        delete stale.get(i);
    }
}

void DoomMapSectorReachViewer::setMap(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                      OpenGL1DoomImageRenderer &inImages)
{
    unselectAll();
    map = &inMap;
    media = &inMedia;
    images = &inImages;
}

void DoomMapSectorReachViewer::selectTable()
{
    unselectAll();
    selected = map != NULL;
}

void DoomMapSectorReachViewer::selectPair(long from, long to)
{
    selectTable();
    if ( map == NULL || media == NULL || images == NULL || !DoomSectorReachPair::isValid(*map, from, to) ) {
        return;
    }
    pair = new DoomSectorReachPair(*map, from, to);
    ArrayList<long> both;
    both.add(from);
    both.add(to);
    sectors = new OpenGL1DoomSurfaceListRenderer(DoomMapSurfaces::ofSectors(*map, *media, both), *images);
    rest = new OpenGL1DoomSurfaceListRenderer(DoomMapSurfaces::withoutSectors(*map, *media, both), *images);
}

void DoomMapSectorReachViewer::unselectAll()
{
    selected = FALSE;
    delete pair;
    pair = NULL;
    if ( sectors != NULL ) {
        stale.add(sectors);
    }
    if ( rest != NULL ) {
        stale.add(rest);
    }
    sectors = NULL;
    rest = NULL;
}

BOOLEAN DoomMapSectorReachViewer::hasSelection() const
{
    return selected;
}

BOOLEAN DoomMapSectorReachViewer::isSelected(long from, long to) const
{
    if ( !selected ) {
        return FALSE;
    }
    if ( pair == NULL ) {
        return from < 0 || to < 0;
    }
    return pair->getFrom() == from && pair->getTo() == to;
}

BOOLEAN DoomMapSectorReachViewer::drawsTheMap() const
{
    return pair != NULL;
}

const DoomSectorReachPair *DoomMapSectorReachViewer::getPair() const
{
    return pair;
}

BOOLEAN DoomMapSectorReachViewer::hasScrollingSurfaces() const
{
    return sectors != NULL && sectors->hasScrollingSurfaces();
}

BOOLEAN DoomMapSectorReachViewer::hasAnimatedImages() const
{
    return sectors != NULL && sectors->hasAnimatedImages();
}

void DoomMapSectorReachViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const
{
    long i;
    long k;
    BOOLEAN found = FALSE;
    double lowX = 0.0;
    double lowY = 0.0;
    double highX = 0.0;
    double highY = 0.0;

    if ( map == NULL || pair == NULL ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    for ( i = 0; i < map->getLines().size(); i++ ) {
        const long front = map->getLineSector(i, 0);
        const long back = map->getLineSector(i, 1);
        if ( front != pair->getFrom() && back != pair->getFrom() && front != pair->getTo() &&
             back != pair->getTo() ) {
            continue;
        }
        const DoomLine &line = map->getLines().get(i);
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
    DoomViewerPlanView::frame(camera, Vector3Dd(lowX - PAIR_MARGIN, lowY - PAIR_MARGIN, minimum.z()),
                              Vector3Dd(highX + PAIR_MARGIN, highY + PAIR_MARGIN, maximum.z()));
}

void DoomMapSectorReachViewer::drawMap(Camera *camera, const RendererConfiguration *quality, long tic)
{
    releaseStale();
    if ( sectors == NULL || rest == NULL ) {
        return;
    }
    RendererConfiguration surfaces;
    DoomMapSectorViewer::surfacesOf(*quality, &surfaces);
    sectors->draw(camera, &surfaces, tic);
    rest->draw(camera, quality, tic);
}

void DoomMapSectorReachViewer::draw(Camera *camera)
{
    if ( pair == NULL ) {
        return;
    }
    glClear(GL_DEPTH_BUFFER_BIT);
    const String note;
    lineRenderer.drawOne(camera, pair->getSightLine(), NULL, note);
}

void DoomMapSectorReachViewer::drawHud(int viewportWidth, int viewportHeight)
{
    if ( pair != NULL ) {
        pairRenderer.draw(*pair, viewportWidth, viewportHeight);
    }
}

void DoomMapSectorReachViewer::releaseStale()
{
    long i;

    for ( i = 0; i < stale.size(); i++ ) {
        stale.get(i)->release();
        delete stale.get(i);
    }
    stale.clear();
}

void DoomMapSectorReachViewer::dispose()
{
    unselectAll();
    releaseStale();
    lineRenderer.disposeGlResources();
    pairRenderer.disposeGlResources();
}
