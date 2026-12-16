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
const double DoomMapLineViewer::SECTOR_MARGIN = 256.0;

DoomMapLineViewer::DoomMapLineViewer()
    : labelImageProvider(), renderer(&labelImageProvider), frames(), columns(), lines(), sides(), selectedSides(),
      sectorSides(), selected(NONE), withSides(FALSE), picker(NULL), noted(), hasNote(FALSE)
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
    lines = map.getLines();
    sides = DoomMapLineSideFrame::framesOf(map);
    delete picker;
    picker = NULL;
    unselectAll();
}

void DoomMapLineViewer::selectAllLines()
{
    unselectAll();
    selected = ALL;
}

void DoomMapLineViewer::selectLine(long index)
{
    unselectAll();
    if ( index >= 0 && index < frames.size() ) {
        selected = index;
    }
}

void DoomMapLineViewer::selectAllLineSides()
{
    unselectAll();
    selected = ALL;
    withSides = TRUE;
}

void DoomMapLineViewer::selectLineSide(long index)
{
    long i;

    unselectAll();
    for ( i = 0; i < sides.size(); i++ ) {
        if ( sides.get(i).getLineSide() == index ) {
            selectedSides.add(sides.get(i));
        }
    }
    if ( selectedSides.size() == 0 ) {
        return;
    }
    selected = index;
    withSides = TRUE;
    for ( i = 0; i < sides.size(); i++ ) {
        const DoomMapLineSideFrame &side = sides.get(i);
        if ( side.getSector() == selectedSides.get(0).getSector() && side.getLineSide() != index ) {
            sectorSides.add(side);
        }
    }
}

void DoomMapLineViewer::unselectAll()
{
    selected = NONE;
    withSides = FALSE;
    selectedSides.clear();
    sectorSides.clear();
    hasNote = FALSE;
}

BOOLEAN DoomMapLineViewer::hasSelection() const
{
    return selected != NONE;
}

BOOLEAN DoomMapLineViewer::hasLineSelection() const
{
    return hasSelection() && !withSides;
}

BOOLEAN DoomMapLineViewer::hasLineSideSelection() const
{
    return hasSelection() && withSides;
}

BOOLEAN DoomMapLineViewer::isLineSelected(long line) const
{
    return hasLineSelection() && selected == (line < 0 ? (long)ALL : line);
}

BOOLEAN DoomMapLineViewer::isLineSideSelected(long lineSide) const
{
    return hasLineSideSelection() && selected == (lineSide < 0 ? (long)ALL : lineSide);
}

long DoomMapLineViewer::pickLine(Camera *camera, const DoomMapScene &scene, double x, double y)
{
    DoomMapLinePick found;

    if ( !pick(camera, scene, x, y, &found) ) {
        return -1;
    }
    return found.getLine();
}

long DoomMapLineViewer::pickLineSide(Camera *camera, const DoomMapScene &scene, double x, double y)
{
    DoomMapLinePick found;

    if ( !pick(camera, scene, x, y, &found) ) {
        return -1;
    }
    const DoomLine &line = lines.get(found.getLine());
    const long side = line.hasSide(found.getSide()) ? found.getSide() : 1 - found.getSide();
    const BOOLEAN isSelected = isLineSideSelected(line.getSide(side));
    return line.getSide(isSelected && line.hasSide(1 - side) ? 1 - side : side);
}

BOOLEAN DoomMapLineViewer::pick(Camera *camera, const DoomMapScene &scene, double x, double y,
                                DoomMapLinePick *outPick)
{
    long i;
    BOOLEAN found;

    if ( picker == NULL ) {
        const DoomMapSurfaces surfaces = scene.createSurfaces();
        picker = new DoomMapLinePicker(frames);
        for ( i = 0; i < surfaces.getSurfaceCount(); i++ ) {
            picker->addSurface(surfaces.getSurface(i));
        }
    }
    hasNote = FALSE;
    if ( withSides ) {
        found = picker->pickSide(camera, x, y, outPick);
    }
    else {
        found = picker->pick(camera, x, y, outPick);
    }
    if ( !found ) {
        return FALSE;
    }
    if ( outPick->getKind() != DoomMapLinePick::MAP_LINE ) {
        noted = *outPick;
        hasNote = TRUE;
        return FALSE;
    }
    return TRUE;
}

void DoomMapLineViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const
{
    long i;

    if ( selected < 0 ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    ArrayList<DoomMapLineFrame> framed;
    if ( withSides ) {
        for ( i = 0; i < selectedSides.size(); i++ ) {
            framed.add(selectedSides.get(i).getFrame());
        }
        for ( i = 0; i < sectorSides.size(); i++ ) {
            framed.add(sectorSides.get(i).getFrame());
        }
    }
    else {
        framed.add(frames.get(selected));
    }
    Vector2Di low = framed.get(0).getStart().getPosition();
    Vector2Di high = low;
    for ( i = 0; i < framed.size(); i++ ) {
        const Vector2Di &start = framed.get(i).getStart().getPosition();
        const Vector2Di &end = framed.get(i).getEnd().getPosition();
        low = Vector2Di(Math::min(low.x(), Math::min(start.x(), end.x())),
                        Math::min(low.y(), Math::min(start.y(), end.y())));
        high = Vector2Di(Math::max(high.x(), Math::max(start.x(), end.x())),
                         Math::max(high.y(), Math::max(start.y(), end.y())));
    }
    const double distance = withSides ? SECTOR_MARGIN : CONTEXT_DISTANCE;
    DoomViewerPlanView::frame(camera, Vector3Dd(low.x() - distance, low.y() - distance, minimum.z()),
                              Vector3Dd(high.x() + distance, high.y() + distance, maximum.z()));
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
        const String array(withSides ? "sideDefs" : "lineDefs");
        note = noted.getNote(array);
        notePosition = &noted.getPosition();
    }
    if ( withSides && selected >= 0 ) {
        renderer.drawSide(camera, selectedSides, sectorSides, notePosition, note);
    }
    else if ( withSides ) {
        renderer.drawAllSides(camera, sides, columns, notePosition, note);
    }
    else if ( selected >= 0 ) {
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
