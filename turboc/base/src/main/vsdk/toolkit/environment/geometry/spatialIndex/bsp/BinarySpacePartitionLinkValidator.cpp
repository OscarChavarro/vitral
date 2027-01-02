#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLinkValidator.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_ConvexPolygon.h"

// Part of an area that the tolerance can hide
static const double FRACTION = 1.0e-4;
// Problems of one kind that are told one by one
static const int LARGEST_COUNT = 5;

ArrayList<String>
BinarySpacePartLinkValidator::validate(const BinarySpacePartitionSubdivision &subdivision,
    const BinarySpacePartitionLinks &links, const ArrayList<ArrayList<Vector3Dd> > &polygons)
{
    ArrayList<String> problems;
    /// OWN: the cells, deleted in this function.
    ArrayList<BinarySpacePartitionCell *> cells;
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
BinarySpacePartLinkValidator::checkPlaces(const BinarySpacePartitionSubdivision &subdivision,
    const BinarySpacePartitionLinks &links, const ArrayList<BinarySpacePartitionCell *> &cells,
    ArrayList<String> &problems)
{
    const double allowed = 4*subdivision.getTolerance();
    int count = 0;
    for ( int i = 0; i < links.getLinkCount(); i++ ) {
        const BinarySpacePartitionLink &link = links.getLink(i);
        const InfinitePlane &plane =
            subdivision.getTree().getPlaneOf(BinarySpacePartitionElement::ofNode(link.getNodeIndex()));
        BOOLEAN isWrong = link.getLeaf(0) == link.getLeaf(1) ||
            !(_ConvexPolygon::areaVectorOf(link.getCorners()).dotProduct(plane.getCoefficients()) > 0);
        for ( int j = 0; j < link.getCorners().size(); j++ ) {
            const Vector3Dd &corner = link.getCorners().get(j);
            isWrong = isWrong || Math::abs(plane.pointDistance(corner)) > allowed;
            for ( int side = 0; side < 2; side++ ) {
                isWrong = isWrong || isOut(corner, *cells.get(link.getLeaf(side)), allowed);
            }
        }
        if ( isWrong && count++ < LARGEST_COUNT ) {
            problems.add(String("The link ") + String::valueOf(i) + " is not between the cells " +
                String::valueOf(link.getLeaf(0)) + " and " + String::valueOf(link.getLeaf(1)));
        }
    }
}

BOOLEAN
BinarySpacePartLinkValidator::isOut(const Vector3Dd &point, const BinarySpacePartitionCell &cell, double allowed)
{
    for ( int i = 0; i < cell.getWallCount(); i++ ) {
        if ( point.subtract(cell.getWallPolygon(i).get(0)).dotProduct(cell.getWallNormal(i)) > allowed ) {
            return TRUE;
        }
    }
    return FALSE;
}

void
BinarySpacePartLinkValidator::checkWalls(const BinarySpacePartitionSubdivision &subdivision,
    const BinarySpacePartitionLinks &links, const ArrayList<BinarySpacePartitionCell *> &cells,
    ArrayList<String> &problems)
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
            const ArrayList<Vector3Dd> &corners = links.getLink(links.getLinksOf(i).get(k)).getCorners();
            area += _ConvexPolygon::areaOf(corners);
            length += _ConvexPolygon::perimeterOf(corners);
        }
        const double allowed = FRACTION*expected + 4*subdivision.getTolerance()*length;
        if ( Math::abs(area - expected) > allowed && count++ < LARGEST_COUNT ) {
            problems.add(String("The walls of the cell ") + String::valueOf(i) + " have an area of " +
                VSDK::formatDouble(expected, 6) + ", and its links of " + VSDK::formatDouble(area, 6));
        }
    }
}

void
BinarySpacePartLinkValidator::checkAreas(const BinarySpacePartitionSubdivision &subdivision,
    const BinarySpacePartitionLinks &links, const ArrayList<ArrayList<Vector3Dd> > &polygons,
    ArrayList<String> &problems)
{
    ArrayList<double> areas;
    ArrayList<double> lengths;
    int i;
    for ( i = 0; i < polygons.size(); i++ ) {
        areas.add(0.0);
        lengths.add(0.0);
    }
    for ( i = 0; i < links.getLinkCount(); i++ ) {
        const BinarySpacePartitionLink &link = links.getLink(i);
        for ( int j = 0; j < link.getPolygons().size(); j++ ) {
            const int polygon = link.getPolygons().get(j);
            areas.set(polygon, areas.get(polygon) + _ConvexPolygon::areaOf(link.getCorners()));
            lengths.set(polygon, lengths.get(polygon) + _ConvexPolygon::perimeterOf(link.getCorners()));
        }
    }
    int count = 0;
    for ( i = 0; i < polygons.size(); i++ ) {
        const double expected = _ConvexPolygon::areaOf(polygons.get(i));
        const double allowed = FRACTION*expected +
            4*subdivision.getTolerance()*(lengths.get(i) + _ConvexPolygon::perimeterOf(polygons.get(i)));
        if ( Math::abs(areas.get(i) - expected) > allowed && count++ < LARGEST_COUNT ) {
            problems.add(String("The polygon ") + String::valueOf(i) + " has an area of " +
                VSDK::formatDouble(expected, 6) + ", and its links of " + VSDK::formatDouble(areas.get(i), 6));
        }
    }
}

/** The middle of a link is in the polygons that it says, and in no other */
void
BinarySpacePartLinkValidator::checkCovers(const BinarySpacePartitionSubdivision &subdivision,
    const BinarySpacePartitionLinks &links, const ArrayList<ArrayList<Vector3Dd> > &polygons,
    ArrayList<String> &problems)
{
    const BinarySpacePartitionTree &tree = subdivision.getTree();
    int count = 0;
    for ( int i = 0; i < links.getLinkCount(); i++ ) {
        const BinarySpacePartitionLink &link = links.getLink(i);
        const int planeIndex = tree.getPlaneIndexOf(BinarySpacePartitionElement::ofNode(link.getNodeIndex()));
        const Vector3Dd normal = tree.getPlane(planeIndex).getCoefficients().normalized();
        const Vector3Dd middle = _ConvexPolygon::middleOf(link.getCorners());
        for ( int j = 0; j < polygons.size(); j++ ) {
            const double depth = subdivision.getPlaneIndexOf(j) != planeIndex ? -Double::MAX_VALUE :
                depthOf(middle, polygons.get(j), normal);
            const BOOLEAN isWrong = link.getPolygons().contains(j) ? depth < -4*subdivision.getTolerance() :
                depth > 4*subdivision.getTolerance();
            if ( isWrong && count++ < LARGEST_COUNT ) {
                problems.add(String("The polygon ") + String::valueOf(j) + " covers the link " + String::valueOf(i) +
                    " only in part");
            }
        }
    }
}

/** How far a point of its plane is from the nearest edge, negative when it is out of the polygon */
double
BinarySpacePartLinkValidator::depthOf(const Vector3Dd &point, const ArrayList<Vector3Dd> &polygon,
    const Vector3Dd &normal)
{
    double depth = Double::MAX_VALUE;
    for ( int i = 0; i < polygon.size(); i++ ) {
        const Vector3Dd out = _ConvexPolygon::edgeNormalOf(polygon, i, normal);
        depth = Math::min(depth, polygon.get(i).subtract(point).dotProduct(out));
    }
    return depth;
}
