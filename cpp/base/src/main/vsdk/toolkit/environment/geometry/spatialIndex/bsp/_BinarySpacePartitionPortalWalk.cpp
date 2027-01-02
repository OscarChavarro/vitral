#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ReentrantPolygonClipper.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_BinarySpacePartitionPortalWalk.h"

const double _BinarySpacePartitionPortalWalk::SLACK = 1.0e-3;

_BinarySpacePartitionPortalWalk::_BinarySpacePartitionPortalWalk(
    const java::ArrayList<_BinarySpacePartitionPortal> &portals, const java::ArrayList<java::ArrayList<int>> &exits,
    const java::ArrayList<BinarySpacePartitionLeafSet> &candidates, double tolerance, int leafCount):
    portals(portals), exits(exits), candidates(candidates), tolerance(tolerance), reached(leafCount)
{
}

void
_BinarySpacePartitionPortalWalk::start(int portal)
{
    const _BinarySpacePartitionPortal &first = portals.get(portal);
    reached.add(first.getToLeaf());
    visit(first, first.getToLeaf(), first.getCorners(), java::ArrayList<Vector3Dd>(), candidates.get(portal));
}

/**
Goes on from a leaf
@param source what is left of the first portal
@param previous what is left of the portal where the lines entered; without corners when it is the first one
@param possible the leaves that can be after the portals that were crossed
*/
void
_BinarySpacePartitionPortalWalk::visit(const _BinarySpacePartitionPortal &first, int leaf,
    const java::ArrayList<Vector3Dd> &source, const java::ArrayList<Vector3Dd> &previous,
    const BinarySpacePartitionLeafSet &possible)
{
    const java::ArrayList<int> &leafExits = exits.get(leaf);
    for ( int i = 0; i < leafExits.size(); i++ ) {
        const _BinarySpacePartitionPortal &next = portals.get(leafExits.get(i));
        if ( !possible.contains(next.getToLeaf()) ) {
            continue;
        }
        BinarySpacePartitionLeafSet rest = possible;
        rest.retainAll(candidates.get(leafExits.get(i)));
        if ( reached.containsAll(rest) ) {
            // No new leaf that way
            continue;
        }
        java::ArrayList<Vector3Dd> target = ReentrantPolygonClipper::clipToHalfSpace(
            next.getCorners(), first.getNormal().multiply(-1), -first.getDistance(), tolerance);
        if ( target.isEmpty() ) {
            continue;
        }
        java::ArrayList<Vector3Dd> start = ReentrantPolygonClipper::clipToHalfSpace(
            source, next.getNormal(), next.getDistance(), tolerance);
        if ( start.isEmpty() ) {
            continue;
        }
        if ( !previous.isEmpty() ) {
            target = clipToLines(start, previous, target);
            if ( target.isEmpty() ) {
                continue;
            }
            start = clipToLines(target, previous, start);
            if ( start.isEmpty() ) {
                continue;
            }
        }
        reached.add(next.getToLeaf());
        visit(first, next.getToLeaf(), start, target, rest);
    }
}

/** The part of the target where the lines from the source through the middle can arrive */
java::ArrayList<Vector3Dd>
_BinarySpacePartitionPortalWalk::clipToLines(const java::ArrayList<Vector3Dd> &source,
    const java::ArrayList<Vector3Dd> &middle, const java::ArrayList<Vector3Dd> &target) const
{
    return clipToSeparators(middle, source, 1, clipToSeparators(source, middle, -1, target));
}

/**
Cuts the target by the planes through an edge of one polygon and a corner of the other that have
one polygon at each side
@param side where the target is: 1 for the side of the polygon of the edges, -1 for the one of the corners
*/
java::ArrayList<Vector3Dd>
_BinarySpacePartitionPortalWalk::clipToSeparators(const java::ArrayList<Vector3Dd> &edges,
    const java::ArrayList<Vector3Dd> &corners, double side, const java::ArrayList<Vector3Dd> &target) const
{
    java::ArrayList<Vector3Dd> rest = target;
    for ( int i = 0; i < edges.size(); i++ ) {
        const Vector3Dd &start = edges.get(i);
        const Vector3Dd edge = edges.get((i + 1) % edges.size()).subtract(start);
        for ( int j = 0; j < corners.size() && !rest.isEmpty(); j++ ) {
            const Vector3Dd cross = edge.crossProduct(corners.get(j).subtract(start));
            const double length = cross.length();
            if ( length <= tolerance*edge.length() ) {
                // The corner is on the line of the edge
                continue;
            }
            Vector3Dd normal = cross.multiply(1/length);
            double distance = normal.dotProduct(start);
            const int edgesSide = getSideOf(edges, normal, distance);
            if ( edgesSide == 0 || getSideOf(corners, normal, distance) != -edgesSide ) {
                continue;
            }
            // To the half-space where n . p <= d is the side of the target
            normal = normal.multiply(-side*edgesSide);
            distance *= -side*edgesSide;
            if ( isOver(rest, normal, distance) ) {
                rest = ReentrantPolygonClipper::clipToHalfSpace(rest, normal, distance, tolerance);
            }
        }
    }
    return rest;
}

/** Something of a polygon is farther than the tolerance from the half-space n . p <= d */
bool
_BinarySpacePartitionPortalWalk::isOver(const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &normal,
    double distance) const
{
    for ( int i = 0; i < polygon.size(); i++ ) {
        if ( polygon.get(i).dotProduct(normal) - distance > tolerance ) {
            return true;
        }
    }
    return false;
}

/** 1 or -1 for the side of a plane that has all of a polygon; 0 when it is at both, or on the plane */
int
_BinarySpacePartitionPortalWalk::getSideOf(const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &normal,
    double distance) const
{
    double lowest = 0;
    double highest = 0;
    for ( int i = 0; i < polygon.size(); i++ ) {
        const double height = polygon.get(i).dotProduct(normal) - distance;
        lowest = height < lowest ? height : lowest;
        highest = height > highest ? height : highest;
    }
    const double slack = SLACK*tolerance;
    if ( highest > slack ) {
        return lowest >= -slack ? 1 : 0;
    }
    return lowest < -slack ? -1 : 0;
}
