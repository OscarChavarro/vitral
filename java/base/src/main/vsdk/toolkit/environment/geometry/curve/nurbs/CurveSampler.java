package vsdk.toolkit.environment.geometry.curve.nurbs;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
 * Approximates a stretch of a curve with a polyline: between two of its points
 * the tangent turns less than an angle, and the curve is closer than a distance
 * to the segment.
 */
public class CurveSampler
{
    private static final int MAXIMUM_BISECTIONS = 10;
    /** Parts of a segment that are examined. */
    private static final int EXAMINED_PARTS = 4;

    /// BORROW: see the constructor.
    private final DifferentiableCurve curveRef;
    private final double angularDeflection;
    private final double linearDeflection;
    private final ArrayList<Double> parameters = new ArrayList<>();
    private final ArrayList<Vector3Dd> points = new ArrayList<>();

    /**
     * @param curveRef curve to approximate
     * @param angularDeflection largest angle, in radians, that the tangent turns between two points
     * @param linearDeflection largest distance to the segments, in the units of the curve
     */
    /// BORROW: `curveRef`: kept in attribute `curveRef`; it must not change while this object is used.
    public CurveSampler(DifferentiableCurve curveRef, double angularDeflection, double linearDeflection)
    {
        this.curveRef = curveRef;
        this.angularDeflection = angularDeflection;
        this.linearDeflection = linearDeflection;
    }

    /**
     * Replaces the points by the ones of a stretch.
     * @param breaks increasing parameters where the curve may have a corner: there is a point in each one inside of
     * the stretch
     */
    public void divide(double first, double last, List<Double> breaks)
    {
        parameters.clear();
        points.clear();
        parameters.add(first);
        points.add(curveRef.evaluatePoint(first));
        double margin = 1.0e-6 * (last - first);
        for (double breakParameter : breaks) {
            double start = parameters.get(parameters.size() - 1);
            if (breakParameter > start + margin && breakParameter < last - margin) {
                addStretch(start, breakParameter, 0);
            }
        }
        addStretch(parameters.get(parameters.size() - 1), last, 0);
    }

    /** Parameters of the points, increasing, with the ends of the stretch. */
    public List<Double> getParameters()
    {
        return Collections.unmodifiableList(parameters);
    }

    public List<Vector3Dd> getPoints()
    {
        return Collections.unmodifiableList(points);
    }

    /** Adds the points of a stretch but the first one. */
    private void addStretch(double first, double last, int bisections)
    {
        if (bisections < MAXIMUM_BISECTIONS && !isNearlyStraight(first, last)) {
            double middle = (first + last) / 2.0;
            addStretch(first, middle, bisections + 1);
            addStretch(middle, last, bisections + 1);
            return;
        }
        parameters.add(last);
        points.add(curveRef.evaluatePoint(last));
    }

    private boolean isNearlyStraight(double first, double last)
    {
        Vector3Dd start = curveRef.evaluatePoint(first);
        Vector3Dd chord = curveRef.evaluatePoint(last).subtract(start);
        double length = chord.length();
        for (int i = 1; i < EXAMINED_PARTS; i++) {
            Vector3Dd toPoint = curveRef.evaluatePoint(first + (last - first) * i / EXAMINED_PARTS).subtract(start);
            double distance = length > 0.0 ? chord.crossProduct(toPoint).length() / length : toPoint.length();
            if (distance > linearDeflection) {
                return false;
            }
        }

        // The tangents are taken inside of the parts, because the ends of the stretch can be corners. They turn a bit
        // less than the ones of the ends
        double limit = Math.cos(angularDeflection * (EXAMINED_PARTS - 1) / EXAMINED_PARTS);
        Vector3Dd firstTangent = null;
        for (int i = 0; i < EXAMINED_PARTS; i++) {
            Vector3Dd tangent = curveRef.evaluateUpToFirstDerivative(
                first + (last - first) * (i + 0.5) / EXAMINED_PARTS).getFirstDerivative();
            double tangentLength = tangent.length();
            if (!(tangentLength > 0.0)) {
                continue;
            }
            Vector3Dd unitVectorTangent = new Vector3Dd(tangent.x() / tangentLength, tangent.y() / tangentLength,
                tangent.z() / tangentLength);
            if (firstTangent == null) {
                firstTangent = unitVectorTangent;
            }
            else if (firstTangent.dotProduct(unitVectorTangent) < limit) {
                return false;
            }
        }
        return true;
    }
}
