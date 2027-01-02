#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLinkValidator.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_ConvexPolygon.h"

// Part of an area that the tolerance can hide
static const double FRACTION = 1.0e-4;
// Problems of one kind that are told one by one
static const int LARGEST_COUNT = 5;

java::ArrayList<java::String>
BinarySpacePartitionLinkValidator::validate(const BinarySpacePartitionSubdivision &subdivision,
    const BinarySpacePartitionLinks &links, const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons)
{
    java::ArrayList<java::String> problems;
    /// OWN: the cells, deleted in this function.
    java::ArrayList<BinarySpacePartitionCell *> cells;
    for ( int i = 0; i < subdivision.getTree().getLeafCount(); i++ ) {
        cells.add(new BinarySpacePartitionCell(subdivision.makeCell(i)));
    }
    checkPlaces(subdivision, links, cells, problems);
    checkWalls(subdivision, links, cells, problems);
    checkAreas(subdivision, links, polygons, problems);
    checkCovers(subdivision, links, polygons, problems);
    for ( long k = 0; k < cells.size(); k++ ) {
        delete cells.get(k);
    }
    return problems;
}

void
BinarySpacePartitionLinkValidator::checkPlaces(const BinarySpacePartitionSubdivision &subdivision,
    const BinarySpacePartitionLinks &links, const java::ArrayList<BinarySpacePartitionCell *> &cells,
    java::ArrayList<java::String> &problems)
{
    const double allowed = 4*subdivision.getTolerance();
    int count = 0;
    for ( int i = 0; i < links.getLinkCount(); i++ ) {
        const BinarySpacePartitionLink &link = links.getLink(i);
        const InfinitePlane &plane =
            subdivision.getTree().getPlaneOf(BinarySpacePartitionElement::ofNode(link.getNodeIndex()));
        bool isWrong = link.getLeaf(0) == link.getLeaf(1) ||
            !(_ConvexPolygon::areaVectorOf(link.getCorners()).dotProduct(plane.getCoefficients()) > 0);
        for ( int j = 0; j < link.getCorners().size(); j++ ) {
            const Vector3Dd &corner = link.getCorners().get(j);
            isWrong = isWrong || java::Math::abs(plane.pointDistance(corner)) > allowed;
            for ( int side = 0; side < 2; side++ ) {
                isWrong = isWrong || isOut(corner, *cells.get(link.getLeaf(side)), allowed);
            }
        }
        if ( isWrong && count++ < LARGEST_COUNT ) {
            problems.add(java::String::format("The link %d is not between the cells %d and %d", i, link.getLeaf(0),
                link.getLeaf(1)));
        }
    }
}

bool
BinarySpacePartitionLinkValidator::isOut(const Vector3Dd &point, const BinarySpacePartitionCell &cell, double allowed)
{
    for ( int i = 0; i < cell.getWallCount(); i++ ) {
        if ( point.subtract(cell.getWallPolygon(i).get(0)).dotProduct(cell.getWallNormal(i)) > allowed ) {
            return true;
        }
    }
    return false;
}

void
BinarySpacePartitionLinkValidator::checkWalls(const BinarySpacePartitionSubdivision &subdivision,
    const BinarySpacePartitionLinks &links, const java::ArrayList<BinarySpacePartitionCell *> &cells,
    java::ArrayList<java::String> &problems)
{
    int count = 0;
    for ( int i = 0; i < cells.size(); i++ ) {
        const BinarySpacePartitionCell &cell = *cells.get(i);
        double expected = 0;
        double length = 0;
        for ( int j = 0; j < cell.getWallCount(); j++ ) {
            if ( cell.getWallPlaneIndex(j) != BinarySpacePartitionCell::NO_PLANE ) {
                expected += _ConvexPolygon::areaOf(cell.getWallPolygon(j));
                length += _ConvexPolygon::perimeterOf(cell.getWallPolygon(j));
            }
        }
        double area = 0;
        for ( int k = 0; k < links.getLinksOf(i).size(); k++ ) {
            const java::ArrayList<Vector3Dd> &corners = links.getLink(links.getLinksOf(i).get(k)).getCorners();
            area += _ConvexPolygon::areaOf(corners);
            length += _ConvexPolygon::perimeterOf(corners);
        }
        const double allowed = FRACTION*expected + 4*subdivision.getTolerance()*length;
        if ( java::Math::abs(area - expected) > allowed && count++ < LARGEST_COUNT ) {
            problems.add(java::String::format("The walls of the cell %d have an area of %.6f, and its links of %.6f",
                i, expected, area));
        }
    }
}

