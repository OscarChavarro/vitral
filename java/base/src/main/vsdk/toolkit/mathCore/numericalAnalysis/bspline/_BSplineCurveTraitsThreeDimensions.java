package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** Operations of the points and vectors of 3 dimensions. */
public class _BSplineCurveTraitsThreeDimensions extends _BSplineCurveTraits<Vector3Dd, RangedArray<Vector3Dd>>
{
    @Override
    public int getDimension()
    {
        return 3;
    }

    @Override
    public int getSize(RangedArray<Vector3Dd> points)
    {
        return points.size();
    }

    @Override
    public int getLower(RangedArray<Vector3Dd> points)
    {
        return points.getLower();
    }

    @Override
    public int getUpper(RangedArray<Vector3Dd> points)
    {
        return points.getUpper();
    }

    @Override
    public Vector3Dd getValue(RangedArray<Vector3Dd> points, int index)
    {
        return points.getValue(index);
    }

    @Override
    public void setValue(RangedArray<Vector3Dd> points, int index, Vector3Dd point)
    {
        points.setValue(index, point);
    }

    @Override
    public Vector3Dd at(RangedArray<Vector3Dd> points, int index)
    {
        return points.at(index);
    }

    @Override
    public RangedArray<Vector3Dd> createArray(int lower, int upper)
    {
        return RangedArray.filled(lower, upper, getNullVector());
    }

    @Override
    public Vector3Dd[] createPoints(int size)
    {
        return new Vector3Dd[size];
    }

    @Override
    public void convertPointToCoordinates(double[] coordinates, int coordinatesOffset, Vector3Dd point)
    {
        coordinates[coordinatesOffset] = point.x();
        coordinates[coordinatesOffset + 1] = point.y();
        coordinates[coordinatesOffset + 2] = point.z();
    }

    @Override
    public void convertPointToCoordinatesScaled(double[] coordinates, int coordinatesOffset, Vector3Dd point,
        double scale)
    {
        coordinates[coordinatesOffset] = point.x() * scale;
        coordinates[coordinatesOffset + 1] = point.y() * scale;
        coordinates[coordinatesOffset + 2] = point.z() * scale;
    }

    @Override
    public Vector3Dd convertCoordinatesToPointMultiplied(double[] coordinates, int coordinatesOffset, double factor)
    {
        return new Vector3Dd(coordinates[coordinatesOffset] * factor,
            coordinates[coordinatesOffset + 1] * factor, coordinates[coordinatesOffset + 2] * factor);
    }

    @Override
    public Vector3Dd convertCoordinatesToPointScaled(double[] coordinates, int coordinatesOffset, double scale)
    {
        return new Vector3Dd(coordinates[coordinatesOffset] / scale,
            coordinates[coordinatesOffset + 1] / scale, coordinates[coordinatesOffset + 2] / scale);
    }

    @Override
    public Vector3Dd convertCoordinatesToPoint(double[] coordinates, int coordinatesOffset)
    {
        return new Vector3Dd(coordinates[coordinatesOffset],
            coordinates[coordinatesOffset + 1], coordinates[coordinatesOffset + 2]);
    }

    @Override
    public Vector3Dd getNullVector()
    {
        return new Vector3Dd();
    }

    @Override
    public Vector3Dd addMultiplied(Vector3Dd point, Vector3Dd vector, double factor)
    {
        return point.add(vector.multiply(factor));
    }
}
