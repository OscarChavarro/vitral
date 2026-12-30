#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomBspLeafPainter.h"

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafBoundary.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/render/doom/DoomBspNodePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

const double DoomBspLeafPainter::WALL_WIDTH = 5.0;
const double DoomBspLeafPainter::OPENING_WIDTH = 3.0;
const double DoomBspLeafPainter::MARK_WIDTH = 3.0;
const double DoomBspLeafPainter::THIN_WIDTH = 1.5;
const double DoomBspLeafPainter::MARK_LENGTH = 12.0;
const double DoomBspLeafPainter::MARK_PROPORTION = 0.4;
const double DoomBspLeafPainter::DASH_LENGTH = 10.0;
const double DoomBspLeafPainter::LABEL_GAP = 8.0;
const double DoomBspLeafPainter::MINIMUM_NAMED_SIZE = 48.0;
const ColorRgb DoomBspLeafPainter::YELLOW(1.0, 1.0, 0.0);
const ColorRgb DoomBspLeafPainter::CYAN(0.0, 1.0, 1.0);
const ColorRgb DoomBspLeafPainter::WHITE(1.0, 1.0, 1.0);

void DoomBspLeafPainter::paintLeaf(Gizmo3DDrawList *outRef, const DoomMap &map, const DoomBspLeafBoundary &boundary,
                                   double height, const Camera &camera, BOOLEAN alone)
{
    const CameraRaySampler view(camera);
    const double nearPlane = camera.getNearPlaneDistance();
    ArrayList<Vector3Dd> triangles;
    long i;

    for (i = 0; i < boundary.getEdgeCount(); i++)
    {
        if (!boundary.isWall(i))
        {
            addDashes(&triangles, boundary.getEdgeStart(i), boundary.getEdgeEnd(i), height,
                      alone ? OPENING_WIDTH : THIN_WIDTH, view, nearPlane);
        }
    }
    addAll(outRef, &triangles, CYAN);

    const DoomBspLeaf &leaf = map.getLeaves().get(boundary.getLeaf());
    for (i = 0; i < leaf.getLineSegmentCount(); i++)
    {
        const long index = leaf.getFirstLineSegment() + i;
        if (index >= map.getLineSegments().size())
        {
            break;
        }
        const Vector2Dd start = startOf(map, index);
        const Vector2Dd end = endOf(map, index);
        DoomBspNodePainter::addBand(&triangles, start, end, height, alone ? WALL_WIDTH : THIN_WIDTH, TRUE, view,
                                    nearPlane);
        if (alone)
        {
            addMark(&triangles, start, end, height, view, nearPlane);
        }
    }
    addAll(outRef, &triangles, YELLOW);
}

void DoomBspLeafPainter::paintLabels(Gizmo2DDrawList *outRef, const DoomMap &map, const DoomBspLeafBoundary &boundary,
                                     double height, Camera *cameraRef, BOOLEAN alone)
{
    long i;

    if (boundary.getEdgeCount() == 0 || (!alone && !isWideOnTheScreen(boundary, height, cameraRef)))
    {
        return;
    }
    addLabel(outRef, boundary.getCenter(), height, cameraRef, getName(boundary.getLeaf()), WHITE);
    if (!alone)
    {
        return;
    }
    const CameraRaySampler view(*cameraRef);
    const double nearPlane = cameraRef->getNearPlaneDistance();
    const DoomBspLeaf &leaf = map.getLeaves().get(boundary.getLeaf());
    for (i = 0; i < leaf.getLineSegmentCount(); i++)
    {
        const long index = leaf.getFirstLineSegment() + i;
        if (index >= map.getLineSegments().size())
        {
            break;
        }
        const Vector2Dd start = startOf(map, index);
        const Vector2Dd end = endOf(map, index);
        const Vector2Dd middle = start.add(end).multiply(0.5);
        const double distance = (MARK_LENGTH + LABEL_GAP + FONT_SIZE / 2.0) *
            DoomBspNodePainter::unitsPerPixel(middle, height, view, nearPlane);
        addLabel(outRef, middle.add(rightOf(start, end).multiply(distance)), height, cameraRef, String::valueOf(index),
                 YELLOW);
    }
    for (i = 0; i < boundary.getEdgeCount(); i++)
    {
        if (boundary.isWall(i) || boundary.getEdgePartitionNode(i) == DoomBspTree::NO_NODE)
        {
            continue;
        }
        const Vector2Dd &start = boundary.getEdgeStart(i);
        const Vector2Dd &end = boundary.getEdgeEnd(i);
        const Vector2Dd middle = start.add(end).multiply(0.5);
        const double distance = (LABEL_GAP + FONT_SIZE / 2.0) *
            DoomBspNodePainter::unitsPerPixel(middle, height, view, nearPlane);
        String text("node ");
        text += String::valueOf(boundary.getEdgePartitionNode(i));
        // The polygon goes counterclockwise, so the inside of an edge is at its left
        addLabel(outRef, middle.subtract(rightOf(start, end).multiply(distance)), height, cameraRef, text, CYAN);
    }
}