void
BinarySpacePartitionLinkValidator::checkAreas(const BinarySpacePartitionSubdivision &subdivision,
    const BinarySpacePartitionLinks &links, const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons,
    java::ArrayList<java::String> &problems)
{
    java::ArrayList<double> areas;
    java::ArrayList<double> lengths;
    for ( int i = 0; i < polygons.size(); i++ ) {
        areas.add(0.0);
        lengths.add(0.0);
    }
    for ( int i = 0; i < links.getLinkCount(); i++ ) {
        const BinarySpacePartitionLink &link = links.getLink(i);
        for ( int j = 0; j < link.getPolygons().size(); j++ ) {
            const int polygon = link.getPolygons().get(j);
            areas.set(polygon, areas.get(polygon) + _ConvexPolygon::areaOf(link.getCorners()));
            lengths.set(polygon, lengths.get(polygon) + _ConvexPolygon::perimeterOf(link.getCorners()));
        }
    }
    int count = 0;
    for ( int i = 0; i < polygons.size(); i++ ) {
        const double expected = _ConvexPolygon::areaOf(polygons.get(i));
        const double allowed = FRACTION*expected +
            4*subdivision.getTolerance()*(lengths.get(i) + _ConvexPolygon::perimeterOf(polygons.get(i)));
        if ( java::Math::abs(areas.get(i) - expected) > allowed && count++ < LARGEST_COUNT ) {
            problems.add(java::String::format("The polygon %d has an area of %.6f, and its links of %.6f", i,
                expected, areas.get(i)));
        }
    }
}

/** The middle of a link is in the polygons that it says, and in no other */
void
BinarySpacePartitionLinkValidator::checkCovers(const BinarySpacePartitionSubdivision &subdivision,
    const BinarySpacePartitionLinks &links, const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons,
    java::ArrayList<java::String> &problems)
{
    const BinarySpacePartitionTree &tree = subdivision.getTree();
    int count = 0;
    for ( int i = 0; i < links.getLinkCount(); i++ ) {
        const BinarySpacePartitionLink &link = links.getLink(i);
        const int planeIndex = tree.getPlaneIndexOf(BinarySpacePartitionElement::ofNode(link.getNodeIndex()));
        const Vector3Dd normal = tree.getPlane(planeIndex).getCoefficients().normalized();
        const Vector3Dd middle = _ConvexPolygon::middleOf(link.getCorners());
        for ( int j = 0; j < polygons.size(); j++ ) {
            const double depth = subdivision.getPlaneIndexOf(j) != planeIndex ? -java::Double::MAX_VALUE :
                depthOf(middle, polygons.get(j), normal);
            const bool isWrong = link.getPolygons().contains(j) ? depth < -4*subdivision.getTolerance() :
                depth > 4*subdivision.getTolerance();
            if ( isWrong && count++ < LARGEST_COUNT ) {
                problems.add(java::String::format("The polygon %d covers the link %d only in part", j, i));
            }
        }
    }
}

/** How far a point of its plane is from the nearest edge, negative when it is out of the polygon */
double
BinarySpacePartitionLinkValidator::depthOf(const Vector3Dd &point, const java::ArrayList<Vector3Dd> &polygon,
    const Vector3Dd &normal)
{
    double depth = java::Double::MAX_VALUE;
    for ( int i = 0; i < polygon.size(); i++ ) {
        const Vector3Dd out = _ConvexPolygon::edgeNormalOf(polygon, i, normal);
        depth = java::Math::min(depth, polygon.get(i).subtract(point).dotProduct(out));
    }
    return depth;
}
