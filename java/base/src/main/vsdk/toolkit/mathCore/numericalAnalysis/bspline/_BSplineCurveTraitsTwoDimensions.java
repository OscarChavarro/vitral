package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/** Operations of the points and vectors of 2 dimensions. */
public class _BSplineCurveTraitsTwoDimensions extends _BSplineCurveTraits<Vector2Dd, RangedArray<Vector2Dd>>
{
    @Override
    public int getDimension()
    {
        return 2;
    }

    @Override
    public int getSize(RangedArray<Vector2Dd> points)
    {
        return points.size();
    }

    @Override
    public int getLower(RangedArray<Vector2Dd> points)
    {
        return points.getLower();
    }

    @Override
    public int getUpper(RangedArray<Vector2Dd> points)
    {
        return points.getUpper();
    }

    @Override
    public Vector2Dd getValue(RangedArray<Vector2Dd> points, int index)
    {
        return points.getValue(index);
    }

    @Override
    public void setValue(RangedArray<Vector2Dd> points, int index, Vector2Dd point)
    {
        points.setValue(index, point);
    }

    @Override
    public Vector2Dd at(RangedArray<Vector2Dd> points, int index)
    {
        return points.at(index);
    }

    @Override
    public RangedArray<Vector2Dd> createArray(int lower, int upper)
    {
        return RangedArray.filled(lower, upper, getNullVector());
    }

    @Override
    public Vector2Dd[] createPoints(int size)
    {
        return new Vector2Dd[size];
    }

    @Override
    public void convertPointToCoordinates(double[] coordinates, int coordinatesOffset, Vector2Dd point)
    {
        coordinates[coordinatesOffset] = point.x();
        coordinates[coordinatesOffset + 1] = point.y();
    }

    @Override
    public void convertPointToCoordinatesScaled(double[] coordinates, int coordinatesOffset, Vector2Dd point,
        double scale)
    {
        coordinates[coordinatesOffset] = point.x() * scale;
        coordinates[coordinatesOffset + 1] = point.y() * scale;
    }

    @Override
    public Vector2Dd convertCoordinatesToPointMultiplied(double[] coordinates, int coordinatesOffset, double factor)
    {
        return new Vector2Dd(coordinates[coordinatesOffset] * factor, coordinates[coordinatesOffset + 1] * factor);
    }

    @Override
    public Vector2Dd convertCoordinatesToPointScaled(double[] coordinates, int coordinatesOffset, double scale)
    {
        return new Vector2Dd(coordinates[coordinatesOffset] / scale, coordinates[coordinatesOffset + 1] / scale);
    }

    @Override
    public Vector2Dd convertCoordinatesToPoint(double[] coordinates, int coordinatesOffset)
    {
        return new Vector2Dd(coordinates[coordinatesOffset], coordinates[coordinatesOffset + 1]);
    }

    @Override
    public Vector2Dd getNullVector()
    {
        return new Vector2Dd();
    }

    @Override
    public Vector2Dd addMultiplied(Vector2Dd point, Vector2Dd vector, double factor)
    {
        return point.add(vector.multiply(factor));
    }
}
