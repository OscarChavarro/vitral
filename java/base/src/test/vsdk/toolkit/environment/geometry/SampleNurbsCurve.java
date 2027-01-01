package vsdk.toolkit.environment.geometry;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.environment.geometry.curve.nurbs.NurbsCurve;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** Curve whose poles are not in a plane. */
public class SampleNurbsCurve extends NurbsCurve
{
    public SampleNurbsCurve(NurbsTestDirection direction, boolean rational)
    {
        super(getSamplePoles(direction.getNumberOfPoles()), getSampleWeights(direction.getNumberOfPoles(), rational),
            direction.getKnots(), direction.getMultiplicities(), direction.degree(), direction.periodic());
    }

    private static RangedArray<Vector3Dd> getSamplePoles(int numberOfPoles)
    {
        RangedArray<Vector3Dd> poles = new RangedArray<>(1, numberOfPoles);
        for (int index = 1; index <= numberOfPoles; index++) {
            poles.setValue(index, new Vector3Dd(1.5 * index, (3 * index * index) % 7, (5 * index) % 4 - 1.));
        }
        return poles;
    }

    private static RangedArrayOfDoubles getSampleWeights(int numberOfPoles, boolean rational)
    {
        RangedArrayOfDoubles weights = new RangedArrayOfDoubles(1, numberOfPoles);
        for (int index = 1; index <= numberOfPoles; index++) {
            weights.setValue(index, rational ? 1. + 0.25 * ((3 * index) % 5) : 1.);
        }
        return weights;
    }
}
