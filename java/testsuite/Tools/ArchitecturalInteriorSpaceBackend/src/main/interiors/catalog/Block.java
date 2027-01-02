package interiors.catalog;

import java.util.List;

import interiors.planar.Point;

/**
A convex prism, which is a part of a piece of furniture. In the axes of the piece, X is its width, its front looks to
-Y, and Z is up.

@param profile counterclockwise: points (x, y) for a block that goes up, and (y, z) for one that goes along X
@param from where it begins in its direction
@param ends slot of its two flat ends
@param sides slot of the faces around
*/
public record Block(List<Point> profile, boolean isUp, double from, double to, String ends, String sides)
{
    private static final double TOLERANCE = 1.0e-6;

    public Block
    {
        profile = List.copyOf(profile);
    }

    /** @return the rectangle that it takes of the floor, or its profile when it goes up */
    public List<Point> footprint()
    {
        if ( isUp ) {
            return profile;
        }
        double back = profile.stream().mapToDouble(Point::x).max().orElseThrow();
        double front = profile.stream().mapToDouble(Point::x).min().orElseThrow();
        return List.of(new Point(from, front), new Point(to, front), new Point(to, back), new Point(from, back));
    }

    public double bottom()
    {
        return isUp ? from : profile.stream().mapToDouble(Point::y).min().orElseThrow();
    }

    public double top()
    {
        return isUp ? to : profile.stream().mapToDouble(Point::y).max().orElseThrow();
    }

    /** @return whether a point is inside or in the surface */
    public boolean contains(double x, double y, double z)
    {
        double along = isUp ? z : x;
        Point place = isUp ? new Point(x, y) : new Point(y, z);
        if ( along < from - TOLERANCE || along > to + TOLERANCE ) {
            return false;
        }
        for ( int i = 0; i < profile.size(); i++ ) {
            Point start = profile.get(i);
            Point side = profile.get((i + 1) % profile.size()).minus(start).unit();
            if ( side.cross(place.minus(start)) < -TOLERANCE ) {
                return false;
            }
        }
        return true;
    }
}
