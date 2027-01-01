package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;

/** Operations of the points of 1 dimension. */
public class _BSplineCurveTraitsOneDimension extends _BSplineCurveTraits<Double, RangedArrayOfDoubles>
{
    @Override
    public int getDimension()
    {
        return 1;
    }

    @Override
    public int getSize(RangedArrayOfDoubles points)
    {
        return points.size();
    }

    @Override
    public int getLower(RangedArrayOfDoubles points)
    {
        return points.getLower();
    }

    @Override
    public int getUpper(RangedArrayOfDoubles points)
    {
        return points.getUpper();
    }

    @Override
    public Double getValue(RangedArrayOfDoubles points, int index)
    {
        return points.getValue(index);
    }

    @Override
    public void setValue(RangedArrayOfDoubles points, int index, Double point)
    {
        points.setValue(index, point);
    }

    @Override
    public Double at(RangedArrayOfDoubles points, int index)
    {
        return points.at(index);
    }

    @Override
    public RangedArrayOfDoubles createArray(int lower, int upper)
    {
        return new RangedArrayOfDoubles(lower, upper);
    }

    @Override
    public Double[] createPoints(int size)
    {
        return new Double[size];
    }

    @Override
    public void convertPointToCoordinates(double[] coordinates, int coordinatesOffset, Double point)
    {
        coordinates[coordinatesOffset] = point;
    }

    @Override
    public void convertPointToCoordinatesScaled(double[] coordinates, int coordinatesOffset, Double point,
        double scale)
    {
        coordinates[coordinatesOffset] = point * scale;
    }

    @Override
    public Double convertCoordinatesToPointMultiplied(double[] coordinates, int coordinatesOffset, double factor)
    {
        return coordinates[coordinatesOffset] * factor;
    }

    @Override
    public Double convertCoordinatesToPointScaled(double[] coordinates, int coordinatesOffset, double scale)
    {
        return coordinates[coordinatesOffset] / scale;
    }

    @Override
    public Double convertCoordinatesToPoint(double[] coordinates, int coordinatesOffset)
    {
        return coordinates[coordinatesOffset];
    }

    @Override
    public Double getNullVector()
    {
        return 0.0;
    }

    @Override
    public Double addMultiplied(Double point, Double vector, double factor)
    {
        return point + vector * factor;
    }
}
