#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/IntervalField.h"
#include "vsdk/toolkit/render/raymarching/SurfaceOctree.h"

SurfaceOctree::SurfaceOctree(const LipschitzField& field, const Vector3Dd& minimum, const Vector3Dd& maximum,
    int initialLevels, const IntervalField* intervalsRef)
    : numberOfLeaves(0)
{
    // The bounds of a solid may be rounded to its inside
    const Vector3Dd margin = maximum.subtract(minimum).multiply(1e-9);
    subdivide(field, intervalsRef, minimum.subtract(margin), maximum.add(margin), 0,
        java::Math::max(0, java::Math::min(initialLevels, MAXIMUM_INITIAL_LEVELS)));
}

bool SurfaceOctree::straddles(const LipschitzField& field, const Vector3Dd& minimum, const Vector3Dd& maximum)
{
    int inside = 0;
    for ( int i = 0; i < 8; i++ ) {
        const Vector3Dd corner(i & 1 ? maximum.x() : minimum.x(), i & 2 ? maximum.y() : minimum.y(),
            i & 4 ? maximum.z() : minimum.z());
        inside += field.fieldAt(corner) < 0 ? 1 : 0;
    }
    return inside > 0 && inside < 8;
}

bool SurfaceOctree::isEmpty(const LipschitzField& field, const IntervalField* intervalsRef, const Vector3Dd& minimum,
    const Vector3Dd& maximum)
{
    if ( intervalsRef != nullptr ) {
        return IntervalField::excludesZero(intervalsRef->encloseField(
            FloatingInterval::spanning(minimum.x(), maximum.x()),
            FloatingInterval::spanning(minimum.y(), maximum.y()),
            FloatingInterval::spanning(minimum.z(), maximum.z())));
    }
    // [KALR1989], equation 8
    const Vector3Dd center = minimum.add(maximum).multiply(0.5);
    const double radius = maximum.subtract(minimum).length() * 0.5;
    return java::Math::abs(field.fieldAt(center)) > field.lipschitzConstant(center, radius) * radius;
}

/**
[KALR1989], figure 7
@return the index of the node of the box, or -1 if it has no surface
*/
int SurfaceOctree::subdivide(const LipschitzField& field, const IntervalField* intervalsRef,
    const Vector3Dd& minimum, const Vector3Dd& maximum, int level, int initialLevels)
{
    Node node;
    node.minimum = minimum;
    node.maximum = maximum;
    if ( level < initialLevels || !straddles(field, minimum, maximum) ) {
        const Vector3Dd center = minimum.add(maximum).multiply(0.5);
        if ( isEmpty(field, intervalsRef, minimum, maximum) ) {
            return -1;
        }
        if ( level < initialLevels + EXTRA_LEVELS ) {
            for ( int i = 0; i < 8; i++ ) {
                const Vector3Dd a(i & 1 ? center.x() : minimum.x(), i & 2 ? center.y() : minimum.y(),
                    i & 4 ? center.z() : minimum.z());
                const Vector3Dd b(i & 1 ? maximum.x() : center.x(), i & 2 ? maximum.y() : center.y(),
                    i & 4 ? maximum.z() : center.z());
                const int child = subdivide(field, intervalsRef, a, b, level + 1, initialLevels);
                if ( child < 0 ) {
                    continue;
                }
                // Figure 14: the box shrinks to those of its children
                const Vector3Dd& p = nodes.get(child).minimum;
                const Vector3Dd& q = nodes.get(child).maximum;
                if ( node.numberOfChildren == 0 ) {
                    node.minimum = p;
                    node.maximum = q;
                }
                node.minimum = Vector3Dd(java::Math::min(node.minimum.x(), p.x()),
                    java::Math::min(node.minimum.y(), p.y()), java::Math::min(node.minimum.z(), p.z()));
                node.maximum = Vector3Dd(java::Math::max(node.maximum.x(), q.x()),
                    java::Math::max(node.maximum.y(), q.y()), java::Math::max(node.maximum.z(), q.z()));
                node.children[node.numberOfChildren++] = child;
            }
            if ( node.numberOfChildren == 0 ) {
                return -1;
            }
        }
    }
    numberOfLeaves += node.numberOfChildren == 0 ? 1 : 0;
    nodes.add(node);
    return (int)nodes.size() - 1;
}

SurfaceOctree::Traversal::Traversal(const SurfaceOctree& octree, const Vector3Dd& origin,
    const Vector3Dd& direction, double firstT, double lastT)
    : octree(octree), origin(origin), direction(direction), firstT(firstT), lastT(lastT), count(0)
{
    if ( octree.nodes.size() > 0 ) {
        add((int)octree.nodes.size() - 1);
    }
}

/** Adds a node, if the ray crosses it, before the nearer ones that were added since the last `next` */
void SurfaceOctree::Traversal::add(int node)
{
    const Node& box = octree.nodes.get(node);
    const double o[3] = {origin.x(), origin.y(), origin.z()};
    const double d[3] = {direction.x(), direction.y(), direction.z()};
    const double low[3] = {box.minimum.x(), box.minimum.y(), box.minimum.z()};
    const double high[3] = {box.maximum.x(), box.maximum.y(), box.maximum.z()};
    Pending entry = {node, firstT, lastT};
    for ( int i = 0; i < 3; i++ ) {
        if ( d[i] == 0 ) {
            if ( o[i] < low[i] || o[i] > high[i] ) {
                return;
            }
            continue;
        }
        const double a = (low[i] - o[i]) / d[i];
        const double b = (high[i] - o[i]) / d[i];
        entry.nearT = java::Math::max(entry.nearT, java::Math::min(a, b));
        entry.farT = java::Math::min(entry.farT, java::Math::max(a, b));
    }
    if ( entry.nearT > entry.farT ) {
        return;
    }
    // The boxes are disjoint, so the older entries are all farther than this one
    int i = count++;
    for ( ; i > 0 && pending[i - 1].nearT < entry.nearT; i-- ) {
        pending[i] = pending[i - 1];
    }
    pending[i] = entry;
}

bool SurfaceOctree::Traversal::next(double& outNearT, double& outFarT)
{
    while ( count > 0 ) {
        const Pending entry = pending[--count];
        const Node& node = octree.nodes.get(entry.node);
        if ( node.numberOfChildren == 0 ) {
            outNearT = entry.nearT;
            outFarT = entry.farT;
            return true;
        }
        for ( int i = 0; i < node.numberOfChildren; i++ ) {
            add(node.children[i]);
        }
    }
    return false;
}
