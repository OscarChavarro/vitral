package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.convexPolygonClipper.ReentrantPolygonClipper;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
The leaves where the lines through one portal go, for
`BinarySpacePartitionReachability`.
Mutable: it lives as long as the search of its portal.
*/
final class _BinarySpacePartitionPortalWalk {
    /** Of the tolerance: what a corner can be at the other side of a plane that separates two polygons */
    private static final double SLACK = 1.0e-3;

    private final ArrayList<_BinarySpacePartitionPortal> portals;
    /** For each leaf, the portals that go out of it */
    private final ArrayList<ArrayList<Integer>> exits;
    /** For each portal, the leaves that are not discarded yet */
    private final ArrayList<BinarySpacePartitionLeafSet> candidates;
    private final double tolerance;
    private final BinarySpacePartitionLeafSet reached;

    _BinarySpacePartitionPortalWalk(ArrayList<_BinarySpacePartitionPortal> portals,
        ArrayList<ArrayList<Integer>> exits, ArrayList<BinarySpacePartitionLeafSet> candidates, double tolerance,
        int leafCount)
    {
        this.portals = portals;
        this.exits = exits;
        this.candidates = candidates;
        this.tolerance = tolerance;
        reached = new BinarySpacePartitionLeafSet(leafCount);
    }

    BinarySpacePartitionLeafSet getReached()
    {
        return reached;
    }

    /** Called once */
    void start(int portal)
    {
        final _BinarySpacePartitionPortal first = portals.get(portal);
        reached.add(first.toLeaf());
        visit(first, first.toLeaf(), first.corners(), new ArrayList<>(), candidates.get(portal));
    }

    /**
    Goes on from a leaf
    @param source what is left of the first portal
    @param previous what is left of the portal where the lines entered; without corners when it is the first one
    @param possible the leaves that can be after the portals that were crossed
    */
    private void visit(_BinarySpacePartitionPortal first, int leaf, ArrayList<Vector3Dd> source,
        ArrayList<Vector3Dd> previous, BinarySpacePartitionLeafSet possible)
    {
        final ArrayList<Integer> leafExits = exits.get(leaf);
        for ( int i = 0; i < leafExits.size(); i++ ) {
            final _BinarySpacePartitionPortal next = portals.get(leafExits.get(i));
            if ( !possible.contains(next.toLeaf()) ) {
                continue;
            }
            final BinarySpacePartitionLeafSet rest = new BinarySpacePartitionLeafSet(possible);
            rest.retainAll(candidates.get(leafExits.get(i)));
            if ( reached.containsAll(rest) ) {
                // No new leaf that way
                continue;
            }
            ArrayList<Vector3Dd> target = ReentrantPolygonClipper.clipToHalfSpace(
                next.corners(), first.normal().multiply(-1), -first.distance(), tolerance);
            if ( target.isEmpty() ) {
                continue;
            }
            ArrayList<Vector3Dd> start = ReentrantPolygonClipper.clipToHalfSpace(
                source, next.normal(), next.distance(), tolerance);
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
            reached.add(next.toLeaf());
            visit(first, next.toLeaf(), start, target, rest);
        }
    }

    /** The part of the target where the lines from the source through the middle can arrive */
    private ArrayList<Vector3Dd> clipToLines(ArrayList<Vector3Dd> source, ArrayList<Vector3Dd> middle,
        ArrayList<Vector3Dd> target)
    {
        return clipToSeparators(middle, source, 1, clipToSeparators(source, middle, -1, target));
    }

    /**
    Cuts the target by the planes through an edge of one polygon and a corner of the other that have
    one polygon at each side
    @param side where the target is: 1 for the side of the polygon of the edges, -1 for the one of the corners
    */
    private ArrayList<Vector3Dd> clipToSeparators(ArrayList<Vector3Dd> edges, ArrayList<Vector3Dd> corners,
        double side, ArrayList<Vector3Dd> target)
    {
        ArrayList<Vector3Dd> rest = target;
        for ( int i = 0; i < edges.size(); i++ ) {
            final Vector3Dd start = edges.get(i);
            final Vector3Dd edge = edges.get((i + 1) % edges.size()).subtract(start);
            for ( int j = 0; j < corners.size() && !rest.isEmpty(); j++ ) {
                final Vector3Dd cross = edge.crossProduct(corners.get(j).subtract(start));
                final double length = cross.length();
                if ( length <= tolerance*edge.length() ) {
                    // The corner is on the line of the edge
                    continue;
                }
                Vector3Dd normal = cross.multiply(1/length);
                double distance = normal.dotProduct(start);
                final int edgesSide = getSideOf(edges, normal, distance);
                if ( edgesSide == 0 || getSideOf(corners, normal, distance) != -edgesSide ) {
                    continue;
                }
                // To the half-space where n . p <= d is the side of the target
                normal = normal.multiply(-side*edgesSide);
                distance *= -side*edgesSide;
                if ( isOver(rest, normal, distance) ) {
                    rest = ReentrantPolygonClipper.clipToHalfSpace(rest, normal, distance, tolerance);
                }
            }
        }
        return rest;
    }

    /** Something of a polygon is farther than the tolerance from the half-space n . p <= d */
    private boolean isOver(ArrayList<Vector3Dd> polygon, Vector3Dd normal, double distance)
    {
        for ( int i = 0; i < polygon.size(); i++ ) {
            if ( polygon.get(i).dotProduct(normal) - distance > tolerance ) {
                return true;
            }
        }
        return false;
    }

    /** 1 or -1 for the side of a plane that has all of a polygon; 0 when it is at both, or on the plane */
    private int getSideOf(ArrayList<Vector3Dd> polygon, Vector3Dd normal, double distance)
    {
        double lowest = 0;
        double highest = 0;
        for ( int i = 0; i < polygon.size(); i++ ) {
            final double height = polygon.get(i).dotProduct(normal) - distance;
            lowest = height < lowest ? height : lowest;
            highest = height > highest ? height : highest;
        }
        final double slack = SLACK*tolerance;
        if ( highest > slack ) {
            return lowest >= -slack ? 1 : 0;
        }
        return lowest < -slack ? -1 : 0;
    }
}
