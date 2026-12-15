#include <glad/gl.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapVertexPicker.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "viewer/DoomMapScene.h"
#include "viewer/DoomMapVertexViewer.h"

constexpr double DoomMapVertexViewer::CONTEXT_DISTANCE;
constexpr int DoomMapVertexViewer::NONE;
constexpr int DoomMapVertexViewer::ALL;

DoomMapVertexViewer::DoomMapVertexViewer()
    : labelImageProvider(), renderer(&labelImageProvider), columns(), shown(), selected(NONE), picker(nullptr),
      noted(), hasNote(false)
{
}

DoomMapVertexViewer::~DoomMapVertexViewer()
{
    delete picker;
}

void DoomMapVertexViewer::setMap(const DoomMap &map)
{
    columns = DoomMapVertexColumn::columnsOf(map);
    delete picker;
    picker = nullptr;
    unselectAllVertices();
}

void DoomMapVertexViewer::selectAllVertices()
{
    selected = ALL;
    hasNote = false;
    shown = columns;
}

void DoomMapVertexViewer::selectVertex(int index)
{
    unselectAllVertices();
    if ( index >= 0 && index < columns.size() ) {
        selected = index;
        shown.add(columns.get(index));
    }
}

void DoomMapVertexViewer::unselectAllVertices()
{
    selected = NONE;
    hasNote = false;
    shown.clear();
}

bool DoomMapVertexViewer::hasSelection() const
{
    return selected != NONE;
}

bool DoomMapVertexViewer::isSelected(int vertex) const
{
    return hasSelection() && selected == (vertex < 0 ? ALL : vertex);
}

int DoomMapVertexViewer::pick(Camera *camera, const DoomMapScene &scene, double x, double y)
{
    if ( picker == nullptr ) {
        const DoomMapSurfaces surfaces = scene.createSurfaces();
        picker = new DoomMapVertexPicker(columns);
        for ( int i = 0; i < surfaces.getSurfaceCount(); i++ ) {
            picker->addSurface(surfaces.getSurface(i));
        }
    }
    DoomMapVertexPick pick;
    hasNote = false;
    if ( !picker->pick(camera, x, y, &pick) ) {
        return -1;
    }
    if ( pick.getKind() != DoomMapVertexPick::MAP_VERTEX ) {
        noted = pick;
        hasNote = true;
        return -1;
    }
    return pick.getVertex();
}

void DoomMapVertexViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const
{
    if ( selected < 0 ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    const Vector2Di &position = columns.get(selected).getPosition();
    DoomViewerPlanView::frame(camera,
        Vector3Dd(position.x() - CONTEXT_DISTANCE, position.y() - CONTEXT_DISTANCE, minimum.z()),
        Vector3Dd(position.x() + CONTEXT_DISTANCE, position.y() + CONTEXT_DISTANCE, maximum.z()));
}

void DoomMapVertexViewer::draw(Camera *camera, bool overTheScene)
{
    if ( shown.isEmpty() ) {
        return;
    }
    if ( overTheScene ) {
        glClear(GL_DEPTH_BUFFER_BIT);
    }
    const java::String note = hasNote ? noted.getNote() : java::String();
    renderer.draw(camera, shown, selected >= 0, hasNote ? &noted.getPosition() : nullptr, note);
}

void DoomMapVertexViewer::dispose()
{
    renderer.disposeGlResources();
}
