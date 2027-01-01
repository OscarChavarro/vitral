#include "vsdk/toolkit/environment/geometry/doom/DoomBspPartitionLine.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ConvexWindowPolygonClipper.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/HomogeneousHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ScreenPolygon.h"

DoomBspPartitionLine *DoomBspPartitionLine::clip(const DoomBspNode &node, const Bounds2Di &window)
{
    int i;
    const unsigned long mask = ScreenPolygon::attributeBit(PolygonVertex::SX) |
                               ScreenPolygon::attributeBit(PolygonVertex::SY) |
                               ScreenPolygon::attributeBit(PolygonVertex::SW);
    const Vector2Di &origin = node.getPartitionOrigin();
    const Vector2Di &direction = node.getPartitionDirection();
    const double length = Math::hypot((double)direction.x(), (double)direction.y());

    if (length == 0.0)
    {
        return NULL;
    }
    const Vector2Dd unit(direction.x() / length, direction.y() / length);
    const Vector2Di &minimum = window.getMinimum();
    const Vector2Di &maximum = window.getMaximum();
    // Every point of the window projects on the line nearer to the origin than this
    const double reach = Math::hypot((minimum.x() + maximum.x()) / 2.0 - origin.x(),
                                     (minimum.y() + maximum.y()) / 2.0 - origin.y()) +
                         Math::hypot((double)(maximum.x() - minimum.x()), (double)(maximum.y() - minimum.y())) + 1.0;

    PolygonVertex ends[2];
    ends[0] = vertexAt(origin.x() - reach * unit.x(), origin.y() - reach * unit.y());
    ends[1] = vertexAt(origin.x() + reach * unit.x(), origin.y() + reach * unit.y());
    HomogeneousHalfSpace sides[4];
    sides[0] = HomogeneousHalfSpace(-1.0, 0.0, 0.0, (double)minimum.x());
    sides[1] = HomogeneousHalfSpace(1.0, 0.0, 0.0, (double)-maximum.x());
    sides[2] = HomogeneousHalfSpace(0.0, -1.0, 0.0, (double)minimum.y());
    sides[3] = HomogeneousHalfSpace(0.0, 1.0, 0.0, (double)-maximum.y());
    const ScreenPolygon clipped = ConvexWindowPolygonClipper::clipToHalfSpaces(ScreenPolygon(2, mask, ends), sides, 4);
    if (clipped.getNumberOfVertices() == 0)
    {
        return NULL;
    }

    Vector2Dd first;
    Vector2Dd last;
    double firstDistance = 0.0;
    double lastDistance = 0.0;
    for (i = 0; i < clipped.getNumberOfVertices(); i++)
    {
        const PolygonVertex &vertex = clipped.getVertex(i);
        const Vector2Dd point(vertex.getSx() / vertex.getSw(), vertex.getSy() / vertex.getSw());
        const double distance = (point.x() - origin.x()) * unit.x() + (point.y() - origin.y()) * unit.y();
        if (i == 0 || distance < firstDistance)
        {
            firstDistance = distance;
            first = point;
        }
        if (i == 0 || distance > lastDistance)
        {
            lastDistance = distance;
            last = point;
        }
    }
    return new DoomBspPartitionLine(first, last);
}

PolygonVertex DoomBspPartitionLine::vertexAt(double x, double y)
{
    return PolygonVertex(x, y, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
}