void DoomBspLeafPainter::paintHud(Gizmo2DDrawList *outRef, const DoomMap &map, const DoomBspLeafBoundary &boundary)
{
    paintHud(outRef, map, boundary, -1);
}

void DoomBspLeafPainter::paintHud(Gizmo2DDrawList *outRef, const DoomMap &map, const DoomBspLeafBoundary &boundary,
                                  long selectedLineSegment)
{
    const ArrayList<String> rows = getHudRows(map, boundary);
    const long walls = countLineSegments(map, boundary.getLeaf());
    const long selectedRow = selectedLineSegment - map.getLeaves().get(boundary.getLeaf()).getFirstLineSegment() + 1;
    long i;

    for (i = 0; i < rows.size(); i++)
    {
        const BOOLEAN white = i == 0 || (i == selectedRow && i <= walls);
        /// BORROW: `CYAN`, `WHITE`, `YELLOW`; valid in this function; never deleted here.
        const ColorRgb *colorRef = &CYAN;
        if (white)
        {
            colorRef = &WHITE;
        }
        else if (i <= walls)
        {
            colorRef = &YELLOW;
        }
        outRef->addOverlayLabel(HUD_MARGIN, HUD_TOP + (i + 1) * HUD_ROW_HEIGHT, rows.get(i), *colorRef, HUD_FONT_SIZE,
                             Gizmo2DDrawList::Alignment::LOWER_LEFT);
    }
}

ArrayList<String> DoomBspLeafPainter::getHudRows(const DoomMap &map, const DoomBspLeafBoundary &boundary)
{
    ArrayList<String> rows;
    const long leafIndex = boundary.getLeaf();
    const DoomBspLeaf &leaf = map.getLeaves().get(leafIndex);
    const long count = countLineSegments(map, leafIndex);
    long i;
    String title("Sub sector ");

    // C++ port note: one String temporary per statement (gcc 2.7.2)
    title += getName(leafIndex);
    if (count > 0)
    {
        title += ", sector ";
        title += String::valueOf(map.getLeafSector(leafIndex));
    }
    rows.add(title);
    for (i = 0; i < count; i++)
    {
        const long index = leaf.getFirstLineSegment() + i;
        const DoomBspLineSegment &seg = map.getLineSegments().get(index);
        String row("seg ");
        row += String::valueOf(index);
        row += ": vertex ";
        row += String::valueOf(seg.getStartVertex());
        row += " to ";
        row += String::valueOf(seg.getEndVertex());
        row += ", lineDef ";
        row += String::valueOf(seg.getLine());
        if (seg.getSide() == 0)
        {
            row += ", front";
        }
        else
        {
            row += ", back";
        }
        rows.add(row);
    }
    for (i = 0; i < boundary.getEdgeCount(); i++)
    {
        if (!boundary.isWall(i))
        {
            const long node = boundary.getEdgePartitionNode(i);
            String row;
            if (node == DoomBspTree::NO_NODE)
            {
                row = "opening: box of the map";
            }
            else
            {
                row = "opening: partition of node ";
                row += String::valueOf(node);
            }
            rows.add(row);
        }
    }
    return rows;
}

double DoomBspLeafPainter::getFigureHeight(const DoomMap &map, long leaf)
{
    if (map.getLeaves().get(leaf).getLineSegmentCount() == 0)
    {
        return 0.0;
    }
    return map.getSectors().get(map.getLeafSector(leaf)).getFloorHeight();
}

String DoomBspLeafPainter::getName(long leaf)
{
    String name("s");

    name += String::valueOf(leaf);
    return name;
}

long DoomBspLeafPainter::countLineSegments(const DoomMap &map, long leafIndex)
{
    const DoomBspLeaf &leaf = map.getLeaves().get(leafIndex);
    const long available = map.getLineSegments().size() - leaf.getFirstLineSegment();
    const long count = leaf.getLineSegmentCount() < available ? leaf.getLineSegmentCount() : available;

    return count > 0 ? count : 0;
}

