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
constexpr double DoomMapLineViewer::SECTOR_MARGIN;
constexpr int DoomMapLineViewer::NONE;
constexpr int DoomMapLineViewer::ALL;

DoomMapLineViewer::DoomMapLineViewer()
    : labelImageProvider(), renderer(&labelImageProvider), frames(), columns(), lines(), sides(),
      selectedSides(), sectorSides(), selected(NONE), withSides(false), picker(nullptr), noted(), hasNote(false)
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
    picker = nullptr;
    unselectAll();
}

void DoomMapLineViewer::selectAllLines()
{
    unselectAll();
    selected = ALL;
}

void DoomMapLineViewer::selectLine(int index)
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
    withSides = true;
}

void DoomMapLineViewer::selectLineSide(int index)
{
    unselectAll();
    for ( int i = 0; i < sides.size(); i++ ) {
        if ( sides.get(i).getLineSide() == index ) {
            selectedSides.add(sides.get(i));
        }
    }
    if ( selectedSides.isEmpty() ) {
        return;
    }
    selected = index;
    withSides = true;
    for ( int i = 0; i < sides.size(); i++ ) {
        const DoomMapLineSideFrame &side = sides.get(i);
        if ( side.getSector() == selectedSides.get(0).getSector() && side.getLineSide() != index ) {
            sectorSides.add(side);
        }
    }
}

void DoomMapLineViewer::unselectAll()
{
    selected = NONE;
    withSides = false;
    selectedSides.clear();
    sectorSides.clear();
    hasNote = false;
}

bool DoomMapLineViewer::hasSelection() const
{
    return selected != NONE;
}

bool DoomMapLineViewer::hasLineSelection() const
{
    return hasSelection() && !withSides;
}

bool DoomMapLineViewer::hasLineSideSelection() const
{
    return hasSelection() && withSides;
}

bool DoomMapLineViewer::isLineSelected(int line) const
{
    return hasLineSelection() && selected == (line < 0 ? ALL : line);
}

bool DoomMapLineViewer::isLineSideSelected(int lineSide) const
{
    return hasLineSideSelection() && selected == (lineSide < 0 ? ALL : lineSide);
}

int DoomMapLineViewer::pickLine(Camera *camera, const DoomMapScene &scene, double x, double y)
{
    DoomMapLinePick found;
    return pick(camera, scene, x, y, &found) ? found.getLine() : -1;
}

int DoomMapLineViewer::pickLineSide(Camera *camera, const DoomMapScene &scene, double x, double y)
{
    DoomMapLinePick found;
    if ( !pick(camera, scene, x, y, &found) ) {
        return -1;
    }
    const DoomLine &line = lines.get(found.getLine());
    const int side = line.hasSide(found.getSide()) ? found.getSide() : 1 - found.getSide();
    const bool isSelected = isLineSideSelected(line.getSide(side));
    return line.getSide(isSelected && line.hasSide(1 - side) ? 1 - side : side);
}

bool DoomMapLineViewer::pick(Camera *camera, const DoomMapScene &scene, double x, double y, DoomMapLinePick *outPick)
{
    if ( picker == nullptr ) {
        const DoomMapSurfaces surfaces = scene.createSurfaces();
        picker = new DoomMapLinePicker(frames);
        for ( int i = 0; i < surfaces.getSurfaceCount(); i++ ) {
            picker->addSurface(surfaces.getSurface(i));
        }
    }
    hasNote = false;
    if ( !(withSides ? picker->pickSide(camera, x, y, outPick) : picker->pick(camera, x, y, outPick)) ) {
        return false;
    }
    if ( outPick->getKind() != DoomMapLinePick::MAP_LINE ) {
        noted = *outPick;
        hasNote = true;
        return false;
    }
    return true;
}

void DoomMapLineViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const
{
    if ( selected < 0 ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    java::ArrayList<DoomMapLineFrame> framed;
    if ( withSides ) {
        for ( int i = 0; i < selectedSides.size(); i++ ) {
            framed.add(selectedSides.get(i).getFrame());
        }
        for ( int i = 0; i < sectorSides.size(); i++ ) {
            framed.add(sectorSides.get(i).getFrame());
        }
    }
    else {
        framed.add(frames.get(selected));
    }
    Vector2Di low = framed.get(0).getStart().getPosition();
    Vector2Di high = low;
    for ( int i = 0; i < framed.size(); i++ ) {
        const Vector2Di &start = framed.get(i).getStart().getPosition();
        const Vector2Di &end = framed.get(i).getEnd().getPosition();
        low = Vector2Di(java::Math::min(low.x(), java::Math::min(start.x(), end.x())),
            java::Math::min(low.y(), java::Math::min(start.y(), end.y())));
        high = Vector2Di(java::Math::max(high.x(), java::Math::max(start.x(), end.x())),
            java::Math::max(high.y(), java::Math::max(start.y(), end.y())));
    }
    const double distance = withSides ? SECTOR_MARGIN : CONTEXT_DISTANCE;
    DoomViewerPlanView::frame(camera,
        Vector3Dd(low.x() - distance, low.y() - distance, minimum.z()),
        Vector3Dd(high.x() + distance, high.y() + distance, maximum.z()));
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
    const java::String note = hasNote ? noted.getNote(withSides ? "sideDefs" : "lineDefs") : java::String();
    if ( withSides && selected >= 0 ) {
        renderer.drawSide(camera, selectedSides, sectorSides, position, note);
    }
    else if ( withSides ) {
        renderer.drawAllSides(camera, sides, columns, position, note);
    }
    else if ( selected >= 0 ) {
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
