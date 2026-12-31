#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionCell.h"

constexpr int BinarySpacePartitionCell::NO_PLANE;

static double
lengthOfNormal(const InfinitePlane &plane)
{
    const double length = plane.getCoefficients().length();
    if ( !(length > 0) ) {
        throw java::IllegalArgumentException("A plane without a normal does not divide a cell");
    }
    return length;
}

BinarySpacePartitionCell::BinarySpacePartitionCell(double tolerance): tolerance(tolerance)
{
    if ( !(tolerance > 0) ) {
        throw java::IllegalArgumentException("The tolerance of a cell is a positive length");
    }
}

BinarySpacePartitionCell
BinarySpacePartitionCell::ofBox(const AxisAlignedBoundingBox &box, double tolerance)
{
    BinarySpacePartitionCell cell(tolerance);
    if ( box.extent(0) <= tolerance || box.extent(1) <= tolerance || box.extent(2) <= tolerance ) {
        return cell;
    }
    const Vector3Dd ends[2] = {box.getMin(), box.getMax()};
    for ( int i = 0; i < 6; i++ ) {
        const int axis = i / 2;
        const int across = (axis + 1) % 3;
        const int up = (axis + 2) % 3;
        const int end = i % 2;
        java::ArrayList<Vector3Dd> polygon(4);
        for ( int k = 0; k < 4; k++ ) {
            // The other way around in the minimum, which is seen from its other side
            const int corner = end == 0 ? 3 - k : k;
            const int isAcross = corner == 1 || corner == 2;
            const int isUp = corner >= 2;
            polygon.add(ends[end].withComponent(across, ends[isAcross].component(across))
                .withComponent(up, ends[isUp].component(up)));
        }
        const double sign = end == 0 ? -1 : 1;
        cell.walls.add(_BinarySpacePartitionWall(Vector3Dd().withComponent(axis, sign),
            sign*ends[end].component(axis), NO_PLANE, polygon));
    }
    return cell;
}

BinarySpacePartitionCell
BinarySpacePartitionCell::ofElement(const BinarySpacePartitionTree &tree, const BinarySpacePartitionElement &element,
    double tolerance)
{
    // From the element to the root
    java::ArrayList<BinarySpacePartitionElement> path;
    path.add(element);
    for ( BinarySpacePartitionElement node = tree.getParent(element); !node.isNone(); node = tree.getParent(node) ) {
        path.add(node);
    }
    BinarySpacePartitionCell cell = ofBox(tree.getBounds(path.get(path.size() - 1)), tolerance);
    for ( long i = path.size() - 1; i > 0; i-- ) {
        cell = cell.cut(tree, path.get(i), tree.getChild(path.get(i), 0).equals(path.get(i - 1)) ? 0 : 1);
    }
    return cell;
}

BinarySpacePartitionCell
BinarySpacePartitionCell::cut(const BinarySpacePartitionTree &tree, const BinarySpacePartitionElement &node,
    int side) const
{
    const InfinitePlane &plane = tree.getPlaneOf(node);
    // The new wall looks to the side that goes away
    const double scale = (side == 0 ? -1 : 1)/lengthOfNormal(plane);
    return cut(plane.getCoefficients().multiply(scale), -scale*plane.getConstantCoefficient(),
        tree.getPlaneIndexOf(node));
}

/**
If a corner is out of the half-space `normal . p <= distance`
*/
bool
BinarySpacePartitionCell::goesOver(const Vector3Dd &normal, double distance) const
{
    for ( long i = 0; i < walls.size(); i++ ) {
        const java::ArrayList<Vector3Dd> &polygon = walls.get(i).getPolygon();
        for ( long k = 0; k < polygon.size(); k++ ) {
            if ( polygon.get(k).dotProduct(normal) > distance + tolerance ) {
                return true;
            }
        }
    }
    return false;
}

/**
The part where `normal . p <= distance`
*/
BinarySpacePartitionCell
BinarySpacePartitionCell::cut(const Vector3Dd &normal, double distance, int planeIndex) const
{
    if ( !goesOver(normal, distance) ) {
        return *this;
    }
    BinarySpacePartitionCell part(tolerance);
    for ( long i = 0; i < walls.size(); i++ ) {
        const _BinarySpacePartitionWall &wall = walls.get(i);
        const java::ArrayList<Vector3Dd> polygon = clip(wall.getPolygon(), normal, distance);
        if ( !polygon.isEmpty() ) {
            part.walls.add(_BinarySpacePartitionWall(wall.getNormal(), wall.getDistance(), wall.getPlaneIndex(),
                polygon));
        }
    }
    if ( !part.walls.isEmpty() ) {
        const java::ArrayList<Vector3Dd> section = getSection(normal, distance);
        if ( !section.isEmpty() ) {
            part.walls.add(_BinarySpacePartitionWall(normal, distance, planeIndex, section));
        }
    }
    // Less than a tetrahedron does not close any space
    if ( part.walls.size() < 4 ) {
        part.walls.clear();
    }
    return part;
}

