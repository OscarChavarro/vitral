package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
A segment inside of a region, from a corner where it is concave to another
place of its border.
*/
public final class _RegionCut
{
    private static final double ANGLE_TOLERANCE = 1.0e-6;

    private final int startContour;
    private final int startIndex;
    private final Vector2Dd end;
    private final double length;
    /// Place of the end: a corner, or the side that begins in it
    private final int endContour;
    private final int endIndex;
    private final boolean isEndCorner;
    private final boolean isSolvingBoth;

    private _RegionCut(int startContour, int startIndex, Vector2Dd end, double length,
        int endContour, int endIndex, boolean isEndCorner, boolean isSolvingBoth)
    {
        this.startContour = startContour;
        this.startIndex = startIndex;
        this.end = end;
        this.length = length;
        this.endContour = endContour;
        this.endIndex = endIndex;
        this.isEndCorner = isEndCorner;
        this.isSolvingBoth = isSolvingBoth;
    }

    /**
    @return null when the region is concave nowhere
    */
    /// BORROW: `region`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static _RegionCut findBest(ArrayList<ArrayList<Vector2Dd>> region, double tolerance)
    {
        /// OWN: new object; returned to the caller.
        _RegionCut best = null;
        for ( int i = 0; i < region.size(); i++ ) {
            ArrayList<Vector2Dd> contour = region.get(i);
            for ( int j = 0; j < contour.size(); j++ ) {
                if ( !isConcave(contour, j, tolerance) ) {
                    continue;
                }
                Vector2Dd corner = contour.get(j);
                _RegionCut[] cuts = {
                    shoot(region, i, j, _PlanarContours.direction(
                        _PlanarContours.previous(contour, j), corner), tolerance),
                    shoot(region, i, j, _PlanarContours.direction(
                        _PlanarContours.next(contour, j), corner), tolerance)};
                for ( int k = 0; k < cuts.length; k++ ) {
                    if ( cuts[k] != null && (best == null || cuts[k].isBetterThan(best, tolerance)) ) {
                        best = cuts[k];
                    }
                }
            }
        }
        return best;
    }

    /**
    Cuts the region.

    @param parts receives the two parts, or only one when the cut joins two
    contours
    */
    /// BORROW: `region`, `parts`: valid during the call.
    public void apply(ArrayList<ArrayList<Vector2Dd>> region, double tolerance,
        ArrayList<ArrayList<ArrayList<Vector2Dd>>> parts)
    {
        ArrayList<Vector2Dd> first = rotated(region.get(startContour), startIndex);
        if ( startContour == endContour ) {
            // From the start to the end, and from the end to the start
            int count = region.get(startContour).size();
            int place = (endIndex - startIndex + count) % count;
            ArrayList<Vector2Dd> before = new ArrayList<Vector2Dd>(first.subList(0, place + 1));
            ArrayList<Vector2Dd> after = new ArrayList<Vector2Dd>(first.subList(place + 1, count));
            if ( !isEndCorner ) {
                before.add(end);
            }
            after.add(0, end);
            after.add(first.get(0));
            // When the contour is a hole, one of them is still a hole
            ArrayList<ArrayList<Vector2Dd>> contours = new ArrayList<ArrayList<Vector2Dd>>();
            contours.add(before);
            contours.add(after);
            for ( int i = 0; i < region.size(); i++ ) {
                if ( i != startContour ) {
                    contours.add(region.get(i));
                }
            }
            parts.addAll(_PlanarContours.separate(contours, tolerance));
            return;
        }
        ArrayList<Vector2Dd> second = rotated(region.get(endContour), endIndex);
        ArrayList<Vector2Dd> joined = new ArrayList<Vector2Dd>();
        joined.add(first.get(0));
        joined.add(end);
        joined.addAll(second.subList(1, second.size()));
        if ( !isEndCorner ) {
            joined.add(second.get(0));
        }
        joined.add(end);
        joined.addAll(first);
        ArrayList<ArrayList<Vector2Dd>> part = new ArrayList<ArrayList<Vector2Dd>>();
        part.add(joined);
        for ( int i = 0; i < region.size(); i++ ) {
            if ( i != startContour && i != endContour ) {
                part.add(region.get(i));
            }
        }
        parts.add(part);
    }

    /// BORROW: `other`: valid during the call.
    private boolean isBetterThan(_RegionCut other, double tolerance)
    {
        if ( isSolvingBoth != other.isSolvingBoth ) {
            return isSolvingBoth;
        }
        return length < other.length - tolerance;
    }

