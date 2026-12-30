package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/** Closed rectangle with its sides parallel to the axes. */
public class _PlanarBox {
    private double xMin;
    private double yMin;
    private double xMax;
    private double yMax;

    public _PlanarBox(Vector2Dd point) {
        xMin = point.x();
        yMin = point.y();
        xMax = point.x();
        yMax = point.y();
    }

    private static double advance(double value, int steps) {
        double direction = steps > 0 ? Double.POSITIVE_INFINITY : Double.NEGATIVE_INFINITY;
        for (int i = Math.abs(steps); i > 0; --i) {
            value = Math.nextAfter(value, direction);
        }
        return value;
    }

    public void include(Vector2Dd point) {
        xMin = Math.min(xMin, point.x());
        yMin = Math.min(yMin, point.y());
        xMax = Math.max(xMax, point.x());
        yMax = Math.max(yMax, point.y());
    }

    /** Moves each side outwards by the given number of representable numbers. */
    public void dilate(int steps) {
        xMin = advance(xMin, -steps);
        yMin = advance(yMin, -steps);
        xMax = advance(xMax, steps);
        yMax = advance(yMax, steps);
    }

    public boolean contains(Vector2Dd point) {
        return xMin <= point.x() && point.x() <= xMax && yMin <= point.y() && point.y() <= yMax;
    }

    /**
    Whether the maximum of each coordinate is at most the given number of
    representable numbers above the minimum.
    */
    public boolean isWithin(int steps) {
        return xMax <= advance(xMin, steps) && yMax <= advance(yMin, steps);
    }

    public double getXMin() {
        return xMin;
    }

    public double getYMin() {
        return yMin;
    }

    public double getXMax() {
        return xMax;
    }

    public double getYMax() {
        return yMax;
    }
}
