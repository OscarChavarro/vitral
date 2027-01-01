package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;

/** Knots {0, 1} and multiplicities {degree + 1, degree + 1} of a Bezier curve. */
public class _BSplineCurveKnotArrays
{
    private final RangedArrayOfDoubles knot;
    private final RangedArrayOfInts multiplicity;

    public _BSplineCurveKnotArrays(int degree)
    {
        knot = new RangedArrayOfDoubles(new double[] {0.0, 1.0}, 0, 1, 2);
        multiplicity = new RangedArrayOfInts(new int[] {degree + 1, degree + 1}, 0, 1, 2);
    }

    public RangedArrayOfInts getMultiplicity()
    {
        return multiplicity;
    }

    public RangedArrayOfDoubles getKnot()
    {
        return knot;
    }
}
