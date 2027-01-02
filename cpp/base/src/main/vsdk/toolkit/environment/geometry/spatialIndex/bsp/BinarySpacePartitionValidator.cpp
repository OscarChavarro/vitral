#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ReentrantPolygonClipper.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionValidator.h"

// Part of a volume or of an area that the tolerance can hide
static const double FRACTION = 1.0e-4;
static const int POINTS = 2000;
// Problems of one kind that are told one by one
static const int LARGEST_COUNT = 5;

java::ArrayList<java::String>
BinarySpacePartitionValidator::validate(const BinarySpacePartitionSubdivision &subdivision,
    const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons)
{
    java::ArrayList<java::String> problems;
    /// OWN: the cells, deleted in this function.
    java::ArrayList<BinarySpacePartitionCell *> cells;
    for ( int i = 0; i < subdivision.getTree().getLeafCount(); i++ ) {
        cells.add(new BinarySpacePartitionCell(subdivision.makeCell(i)));
    }
    checkCells(subdivision, cells, problems);
    checkPolygons(subdivision, cells, polygons, problems);
    checkPoints(subdivision, cells, problems);
    for ( long k = 0; k < cells.size(); k++ ) {
        delete cells.get(k);
    }
    return problems;
}

void
BinarySpacePartitionValidator::checkCells(const BinarySpacePartitionSubdivision &subdivision,
    const java::ArrayList<BinarySpacePartitionCell *> &cells, java::ArrayList<java::String> &problems)
{
    const double tolerance = subdivision.getTolerance();
    const AxisAlignedBoundingBox domain = subdivision.getTree().getBounds(subdivision.getTree().getRoot());
    double volume = 0;
    int count = 0;
    for ( int i = 0; i < cells.size(); i++ ) {
        const BinarySpacePartitionCell &cell = *cells.get(i);
        volume += cell.getVolume();
        const bool isWrong = cell.isEmpty() || !(cell.getVolume() > 0) || !isConvex(cell, 4*tolerance);
        if ( isWrong && count++ < LARGEST_COUNT ) {
            problems.add(java::String::format("The cell %d is empty or not convex", i));
        }
    }
    const double expected = domain.extent(0)*domain.extent(1)*domain.extent(2);
    if ( java::Math::abs(volume - expected) > FRACTION*expected ) {
        problems.add(java::String::format("The cells have a volume of %.6f, and the domain of %.6f", volume, expected));
    }
}

bool
BinarySpacePartitionValidator::isConvex(const BinarySpacePartitionCell &cell, double tolerance)
{
    for ( int i = 0; i < cell.getWallCount(); i++ ) {
        const Vector3Dd &normal = cell.getWallNormal(i);
        const double distance = cell.getWallPolygon(i).get(0).dotProduct(normal);
        for ( int j = 0; j < cell.getWallCount(); j++ ) {
            for ( long k = 0; k < cell.getWallPolygon(j).size(); k++ ) {
                if ( cell.getWallPolygon(j).get(k).dotProduct(normal) > distance + tolerance ) {
                    return false;
                }
            }
        }
    }
    return true;
}

void
BinarySpacePartitionValidator::checkPolygons(const BinarySpacePartitionSubdivision &subdivision,
    const java::ArrayList<BinarySpacePartitionCell *> &cells,
    const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons, java::ArrayList<java::String> &problems)
{
    const double tolerance = subdivision.getTolerance();
    int crossings = 0;
    int uncovered = 0;
    for ( int i = 0; i < polygons.size(); i++ ) {
        const InfinitePlane &plane = subdivision.getTree().getPlane(subdivision.getPlaneIndexOf(i));
        double areas[2];
        areas[0] = 0;
        areas[1] = 0;
        for ( int j = 0; j < cells.size(); j++ ) {
            const BinarySpacePartitionCell &cell = *cells.get(j);
            if ( areApart(polygons.get(i), cell.getBounds(), tolerance) ) {
                continue;
            }
            const java::ArrayList<Vector3Dd> part = clip(polygons.get(i), cell, tolerance);
            if ( part.isEmpty() ) {
                continue;
            }
            double lowest;
            double highest;
            findHeights(cell, plane, &lowest, &highest);
            if ( lowest < -4*tolerance && highest > 4*tolerance ) {
                if ( crossings++ < LARGEST_COUNT ) {
                    problems.add(java::String::format("The polygon %d crosses the cell %d", i, j));
                }
                continue;
            }
            areas[highest > -lowest ? 0 : 1] += areaOf(part);
            if ( !subdivision.getPolygonsOf(j).contains(i) && areaOf(part) > tolerance ) {
                problems.add(java::String::format("The cell %d does not have the polygon %d", j, i));
            }
        }
        const double expected = areaOf(polygons.get(i));
        const double allowed = FRACTION*expected + 4*tolerance*perimeterOf(polygons.get(i));
        for ( int side = 0; side < 2; side++ ) {
            if ( java::Math::abs(areas[side] - expected) > allowed && uncovered++ < LARGEST_COUNT ) {
                problems.add(java::String::format("The polygon %d has an area of %.6f, and %.6f in the cells at its %s",
                    i, expected, areas[side], side == 0 ? "front" : "back"));
            }
        }
    }
}

