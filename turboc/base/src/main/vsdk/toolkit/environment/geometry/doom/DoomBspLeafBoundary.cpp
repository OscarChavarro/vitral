#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafBoundary.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

const double DoomBspLeafBoundary::ON_LINE = 0.01;

DoomBspLeafBoundary::DoomBspLeafBoundary()
    : leaf(0), corners(), lineSegments(), partitionNodes()
{
}

DoomBspLeafBoundary::DoomBspLeafBoundary(const DoomMap &map, const DoomBspTree &tree,
                                         const ArrayList<Vector2Dd> &polygon, long inLeaf)
    : leaf(inLeaf), corners(polygon), lineSegments(), partitionNodes()
{
    long i;

    for (i = 0; i < corners.size(); i++)
    {
        const Vector2Dd &start = corners.get(i);
        const Vector2Dd &end = corners.get((i + 1) % corners.size());
        const long lineSegment = findLineSegment(map, start, end);
        lineSegments.add(lineSegment);
        if (lineSegment == NO_LINE_SEGMENT)
        {
            partitionNodes.add(findPartitionNode(tree, start, end));
        }
        else
        {
            partitionNodes.add(DoomBspTree::NO_NODE);
        }
    }
}

Vector2Dd DoomBspLeafBoundary::getCenter() const
{
    long i;
    double x = 0.0;
    double y = 0.0;

    if (corners.size() == 0)
    {
        return Vector2Dd(0.0, 0.0);
    }
    for (i = 0; i < corners.size(); i++)
    {
        x += corners.get(i).x();
        y += corners.get(i).y();
    }
    return Vector2Dd(x / corners.size(), y / corners.size());
}

long DoomBspLeafBoundary::findLineSegment(const DoomMap &map, const Vector2Dd &start, const Vector2Dd &end) const
{
    long i;
    const DoomBspLeaf &l = map.getLeaves().get(leaf);

    for (i = 0; i < l.getLineSegmentCount(); i++)
    {
        const long index = l.getFirstLineSegment() + i;
        if (index >= map.getLineSegments().size())
        {
            break;
        }
        const DoomBspLineSegment &seg = map.getLineSegments().get(index);
        const Vector2Di &origin = map.getVertices().get(seg.getStartVertex());
        const Vector2Di direction = map.getVertices().get(seg.getEndVertex()).subtract(origin);
        if (isOnLine(start, origin, direction) && isOnLine(end, origin, direction))
        {
            return index;
        }
    }
    return NO_LINE_SEGMENT;
}

long DoomBspLeafBoundary::findPartitionNode(const DoomBspTree &tree, const Vector2Dd &start,
                                            const Vector2Dd &end) const
{
    long node = tree.getLeafParent(leaf);
    long steps;

    for (steps = 0; node != DoomBspTree::NO_NODE && steps <= tree.getNumberOfNodes(); steps++)
    {
        const DoomBspNode &n = tree.getNode(node);
        if (isOnLine(start, n.getPartitionOrigin(), n.getPartitionDirection()) &&
            isOnLine(end, n.getPartitionOrigin(), n.getPartitionDirection()))
        {
            return node;
        }
        node = tree.getParent(node);
    }
    return DoomBspTree::NO_NODE;
}

BOOLEAN DoomBspLeafBoundary::isOnLine(const Vector2Dd &point, const Vector2Di &origin, const Vector2Di &direction)
{
    const double length = Math::sqrt((double)direction.x() * direction.x() +
                                     (double)direction.y() * direction.y());

    if (length == 0.0)
    {
        return FALSE;
    }
    const double cross = direction.x() * (point.y() - origin.y()) - direction.y() * (point.x() - origin.x());
    return Math::abs(cross) / length <= ON_LINE;
}
