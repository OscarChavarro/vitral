package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines;

/** Orders points by x, and then by y. Positive and negative zeros are equal. */
public class _PlanarPointKey implements Comparable<_PlanarPointKey> {
    private final double x;
    private final double y;

    public _PlanarPointKey(double x, double y) {
        this.x = x;
        this.y = y;
    }

    @Override
    public int compareTo(_PlanarPointKey other) {
        if (x != other.x) {
            return x < other.x ? -1 : 1;
        }
        if (y != other.y) {
            return y < other.y ? -1 : 1;
        }
        return 0;
    }

    public double getX() {
        return x;
    }

    public double getY() {
        return y;
    }
}