    /// BORROW: `contour`: valid during the call.
    private static boolean isConcave(ArrayList<Vector2Dd> contour, int index, double tolerance)
    {
        Vector2Dd corner = contour.get(index);
        Vector2Dd before = _PlanarContours.previous(contour, index);
        Vector2Dd after = _PlanarContours.next(contour, index);
        if ( Vector2Dd.distance(before, corner) <= tolerance || Vector2Dd.distance(corner, after) <= tolerance ) {
            return false;
        }
        return turn(_PlanarContours.direction(corner, after), _PlanarContours.direction(corner, before)) >
            Math.PI + ANGLE_TOLERANCE;
    }

    /**
    @return the angle from one direction to another, counterclockwise, more
    than 0 and up to one turn
    */
    private static double turn(Vector2Dd from, Vector2Dd to)
    {
        double angle = Math.atan2(_PlanarContours.cross(from, to), _PlanarContours.dot(from, to));
        return angle <= ANGLE_TOLERANCE ? angle + 2.0 * Math.PI : angle;
    }

    /**
    @return whether a direction that leaves a corner goes into the region
    */
    /// BORROW: `contour`: valid during the call.
    private static boolean isGoingInside(ArrayList<Vector2Dd> contour, int index, Vector2Dd direction)
    {
        Vector2Dd corner = contour.get(index);
        Vector2Dd after = _PlanarContours.direction(corner, _PlanarContours.next(contour, index));
        Vector2Dd before = _PlanarContours.direction(corner, _PlanarContours.previous(contour, index));
        double angle = turn(after, direction);
        return angle < 2.0 * Math.PI - ANGLE_TOLERANCE && angle < turn(after, before) - ANGLE_TOLERANCE;
    }

    /// BORROW: `region`: valid during the call.
    private static _RegionCut shoot(ArrayList<ArrayList<Vector2Dd>> region, int startContour, int startIndex,
        Vector2Dd direction, double tolerance)
    {
        Vector2Dd start = region.get(startContour).get(startIndex);
        /// OWN: new object; returned to the caller.
        _RegionCut nearest = null;
        if ( !isGoingInside(region.get(startContour), startIndex, direction) ) {
            return null;
        }
        for ( int i = 0; i < region.size(); i++ ) {
            ArrayList<Vector2Dd> contour = region.get(i);
            for ( int j = 0; j < contour.size(); j++ ) {
                Vector2Dd corner = contour.get(j);
                Vector2Dd after = _PlanarContours.next(contour, j);
                double side1 = _PlanarContours.cross(direction, corner.subtract(start));
                double side2 = _PlanarContours.cross(direction, after.subtract(start));
                double distance;
                if ( Math.abs(side1) <= tolerance ) {
                    distance = _PlanarContours.dot(direction, corner.subtract(start));
                    if ( distance > tolerance && (nearest == null || distance < nearest.length - tolerance) &&
                         isGoingInside(contour, j, direction.multiply(-1.0)) ) {
                        nearest = new _RegionCut(startContour, startIndex, corner, distance, i, j, true,
                            isSolving(contour, j, direction.multiply(-1.0), tolerance));
                    }
                }
                else if ( side1 < 0.0 && side2 > tolerance ) {
                    // A side that has the start at its left
                    Vector2Dd point = corner.add(after.subtract(corner).multiply(side1 / (side1 - side2)));
                    distance = _PlanarContours.dot(direction, point.subtract(start));
                    if ( distance > tolerance && (nearest == null || distance < nearest.length - tolerance) ) {
                        nearest = new _RegionCut(
                            startContour, startIndex, point, distance, i, j, false, false);
                    }
                }
            }
        }
        return nearest;
    }

    /**
    @return whether a cut in this direction leaves a concave corner convex
    */
    /// BORROW: `contour`: valid during the call.
    private static boolean isSolving(ArrayList<Vector2Dd> contour, int index, Vector2Dd direction, double tolerance)
    {
        if ( !isConcave(contour, index, tolerance) ) {
            return false;
        }
        Vector2Dd corner = contour.get(index);
        Vector2Dd after = _PlanarContours.direction(corner, _PlanarContours.next(contour, index));
        Vector2Dd before = _PlanarContours.direction(corner, _PlanarContours.previous(contour, index));
        return turn(after, direction) <= Math.PI + ANGLE_TOLERANCE &&
            turn(direction, before) <= Math.PI + ANGLE_TOLERANCE;
    }

    /// BORROW: `contour`: valid during the call.
    private static ArrayList<Vector2Dd> rotated(ArrayList<Vector2Dd> contour, int first)
    {
        ArrayList<Vector2Dd> result = new ArrayList<Vector2Dd>();
        for ( int i = 0; i < contour.size(); i++ ) {
            result.add(contour.get((first + i) % contour.size()));
        }
        return result;
    }
}