java::ArrayList<Vector3Dd>
BinarySpacePartitionCell::getSection(const InfinitePlane &plane) const
{
    const double scale = 1/lengthOfNormal(plane);
    return getSection(plane.getCoefficients().multiply(scale), -scale*plane.getConstantCoefficient());
}

/**
A square over the plane, larger than the cell, that all the walls cut
*/
java::ArrayList<Vector3Dd>
BinarySpacePartitionCell::getSection(const Vector3Dd &normal, double distance) const
{
    java::ArrayList<Vector3Dd> polygon(4);
    if ( isEmpty() ) {
        return polygon;
    }
    const AxisAlignedBoundingBox bounds = getBounds();
    const Vector3Dd center = bounds.centroid();
    const Vector3Dd middle = center.subtract(normal.multiply(center.dotProduct(normal) - distance));
    int axis = 0;  // The one that is the farthest from the normal
    for ( int i = 1; i < 3; i++ ) {
        if ( java::Math::abs(normal.component(i)) < java::Math::abs(normal.component(axis)) ) {
            axis = i;
        }
    }
    const Vector3Dd across = Vector3Dd().withComponent(axis, 1).crossProduct(normal).normalizedFast()
        .multiply(2*bounds.getMin().distance(bounds.getMax()));
    const Vector3Dd up = normal.crossProduct(across);
    polygon.add(middle.subtract(across).subtract(up));
    polygon.add(middle.add(across).subtract(up));
    polygon.add(middle.add(across).add(up));
    polygon.add(middle.subtract(across).add(up));
    for ( long i = 0; i < walls.size() && !polygon.isEmpty(); i++ ) {
        polygon = clip(polygon, walls.get(i).getNormal(), walls.get(i).getDistance());
    }
    return polygon;
}

/**
The part of a convex polygon where `normal . p <= distance`, without corners if
it is too thin
*/
java::ArrayList<Vector3Dd>
BinarySpacePartitionCell::clip(const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &normal,
    double distance) const
{
    java::ArrayList<Vector3Dd> kept(polygon.size() + 1);
    for ( long i = 0; i < polygon.size(); i++ ) {
        const Vector3Dd &corner = polygon.get(i);
        const Vector3Dd &next = polygon.get((i + 1) % polygon.size());
        const double height = corner.dotProduct(normal) - distance;
        const double nextHeight = next.dotProduct(normal) - distance;
        const bool isInside = height <= tolerance;
        if ( isInside ) {
            kept.add(corner);
        }
        // An edge that ends on the plane has its corner already
        if ( isInside != (nextHeight <= tolerance) && java::Math::min(height, nextHeight) < -tolerance ) {
            kept.add(corner.add(next.subtract(corner).multiply(height/(height - nextHeight))));
        }
    }
    java::ArrayList<Vector3Dd> corners(kept.size());
    for ( long i = 0; i < kept.size(); i++ ) {
        if ( kept.get(i).distance(kept.get((i + 1) % kept.size())) > tolerance ) {
            corners.add(kept.get(i));
        }
    }
    if ( corners.size() < 3 || isThin(corners) ) {
        corners.clear();
    }
    return corners;
}

bool
BinarySpacePartitionCell::isThin(const java::ArrayList<Vector3Dd> &polygon) const
{
    Vector3Dd doubleArea;
    double longest = 0;
    for ( long i = 0; i < polygon.size(); i++ ) {
        const Vector3Dd corner = polygon.get(i).subtract(polygon.get(0));
        const Vector3Dd next = polygon.get((i + 1) % polygon.size()).subtract(polygon.get(0));
        doubleArea = doubleArea.add(corner.crossProduct(next));
        longest = java::Math::max(longest, corner.distance(next));
    }
    return doubleArea.length() <= 2*tolerance*longest;
}

AxisAlignedBoundingBox
BinarySpacePartitionCell::getBounds() const
{
    AxisAlignedBoundingBox bounds = AxisAlignedBoundingBox::empty();
    for ( long i = 0; i < walls.size(); i++ ) {
        const java::ArrayList<Vector3Dd> &polygon = walls.get(i).getPolygon();
        for ( long k = 0; k < polygon.size(); k++ ) {
            bounds = bounds.expandedBy(polygon.get(k));
        }
    }
    return bounds;
}

double
BinarySpacePartitionCell::getVolume() const
{
    double volume = 0;
    // The pyramids from the center of the box to each wall
    const Vector3Dd center = getBounds().centroid();
    for ( long i = 0; i < walls.size(); i++ ) {
        const java::ArrayList<Vector3Dd> &polygon = walls.get(i).getPolygon();
        const Vector3Dd first = polygon.get(0).subtract(center);
        for ( long k = 1; k + 1 < polygon.size(); k++ ) {
            volume += first.dotProduct(polygon.get(k).subtract(center)
                .crossProduct(polygon.get(k + 1).subtract(center)))/6;
        }
    }
    return volume;
}
