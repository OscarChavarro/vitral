#include <glad/gl.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSectorReachPair.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomSurfaceListRenderer.h"
#include "viewer/DoomMapSectorReachViewer.h"
#include "viewer/DoomMapSectorViewer.h"

constexpr double DoomMapSectorReachViewer::PAIR_MARGIN;

DoomMapSectorReachViewer::DoomMapSectorReachViewer()
    : labelImageProvider(), lineRenderer(&labelImageProvider), pairRenderer(&labelImageProvider), map(nullptr),
      media(nullptr), images(nullptr), selected(false), pair(nullptr), sectors(nullptr), rest(nullptr), stale()
{
}

DoomMapSectorReachViewer::~DoomMapSectorReachViewer()
{
    unselectAll();
    for ( int i = 0; i < stale.size(); i++ ) {
        delete stale.get(i);
    }
}

void DoomMapSectorReachViewer::setMap(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                      OpenGL4DoomImageRenderer &inImages)
{
    unselectAll();
    map = &inMap;
    media = &inMedia;
    images = &inImages;
}

void DoomMapSectorReachViewer::selectTable()
{
    unselectAll();
    selected = map != nullptr;
}

void DoomMapSectorReachViewer::selectPair(int from, int to)
{
    selectTable();
    if ( map == nullptr || media == nullptr || images == nullptr || !DoomSectorReachPair::isValid(*map, from, to) ) {
        return;
    }
    pair = new DoomSectorReachPair(*map, from, to);
    java::ArrayList<int> both;
    both.add(from);
    both.add(to);
    sectors = new OpenGL4DoomSurfaceListRenderer(DoomMapSurfaces::ofSectors(*map, *media, both), *images);
    rest = new OpenGL4DoomSurfaceListRenderer(DoomMapSurfaces::withoutSectors(*map, *media, both), *images);
}

void DoomMapSectorReachViewer::unselectAll()
{
    selected = false;
    delete pair;
    pair = nullptr;
    if ( sectors != nullptr ) {
        stale.add(sectors);
    }
    if ( rest != nullptr ) {
        stale.add(rest);
    }
    sectors = nullptr;
    rest = nullptr;
}

bool DoomMapSectorReachViewer::hasSelection() const
{
    return selected;
}

bool DoomMapSectorReachViewer::isSelected(int from, int to) const
{
    if ( !selected ) {
        return false;
    }
    if ( pair == nullptr ) {
        return from < 0 || to < 0;
    }
    return pair->getFrom() == from && pair->getTo() == to;
}

bool DoomMapSectorReachViewer::drawsTheMap() const
{
    return pair != nullptr;
}

const DoomSectorReachPair *DoomMapSectorReachViewer::getPair() const
{
    return pair;
}

bool DoomMapSectorReachViewer::hasScrollingSurfaces() const
{
    return sectors != nullptr && sectors->hasScrollingSurfaces();
}

bool DoomMapSectorReachViewer::hasAnimatedImages() const
{
    return sectors != nullptr && sectors->hasAnimatedImages();
}

void DoomMapSectorReachViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const
{
    if ( map == nullptr || pair == nullptr ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    bool found = false;
    Vector2Di low;
    Vector2Di high;
    for ( int i = 0; i < map->getLines().size(); i++ ) {
        const int front = map->getLineSector(i, 0);
        const int back = map->getLineSector(i, 1);
        if ( front != pair->getFrom() && back != pair->getFrom() && front != pair->getTo() && back != pair->getTo() ) {
            continue;
        }
        const DoomLine &line = map->getLines().get(i);
        const int ends[2] = {line.getStartVertex(), line.getEndVertex()};
        for ( int k = 0; k < 2; k++ ) {
            const Vector2Di &point = map->getVertices().get(ends[k]);
            low = Vector2Di(java::Math::min(found ? low.x() : point.x(), point.x()),
                java::Math::min(found ? low.y() : point.y(), point.y()));
            high = Vector2Di(java::Math::max(found ? high.x() : point.x(), point.x()),
                java::Math::max(found ? high.y() : point.y(), point.y()));
            found = true;
        }
    }
    if ( !found ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    DoomViewerPlanView::frame(camera,
        Vector3Dd(low.x() - PAIR_MARGIN, low.y() - PAIR_MARGIN, minimum.z()),
        Vector3Dd(high.x() + PAIR_MARGIN, high.y() + PAIR_MARGIN, maximum.z()));
}

void DoomMapSectorReachViewer::drawMap(Camera *camera, const RendererConfiguration &quality, int tic)
{
    releaseStale();
    if ( sectors == nullptr || rest == nullptr ) {
        return;
    }
    const RendererConfiguration surfaces = DoomMapSectorViewer::surfacesOf(quality);
    sectors->draw(camera, &surfaces, tic);
    rest->draw(camera, &quality, tic);
}

void DoomMapSectorReachViewer::draw(Camera *camera)
{
    if ( pair == nullptr ) {
        return;
    }
    glClear(GL_DEPTH_BUFFER_BIT);
    lineRenderer.drawOne(camera, pair->getSightLine(), nullptr, java::String());
}

void DoomMapSectorReachViewer::drawHud(int viewportWidth, int viewportHeight)
{
    if ( pair != nullptr ) {
        pairRenderer.draw(*pair, viewportWidth, viewportHeight);
    }
}

void DoomMapSectorReachViewer::releaseStale()
{
    for ( int i = 0; i < stale.size(); i++ ) {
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