bool
BinarySpacePartitionValidator::areApart(const java::ArrayList<Vector3Dd> &polygon,
    const AxisAlignedBoundingBox &box, double tolerance)
{
    for ( int axis = 0; axis < 3; axis++ ) {
        double low = java::Double::MAX_VALUE;
        double high = -java::Double::MAX_VALUE;
        for ( long i = 0; i < polygon.size(); i++ ) {
            low = java::Math::min(low, polygon.get(i).component(axis));
            high = java::Math::max(high, polygon.get(i).component(axis));
        }
        if ( high < box.getMin().component(axis) - tolerance || low > box.getMax().component(axis) + tolerance ) {
            return true;
        }
    }
    return false;
}

java::ArrayList<Vector3Dd>
BinarySpacePartitionValidator::clip(const java::ArrayList<Vector3Dd> &polygon, const BinarySpacePartitionCell &cell,
    double tolerance)
{
    java::ArrayList<Vector3Dd> part = polygon;
    for ( int i = 0; i < cell.getWallCount() && !part.isEmpty(); i++ ) {
        const Vector3Dd &normal = cell.getWallNormal(i);
        part = ReentrantPolygonClipper::clipToHalfSpace(part, normal,
            cell.getWallPolygon(i).get(0).dotProduct(normal), tolerance);
    }
    return part;
}

/**
The lowest and the highest place of a cell over a plane
*/
void
BinarySpacePartitionValidator::findHeights(const BinarySpacePartitionCell &cell, const InfinitePlane &plane,
    double *lowestRef, double *highestRef)
{
    *lowestRef = java::Double::MAX_VALUE;
    *highestRef = -java::Double::MAX_VALUE;
    for ( int i = 0; i < cell.getWallCount(); i++ ) {
        for ( long k = 0; k < cell.getWallPolygon(i).size(); k++ ) {
            const double height = plane.pointDistance(cell.getWallPolygon(i).get(k));
            *lowestRef = java::Math::min(*lowestRef, height);
            *highestRef = java::Math::max(*highestRef, height);
        }
    }
}

double
BinarySpacePartitionValidator::areaOf(const java::ArrayList<Vector3Dd> &polygon)
{
    Vector3Dd sum;
    for ( long i = 2; i < polygon.size(); i++ ) {
        const Vector3Dd first = polygon.get(i - 1).subtract(polygon.get(0));
        sum = sum.add(first.crossProduct(polygon.get(i).subtract(polygon.get(0))));
    }
    return sum.length()/2;
}

double
BinarySpacePartitionValidator::perimeterOf(const java::ArrayList<Vector3Dd> &polygon)
{
    double length = 0;
    for ( long i = 0; i < polygon.size(); i++ ) {
        length += polygon.get(i).distance(polygon.get((i + 1) % polygon.size()));
    }
    return length;
}

/**
The tree and a search in all the cells find the same one. A point near a wall can be of its two cells
*/
void
BinarySpacePartitionValidator::checkPoints(const BinarySpacePartitionSubdivision &subdivision,
    const java::ArrayList<BinarySpacePartitionCell *> &cells, java::ArrayList<java::String> &problems)
{
    const AxisAlignedBoundingBox domain = subdivision.getTree().getBounds(subdivision.getTree().getRoot());
    java::Random random(1);
    int count = 0;
    for ( int i = 0; i < POINTS; i++ ) {
        // One by one, because the arguments of a call have no order
        const double x = domain.getMin().x() + random.nextDouble()*domain.extent(0);
        const double y = domain.getMin().y() + random.nextDouble()*domain.extent(1);
        const double z = domain.getMin().z() + random.nextDouble()*domain.extent(2);
        const Vector3Dd point(x, y, z);
        const int found = subdivision.getTree().findLeaf(point);
        for ( int j = 0; j < cells.size(); j++ ) {
            const double depth = depthOf(point, *cells.get(j));
            const bool isWrong = j == found ? depth < -4*subdivision.getTolerance() :
                depth > 4*subdivision.getTolerance();
            if ( isWrong && count++ < LARGEST_COUNT ) {
                problems.add(java::String::format("The point (%.4f, %.4f, %.4f) is of the cell %d, and not of the %d",
                    point.x(), point.y(), point.z(), j == found ? -1 : j, found));
            }
        }
    }
}

/**
How far a point is from the nearest wall, negative when it is out of the cell
*/
double
BinarySpacePartitionValidator::depthOf(const Vector3Dd &point, const BinarySpacePartitionCell &cell)
{
    double depth = java::Double::MAX_VALUE;
    for ( int i = 0; i < cell.getWallCount(); i++ ) {
        const Vector3Dd &normal = cell.getWallNormal(i);
        depth = java::Math::min(depth, cell.getWallPolygon(i).get(0).subtract(point).dotProduct(normal));
    }
    return depth;
}
