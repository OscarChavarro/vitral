package vsdk.toolkit.environment.geometry;

import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;

/** Degree and knots of a curve, or of one of the parameters of a surface. */
public record NurbsTestDirection(int degree, double[] knotValues, int[] multiplicityValues, boolean periodic)
{
    public int getNumberOfPoles()
    {
        int total = periodic ? -multiplicityValues[multiplicityValues.length - 1] : -degree - 1;
        for (int multiplicity : multiplicityValues) {
            total += multiplicity;
        }
        return total;
    }

    public RangedArrayOfDoubles getKnots()
    {
        return toArray(knotValues);
    }

    public RangedArrayOfInts getMultiplicities()
    {
        return toArray(multiplicityValues);
    }

    public static RangedArrayOfDoubles toArray(double... values)
    {
        RangedArrayOfDoubles result = new RangedArrayOfDoubles(1, values.length);
        for (int index = 1; index <= values.length; index++) {
            result.setValue(index, values[index - 1]);
        }
        return result;
    }

    public static RangedArrayOfInts toArray(int... values)
    {
        RangedArrayOfInts result = new RangedArrayOfInts(1, values.length);
        for (int index = 1; index <= values.length; index++) {
            result.setValue(index, values[index - 1]);
        }
        return result;
    }
}
