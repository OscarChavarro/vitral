#include <glad/gl.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapLinePicker.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "viewer/DoomMapLineViewer.h"
#include "viewer/DoomMapScene.h"

constexpr double DoomMapLineViewer::CONTEXT_DISTANCE;
constexpr int DoomMapLineViewer::NONE;
constexpr int DoomMapLineViewer::ALL;

DoomMapLineViewer::DoomMapLineViewer()
    : labelImageProvider(), renderer(&labelImageProvider), frames(), columns(), selected(NONE), picker(nullptr),
      noted(), hasNote(false)
{
}

DoomMapLineViewer::~DoomMapLineViewer()
{
    delete picker;
}

void DoomMapLineViewer::setMap(const DoomMap &map)
{
    frames = DoomMapLineFrame::framesOf(map);
    columns = DoomMapVertexColumn::columnsOf(map);
    delete picker;
    picker = nullptr;
    unselectAllLines();
}

void DoomMapLineViewer::selectAllLines()
{
    selected = ALL;
    hasNote = false;
}

void DoomMapLineViewer::selectLine(int index)
{
    unselectAllLines();
    if ( index >= 0 && index < frames.size() ) {
        selected = index;
    }
}

void DoomMapLineViewer::unselectAllLines()
{
    selected = NONE;
    hasNote = false;
}

bool DoomMapLineViewer::hasSelection() const
{
    return selected != NONE;
}

bool DoomMapLineViewer::isSelected(int line) const
{
    return hasSelection() && selected == (line < 0 ? ALL : line);
}

int DoomMapLineViewer::pick(Camera *camera, const DoomMapScene &scene, double x, double y)
{
    if ( picker == nullptr ) {
        const DoomMapSurfaces surfaces = scene.createSurfaces();
        picker = new DoomMapLinePicker(frames);
        for ( int i = 0; i < surfaces.getSurfaceCount(); i++ ) {
            picker->addSurface(surfaces.getSurface(i));
        }
    }
    DoomMapLinePick pick;
    hasNote = false;
    if ( !picker->pick(camera, x, y, &pick) ) {
        return -1;
    }
    if ( pick.getKind() != DoomMapLinePick::MAP_LINE ) {
        noted = pick;
        hasNote = true;
        return -1;
    }
    return pick.getLine();
}

void DoomMapLineViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const
{
    if ( selected < 0 ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    const Vector2Di &start = frames.get(selected).getStart().getPosition();
    const Vector2Di &end = frames.get(selected).getEnd().getPosition();
    DoomViewerPlanView::frame(camera,
        Vector3Dd(java::Math::min(start.x(), end.x()) - CONTEXT_DISTANCE,
            java::Math::min(start.y(), end.y()) - CONTEXT_DISTANCE, minimum.z()),
        Vector3Dd(java::Math::max(start.x(), end.x()) + CONTEXT_DISTANCE,
            java::Math::max(start.y(), end.y()) + CONTEXT_DISTANCE, maximum.z()));
}

void DoomMapLineViewer::draw(Camera *camera, bool overTheScene)
{
    if ( !hasSelection() ) {
        return;
    }
    if ( overTheScene ) {
        glClear(GL_DEPTH_BUFFER_BIT);
    }
    const Vector3Dd *position = hasNote ? &noted.getPosition() : nullptr;
    const java::String note = hasNote ? noted.getNote() : java::String();
    if ( selected >= 0 ) {
        renderer.drawOne(camera, frames.get(selected), position, note);
    }
    else {
        renderer.drawAll(camera, frames, columns, position, note);
    }
}

void DoomMapLineViewer::dispose()
{
    renderer.disposeGlResources();
}
