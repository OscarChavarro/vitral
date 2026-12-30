package vsdk.toolkit.render;

import java.util.ArrayList;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Builds the segments of an arrow that goes from a point towards another one,
curved over a plane (half a period of a sine, away from the straight line
between them), with a head of two segments at its tip. The debug
presentations of boundary representations draw the half edges of a loop
with them, so the side of the face they belong to is seen.
*/
public class CurvedArrowOverPlaneBuilder
{
    /// Number of segments of the body of the arrow
    public static final int SEGMENTS = 10;
    private static final double MINIMUM_LENGTH = 1.0e-12;

    private CurvedArrowOverPlaneBuilder()
    {
    }

    /**
    @return how far from the straight line the arrow is, at a distance along
    it
    */
    public static double curveFactor(double axisDistance, double fullLength,
                                     double curveOffsetPercent)
    {
        double percent = axisDistance / fullLength;
        return curveOffsetPercent * fullLength * Math.sin(percent * Math.PI);
    }

    /**
    @return the derivative of `curveFactor` along the straight line
    */
    public static double curveSlope(double axisDistance, double fullLength,
                                    double curveOffsetPercent)
    {
        double percent = axisDistance / fullLength;
        return curveOffsetPercent * Math.PI * Math.cos(percent * Math.PI);
    }

    /**
    @param startPoint where the arrow starts
    @param endPoint where the straight line of the arrow would end
    @param planeNormal normal of the plane the arrow is curved over
    @param invert 1 or -1, side of the straight line the arrow is curved to
    @param sizePercent fraction of the straight line the arrow covers
    (clamped to (0, 1])
    @param curveOffsetPercent maximum distance of the arrow to the straight
    line, as a fraction of its length (clamped to [0, 1])
    @return the two ends of each segment of the arrow: the straight line
    when the plane does not define a side, nothing when the points are the
    same
    */
    public static ArrayList<Vector3Dd> buildSegments(Vector3Dd startPoint,
        Vector3Dd endPoint, Vector3Dd planeNormal, double invert,
        double sizePercent, double curveOffsetPercent)
    {
        ArrayList<Vector3Dd> segments = new ArrayList<Vector3Dd>();
        Vector3Dd axis = endPoint.subtract(startPoint);
        double fullLength = axis.length();

        if ( fullLength <= MINIMUM_LENGTH ) {
            return segments;
        }
        sizePercent = Math.min(1.0, Math.max(VSDK.EPSILON, sizePercent));
        curveOffsetPercent = Math.min(1.0, Math.max(0.0, curveOffsetPercent));

        double factor = fullLength * sizePercent;
        double delta = factor / SEGMENTS;
        Vector3Dd tangentAxis = axis.normalized();
        Vector3Dd curveAxis = tangentAxis.crossProduct(planeNormal);

        if ( curveAxis.length() <= MINIMUM_LENGTH ) {
            segments.add(startPoint);
            segments.add(endPoint);
            return segments;
        }
        curveAxis = curveAxis.normalized();

        for ( int i = 0; i < SEGMENTS; i++ ) {
            double t0 = i * delta;
            segments.add(point(startPoint, tangentAxis, curveAxis, invert, t0,
                fullLength, curveOffsetPercent));
            segments.add(point(startPoint, tangentAxis, curveAxis, invert,
                t0 + delta, fullLength, curveOffsetPercent));
        }

        //- Head ----------------------------------------------------------
        Vector3Dd tip = point(startPoint, tangentAxis, curveAxis, invert, factor,
            fullLength, curveOffsetPercent);
        Vector3Dd tangent = tangentAxis.add(curveAxis.multiply(invert *
            curveSlope(factor, fullLength, curveOffsetPercent)));
        if ( tangent.length() <= MINIMUM_LENGTH ) {
            tangent = tangentAxis;
        }
        tangent = tangent.normalized();

        Vector3Dd headSide = tangent.crossProduct(planeNormal);
        if ( headSide.length() <= MINIMUM_LENGTH ) {
            headSide = curveAxis;
        }
        headSide = headSide.normalized();

        double headLength = factor * 0.1;
        double headHalfWidth = fullLength * curveOffsetPercent * 0.5;
        Vector3Dd headBase = tip.subtract(tangent.multiply(headLength));

        segments.add(tip);
        segments.add(headBase.add(headSide.multiply(headHalfWidth)));
        segments.add(tip);
        segments.add(headBase.add(headSide.multiply(-headHalfWidth)));
        return segments;
    }

    private static Vector3Dd point(Vector3Dd startPoint, Vector3Dd tangentAxis,
        Vector3Dd curveAxis, double invert, double axisDistance,
        double fullLength, double curveOffsetPercent)
    {
        return startPoint.add(tangentAxis.multiply(axisDistance).add(
            curveAxis.multiply(invert *
                curveFactor(axisDistance, fullLength, curveOffsetPercent))));
    }
}
