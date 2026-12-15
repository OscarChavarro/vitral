#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapVertexPicker.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "viewer/DoomMapScene.h"
#include "viewer/DoomMapVertexViewer.h"

const double DoomMapVertexViewer::CONTEXT_DISTANCE = 768.0;

DoomMapVertexViewer::DoomMapVertexViewer()
    : labelImageProvider(), renderer(&labelImageProvider), columns(), shown(), selected(NONE), picker(NULL),
      noted(), hasNote(FALSE)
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
    picker = NULL;
    unselectAllVertices();
}

void DoomMapVertexViewer::selectAllVertices()
{
    selected = ALL;
    hasNote = FALSE;
    shown = columns;
}

void DoomMapVertexViewer::selectVertex(long index)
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
    hasNote = FALSE;
    shown.clear();
}

BOOLEAN DoomMapVertexViewer::hasSelection() const
{
    return selected != NONE;
}

BOOLEAN DoomMapVertexViewer::isSelected(long vertex) const
{
    return hasSelection() && selected == (vertex < 0 ? (long)ALL : vertex);
}

long DoomMapVertexViewer::pick(Camera *camera, const DoomMapScene &scene, double x, double y)
{
    long i;

    if ( picker == NULL ) {
        const DoomMapSurfaces surfaces = scene.createSurfaces();
        picker = new DoomMapVertexPicker(columns);
        for ( i = 0; i < surfaces.getSurfaceCount(); i++ ) {
            picker->addSurface(surfaces.getSurface(i));
        }
    }
    DoomMapVertexPick pick;
    hasNote = FALSE;
    if ( !picker->pick(camera, x, y, &pick) ) {
        return -1;
    }
    if ( pick.getKind() != DoomMapVertexPick::MAP_VERTEX ) {
        noted = pick;
        hasNote = TRUE;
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

void DoomMapVertexViewer::draw(Camera *camera, BOOLEAN overTheScene)
{
    if ( shown.isEmpty() ) {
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
    renderer.draw(camera, shown, selected >= 0, notePosition, note);
}

void DoomMapVertexViewer::dispose()
{
    renderer.disposeGlResources();
}
