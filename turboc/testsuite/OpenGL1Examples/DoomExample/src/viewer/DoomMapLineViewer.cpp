#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapLinePicker.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "viewer/DoomMapLineViewer.h"
#include "viewer/DoomMapScene.h"

const double DoomMapLineViewer::CONTEXT_DISTANCE = 512.0;

DoomMapLineViewer::DoomMapLineViewer()
    : labelImageProvider(), renderer(&labelImageProvider), frames(), columns(), selected(NONE), picker(NULL),
      noted(), hasNote(FALSE)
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
    picker = NULL;
    unselectAllLines();
}

void DoomMapLineViewer::selectAllLines()
{
    selected = ALL;
    hasNote = FALSE;
}

void DoomMapLineViewer::selectLine(long index)
{
    unselectAllLines();
    if ( index >= 0 && index < frames.size() ) {
        selected = index;
    }
}

void DoomMapLineViewer::unselectAllLines()
{
    selected = NONE;
    hasNote = FALSE;
}

BOOLEAN DoomMapLineViewer::hasSelection() const
{
    return selected != NONE;
}

BOOLEAN DoomMapLineViewer::isSelected(long line) const
{
    return hasSelection() && selected == (line < 0 ? (long)ALL : line);
}

long DoomMapLineViewer::pick(Camera *camera, const DoomMapScene &scene, double x, double y)
{
    long i;

    if ( picker == NULL ) {
        const DoomMapSurfaces surfaces = scene.createSurfaces();
        picker = new DoomMapLinePicker(frames);
        for ( i = 0; i < surfaces.getSurfaceCount(); i++ ) {
            picker->addSurface(surfaces.getSurface(i));
        }
    }
    DoomMapLinePick pick;
    hasNote = FALSE;
    if ( !picker->pick(camera, x, y, &pick) ) {
        return -1;
    }
    if ( pick.getKind() != DoomMapLinePick::MAP_LINE ) {
        noted = pick;
        hasNote = TRUE;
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
        Vector3Dd(Math::min(start.x(), end.x()) - CONTEXT_DISTANCE,
            Math::min(start.y(), end.y()) - CONTEXT_DISTANCE, minimum.z()),
        Vector3Dd(Math::max(start.x(), end.x()) + CONTEXT_DISTANCE,
            Math::max(start.y(), end.y()) + CONTEXT_DISTANCE, maximum.z()));
}

void DoomMapLineViewer::draw(Camera *camera, BOOLEAN overTheScene)
{
    if ( !hasSelection() ) {
        return;
    }
    if ( overTheScene ) {
        glClear(GL_DEPTH_BUFFER_BIT);
    }
    // C++ port note: no String temporaries in a conditional (gcc 2.7.2)
    String note;
    const Vector3Dd *notePosition = NULL;
    if ( hasNote ) {
        note = noted.getNote();
        notePosition = &noted.getPosition();
    }
    if ( selected >= 0 ) {
        renderer.drawOne(camera, frames.get(selected), notePosition, note);
    }
    else {
        renderer.drawAll(camera, frames, columns, notePosition, note);
    }
}

void DoomMapLineViewer::dispose()
{
    renderer.disposeGlResources();
}