BOOLEAN DoomBspLeafPainter::isWideOnTheScreen(const DoomBspLeafBoundary &boundary, double height, Camera *cameraRef)
{
    double minimumX = Double::MAX_VALUE;
    double minimumY = Double::MAX_VALUE;
    double maximumX = -Double::MAX_VALUE;
    double maximumY = -Double::MAX_VALUE;
    long i;

    for (i = 0; i < boundary.getEdgeCount(); i++)
    {
        const Vector2Dd &corner = boundary.getEdgeStart(i);
        Vector3Dd pixel;
        if (!cameraRef->projectPoint(Vector3Dd(corner.x(), corner.y(), height), &pixel))
        {
            return FALSE;
        }
        minimumX = Math::min(minimumX, pixel.x());
        minimumY = Math::min(minimumY, pixel.y());
        maximumX = Math::max(maximumX, pixel.x());
        maximumY = Math::max(maximumY, pixel.y());
    }
    return maximumX - minimumX >= MINIMUM_NAMED_SIZE && maximumY - minimumY >= MINIMUM_NAMED_SIZE;
}

void DoomBspLeafPainter::addLabel(Gizmo2DDrawList *outRef, const Vector2Dd &point, double height, Camera *cameraRef,
                                  const String &text, const ColorRgb &color)
{
    Vector3Dd pixel;

    if (cameraRef->projectPoint(Vector3Dd(point.x(), point.y(), height), &pixel))
    {
        outRef->addOverlayLabel(pixel.x(), pixel.y(), text, color, FONT_SIZE, Gizmo2DDrawList::Alignment::CENTER);
    }
}

void DoomBspLeafPainter::addAll(Gizmo3DDrawList *outRef, ArrayList<Vector3Dd> *trianglesRef, const ColorRgb &color)
{
    if (trianglesRef->size() > 0)
    {
        outRef->addTriangles(*trianglesRef, color, 1.0);
        trianglesRef->clear();
    }
}

void DoomBspLeafPainter::addDashes(ArrayList<Vector3Dd> *trianglesRef, const Vector2Dd &start, const Vector2Dd &end,
                                   double height, double width, const CameraRaySampler &view, double nearPlane)
{
    const double length = end.subtract(start).length();
    double from;

    if (length == 0.0)
    {
        return;
    }
    const Vector2Dd middle = start.add(end).multiply(0.5);
    const double dash = Math::max(DASH_LENGTH * DoomBspNodePainter::unitsPerPixel(middle, height, view, nearPlane),
                                  length / (2.0 * MAXIMUM_DASHES));
    const Vector2Dd along = end.subtract(start).multiply(1.0 / length);
    for (from = 0.0; from < length; from += 2.0 * dash)
    {
        DoomBspNodePainter::addBand(trianglesRef, start.add(along.multiply(from)),
                                    start.add(along.multiply(Math::min(length, from + dash))), height, width, FALSE,
                                    view, nearPlane);
    }
}

void DoomBspLeafPainter::addMark(ArrayList<Vector3Dd> *trianglesRef, const Vector2Dd &start, const Vector2Dd &end,
                                 double height, const CameraRaySampler &view, double nearPlane)
{
    const double length = end.subtract(start).length();

    if (length == 0.0)
    {
        return;
    }
    const Vector2Dd middle = start.add(end).multiply(0.5);
    const double markLength =
        Math::min(MARK_LENGTH * DoomBspNodePainter::unitsPerPixel(middle, height, view, nearPlane),
                  MARK_PROPORTION * length);
    DoomBspNodePainter::addBand(trianglesRef, middle, middle.add(rightOf(start, end).multiply(markLength)), height,
                                MARK_WIDTH, FALSE, view, nearPlane);
}

Vector2Dd DoomBspLeafPainter::rightOf(const Vector2Dd &start, const Vector2Dd &end)
{
    const Vector2Dd direction = end.subtract(start);
    const double length = direction.length();

    if (length == 0.0)
    {
        return Vector2Dd(0.0, 0.0);
    }
    return Vector2Dd(direction.y() / length, -direction.x() / length);
}

Vector2Dd DoomBspLeafPainter::startOf(const DoomMap &map, long lineSegment)
{
    const Vector2Di &vertex = map.getVertices().get(map.getLineSegments().get(lineSegment).getStartVertex());

    return Vector2Dd(vertex.x(), vertex.y());
}

Vector2Dd DoomBspLeafPainter::endOf(const DoomMap &map, long lineSegment)
{
    const Vector2Di &vertex = map.getVertices().get(map.getLineSegments().get(lineSegment).getEndVertex());

    return Vector2Dd(vertex.x(), vertex.y());
}
