package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Measures of a convex polygon in space.
Stateless.
*/
final class _ConvexPolygon {
    private _ConvexPolygon()
    {
    }

    /** As long as the area, to where its corners are counterclockwise */
    static Vector3Dd areaVectorOf(ArrayList<Vector3Dd> polygon)
    {
        Vector3Dd sum = new Vector3Dd();
        for ( int i = 2; i < polygon.size(); i++ ) {
            final Vector3Dd first = polygon.get(i - 1).subtract(polygon.get(0));
            sum = sum.add(first.crossProduct(polygon.get(i).subtract(polygon.get(0))));
        }
        return sum.multiply(0.5);
    }

    static double areaOf(ArrayList<Vector3Dd> polygon)
    {
        return areaVectorOf(polygon).length();
    }

    static double perimeterOf(ArrayList<Vector3Dd> polygon)
    {
        double length = 0;
        for ( int i = 0; i < polygon.size(); i++ ) {
            length += polygon.get(i).distance(polygon.get((i + 1) % polygon.size()));
        }
        return length;
    }

    static Vector3Dd middleOf(ArrayList<Vector3Dd> polygon)
    {
        Vector3Dd sum = new Vector3Dd();
        for ( int i = 0; i < polygon.size(); i++ ) {
            sum = sum.add(polygon.get(i));
        }
        return sum.multiply(1.0/polygon.size());
    }

    /**
    The unit normal of an edge, to out of the polygon and in its plane
    @param normal unit normal of the plane of the polygon, at any of its sides
    */
    static Vector3Dd edgeNormalOf(ArrayList<Vector3Dd> polygon, int edge, Vector3Dd normal)
    {
        final Vector3Dd along = polygon.get((edge + 1) % polygon.size()).subtract(polygon.get(edge));
        final Vector3Dd side = along.crossProduct(normal);
        final double sign = areaVectorOf(polygon).dotProduct(normal) < 0 ? -1 : 1;
        return side.multiply(sign/side.length());
    }
}
