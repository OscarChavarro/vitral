#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapWallPicker.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomSurfaceListRenderer.h"
#include "viewer/DoomMapSectorViewer.h"

constexpr double DoomMapSectorViewer::SECTOR_MARGIN;
constexpr int DoomMapSectorViewer::NONE;
constexpr int DoomMapSectorViewer::ALL;

DoomMapSectorViewer::DoomMapSectorViewer()
    : map(nullptr), media(nullptr), images(nullptr), selected(NONE), sector(nullptr), rest(nullptr), stale()
{
}

DoomMapSectorViewer::~DoomMapSectorViewer()
{
    unselectAll();
    for ( int i = 0; i < stale.size(); i++ ) {
        delete stale.get(i);
    }
}

void DoomMapSectorViewer::setMap(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                 OpenGL4DoomImageRenderer &inImages)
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

void DoomMapSectorViewer::selectSector(int index)
{
    unselectAll();
    if ( map == nullptr || media == nullptr || images == nullptr || index < 0 ) {
        return;
    }
    if ( index >= map->getSectors().size() ) {
        return;
    }
    selected = index;
    sector = new OpenGL4DoomSurfaceListRenderer(DoomMapSurfaces::ofSector(*map, *media, index), *images);
    rest = new OpenGL4DoomSurfaceListRenderer(DoomMapSurfaces::withoutSector(*map, *media, index), *images);
}

void DoomMapSectorViewer::unselectAll()
{
    selected = NONE;
    if ( sector != nullptr ) {
        stale.add(sector);
    }
    if ( rest != nullptr ) {
        stale.add(rest);
    }
    sector = nullptr;
    rest = nullptr;
}

bool DoomMapSectorViewer::hasSelection() const
{
    return selected != NONE;
}

bool DoomMapSectorViewer::drawsTheMap() const
{
    return selected >= 0;
}

const DoomSector *DoomMapSectorViewer::getSelectedSector() const
{
    return map == nullptr || selected < 0 ? nullptr : &map->getSectors().get(selected);
}

bool DoomMapSectorViewer::isSelected(int sectorIndex) const
{
    return hasSelection() && selected == (sectorIndex < 0 ? ALL : sectorIndex);
}

bool DoomMapSectorViewer::hasScrollingSurfaces() const
{
    return sector != nullptr && sector->hasScrollingSurfaces();
}

bool DoomMapSectorViewer::hasAnimatedImages() const
{
    return sector != nullptr && sector->hasAnimatedImages();
}

int DoomMapSectorViewer::pick(Camera *camera, double x, double y) const
{
    if ( map == nullptr || media == nullptr ) {
        return -1;
    }
    return DoomMapWallPicker(*map, *media).pickSector(camera, x, y);
}

void DoomMapSectorViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const
{
    if ( selected < 0 || map == nullptr ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    bool found = false;
    Vector2Di low;
    Vector2Di high;
    for ( int i = 0; i < map->getLines().size(); i++ ) {
        const DoomLine &line = map->getLines().get(i);
        if ( map->getLineSector(i, 0) != selected && map->getLineSector(i, 1) != selected ) {
            continue;
        }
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
        Vector3Dd(low.x() - SECTOR_MARGIN, low.y() - SECTOR_MARGIN, minimum.z()),
        Vector3Dd(high.x() + SECTOR_MARGIN, high.y() + SECTOR_MARGIN, maximum.z()));
}

void DoomMapSectorViewer::draw(Camera *camera, const RendererConfiguration &quality, int tic)
{
    releaseStale();
    if ( sector == nullptr || rest == nullptr ) {
        return;
    }
    const RendererConfiguration surfaces = surfacesOf(quality);
    sector->draw(camera, &surfaces, tic);
    rest->draw(camera, &quality, tic);
}

RendererConfiguration DoomMapSectorViewer::surfacesOf(const RendererConfiguration &quality)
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

void DoomMapSectorViewer::releaseStale()
{
    for ( int i = 0; i < stale.size(); i++ ) {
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
