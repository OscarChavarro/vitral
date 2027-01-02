#include "vsdk/toolkit/common/VSDK.h"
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

ArrayList<String>
BinarySpacePartitionValidator::validate(const BinarySpacePartitionSubdivision &subdivision,
    const ArrayList<ArrayList<Vector3Dd> > &polygons)
{
    ArrayList<String> problems;
    /// OWN: the cells, deleted in this function.
    ArrayList<BinarySpacePartitionCell *> cells;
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
    const ArrayList<BinarySpacePartitionCell *> &cells, ArrayList<String> &problems)
{
    const double tolerance = subdivision.getTolerance();
    const AxisAlignedBoundingBox domain = subdivision.getTree().getBounds(subdivision.getTree().getRoot());
    double volume = 0;
    int count = 0;
    for ( int i = 0; i < cells.size(); i++ ) {
        const BinarySpacePartitionCell &cell = *cells.get(i);
        volume += cell.getVolume();
        const BOOLEAN isWrong = cell.isEmpty() || !(cell.getVolume() > 0) || !isConvex(cell, 4*tolerance);
        if ( isWrong && count++ < LARGEST_COUNT ) {
            problems.add(String("The cell ") + String::valueOf(i) + " is empty or not convex");
        }
    }
    const double expected = domain.extent(0)*domain.extent(1)*domain.extent(2);
    if ( Math::abs(volume - expected) > FRACTION*expected ) {
        problems.add(String("The cells have a volume of ") + VSDK::formatDouble(volume, 6) + ", and the domain of " +
            VSDK::formatDouble(expected, 6));
    }
}

BOOLEAN
BinarySpacePartitionValidator::isConvex(const BinarySpacePartitionCell &cell, double tolerance)
{
    for ( int i = 0; i < cell.getWallCount(); i++ ) {
        const Vector3Dd &normal = cell.getWallNormal(i);
        const double distance = cell.getWallPolygon(i).get(0).dotProduct(normal);
        for ( int j = 0; j < cell.getWallCount(); j++ ) {
            for ( long k = 0; k < cell.getWallPolygon(j).size(); k++ ) {
                if ( cell.getWallPolygon(j).get(k).dotProduct(normal) > distance + tolerance ) {
                    return FALSE;
                }
            }
        }
    }
    return TRUE;
}

void
BinarySpacePartitionValidator::checkPolygons(const BinarySpacePartitionSubdivision &subdivision,
    const ArrayList<BinarySpacePartitionCell *> &cells,
    const ArrayList<ArrayList<Vector3Dd> > &polygons, ArrayList<String> &problems)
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
            const ArrayList<Vector3Dd> part = clip(polygons.get(i), cell, tolerance);
            if ( part.isEmpty() ) {
                continue;
            }
            double lowest;
            double highest;
            findHeights(cell, plane, &lowest, &highest);
            if ( lowest < -4*tolerance && highest > 4*tolerance ) {
                if ( crossings++ < LARGEST_COUNT ) {
                    problems.add(String("The polygon ") + String::valueOf(i) + " crosses the cell " +
                        String::valueOf(j));
                }
                continue;
            }
            areas[highest > -lowest ? 0 : 1] += areaOf(part);
            if ( !subdivision.getPolygonsOf(j).contains(i) && areaOf(part) > tolerance ) {
                problems.add(String("The cell ") + String::valueOf(j) + " does not have the polygon " +
                    String::valueOf(i));
            }
        }
        const double expected = areaOf(polygons.get(i));
        const double allowed = FRACTION*expected + 4*tolerance*perimeterOf(polygons.get(i));
        for ( int side = 0; side < 2; side++ ) {
            if ( Math::abs(areas[side] - expected) > allowed && uncovered++ < LARGEST_COUNT ) {
                problems.add(String("The polygon ") + String::valueOf(i) + " has an area of " +
                    VSDK::formatDouble(expected, 6) + ", and " + VSDK::formatDouble(areas[side], 6) +
                        " in the cells at its " + String(side == 0 ? "front" : "back"));
            }
        }
    }
}

BOOLEAN
BinarySpacePartitionValidator::areApart(const ArrayList<Vector3Dd> &polygon,
    const AxisAlignedBoundingBox &box, double tolerance)
{
    for ( int axis = 0; axis < 3; axis++ ) {
        double low = Double::MAX_VALUE;
        double high = -Double::MAX_VALUE;
        for ( long i = 0; i < polygon.size(); i++ ) {
            low = Math::min(low, polygon.get(i).component(axis));
            high = Math::max(high, polygon.get(i).component(axis));
        }
        if ( high < box.getMin().component(axis) - tolerance || low > box.getMax().component(axis) + tolerance ) {
            return TRUE;
        }
    }
    return FALSE;
}

ArrayList<Vector3Dd>
BinarySpacePartitionValidator::clip(const ArrayList<Vector3Dd> &polygon, const BinarySpacePartitionCell &cell,
    double tolerance)
{
    ArrayList<Vector3Dd> part = polygon;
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
    *lowestRef = Double::MAX_VALUE;
    *highestRef = -Double::MAX_VALUE;
    for ( int i = 0; i < cell.getWallCount(); i++ ) {
        for ( long k = 0; k < cell.getWallPolygon(i).size(); k++ ) {
            const double height = plane.pointDistance(cell.getWallPolygon(i).get(k));
            *lowestRef = Math::min(*lowestRef, height);
            *highestRef = Math::max(*highestRef, height);
        }
    }
}

double
BinarySpacePartitionValidator::areaOf(const ArrayList<Vector3Dd> &polygon)
{
    Vector3Dd sum;
    for ( long i = 2; i < polygon.size(); i++ ) {
        const Vector3Dd first = polygon.get(i - 1).subtract(polygon.get(0));
        sum = sum.add(first.crossProduct(polygon.get(i).subtract(polygon.get(0))));
    }
    return sum.length()/2;
}

double
BinarySpacePartitionValidator::perimeterOf(const ArrayList<Vector3Dd> &polygon)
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
    const ArrayList<BinarySpacePartitionCell *> &cells, ArrayList<String> &problems)
{
    const AxisAlignedBoundingBox domain = subdivision.getTree().getBounds(subdivision.getTree().getRoot());
    Random random(1);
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
            const BOOLEAN isWrong = j == found ? depth < -4*subdivision.getTolerance() :
                depth > 4*subdivision.getTolerance();
            if ( isWrong && count++ < LARGEST_COUNT ) {
                problems.add(String("The point (") + VSDK::formatDouble(point.x(), 4) + ", " +
                    VSDK::formatDouble(point.y(), 4) + ", " + VSDK::formatDouble(point.z(), 4) +
                        ") is of the cell " + String::valueOf(j == found ? -1 : j) + ", and not of the " +
                            String::valueOf(found));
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
    double depth = Double::MAX_VALUE;
    for ( int i = 0; i < cell.getWallCount(); i++ ) {
        const Vector3Dd &normal = cell.getWallNormal(i);
        depth = Math::min(depth, cell.getWallPolygon(i).get(0).subtract(point).dotProduct(normal));
    }
    return depth;
}
