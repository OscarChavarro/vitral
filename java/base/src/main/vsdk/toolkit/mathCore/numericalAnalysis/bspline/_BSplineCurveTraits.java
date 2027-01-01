package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
 * Operations of the points and vectors of 1 (double), 2 (Vector2Dd) and 3 (Vector3Dd) dimensions with their
 * coordinates, and the access to the arrays that have them.
 */
public abstract class _BSplineCurveTraits<Point, PointArray>
{
    /** The points are the elements of an array of doubles. */
    public static final _BSplineCurveTraits<Double, RangedArrayOfDoubles> ONE_DIMENSION =
        new _BSplineCurveTraitsOneDimension();
    private static final _BSplineCurveTraits<Vector2Dd, RangedArray<Vector2Dd>> TWO_DIMENSIONS =
        new _BSplineCurveTraitsTwoDimensions();
    private static final _BSplineCurveTraits<Vector3Dd, RangedArray<Vector3Dd>> THREE_DIMENSIONS =
        new _BSplineCurveTraitsThreeDimensions();

    /** Operations for the type of the points of an array, which is the one of its first element. */
    public static <Point> _BSplineCurveTraits<Point, RangedArray<Point>> of(RangedArray<Point> points)
    {
        return ofPoint(points.getFirst());
    }

    /** Operations for the type of a point. */
    @SuppressWarnings("unchecked")
    public static <Point> _BSplineCurveTraits<Point, RangedArray<Point>> ofPoint(Point point)
    {
        if (point instanceof Vector3Dd) {
            return (_BSplineCurveTraits<Point, RangedArray<Point>>)(_BSplineCurveTraits<?, ?>)THREE_DIMENSIONS;
        }
        if (point instanceof Vector2Dd) {
            return (_BSplineCurveTraits<Point, RangedArray<Point>>)(_BSplineCurveTraits<?, ?>)TWO_DIMENSIONS;
        }
        throw new IllegalArgumentException("_BSplineCurveTraits: unsupported type of point");
    }

    public abstract int getDimension();

    /** Number of points of the array. */
    public abstract int getSize(PointArray points);

    public abstract int getLower(PointArray points);

    public abstract int getUpper(PointArray points);

    /** The point of an index between the lower and the upper one. */
    public abstract Point getValue(PointArray points, int index);

    public abstract void setValue(PointArray points, int index, Point point);

    /** The point of an index that starts in zero. */
    public abstract Point at(PointArray points, int index);

    public abstract PointArray createArray(int lower, int upper);

    public abstract Point[] createPoints(int size);

    public abstract void convertPointToCoordinates(double[] coordinates, int coordinatesOffset, Point point);

    public abstract void convertPointToCoordinatesScaled(double[] coordinates, int coordinatesOffset, Point point,
        double scale);

    public abstract Point convertCoordinatesToPointMultiplied(double[] coordinates, int coordinatesOffset,
        double factor);

    /** The coordinates are divided by the scale. */
    public abstract Point convertCoordinatesToPointScaled(double[] coordinates, int coordinatesOffset, double scale);

    public abstract Point convertCoordinatesToPoint(double[] coordinates, int coordinatesOffset);

    public Point convertCoordinatesToVector(double[] coordinates, int coordinatesOffset)
    {
        return convertCoordinatesToPoint(coordinates, coordinatesOffset);
    }

    public abstract Point getNullVector();

    /** The point plus the vector multiplied by the factor. */
    public abstract Point addMultiplied(Point point, Point vector, double factor);

    public void copyCoordinates(double[] coordinates, int coordinatesOffset, double[] sourceCoordinates,
        int sourceCoordinatesOffset)
    {
        for (int coordinate = 0; coordinate < getDimension(); coordinate++) {
            coordinates[coordinatesOffset + coordinate] = sourceCoordinates[sourceCoordinatesOffset + coordinate];
        }
    }

    public void divideCoordinates(double[] coordinates, int coordinatesOffset, double divisor)
    {
        for (int coordinate = 0; coordinate < getDimension(); coordinate++) {
            coordinates[coordinatesOffset + coordinate] /= divisor;
        }
    }
}
