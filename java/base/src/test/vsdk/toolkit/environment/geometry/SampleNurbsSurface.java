package vsdk.toolkit.environment.geometry;

import vsdk.toolkit.common.dataStructures.RangedArray2D;
import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.environment.geometry.surface.nurbs.NurbsSurface;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** Surface whose poles are not in a plane. The weights can change in each one of the parameters. */
public class SampleNurbsSurface extends NurbsSurface
{
    public SampleNurbsSurface(NurbsTestDirection uDirection, NurbsTestDirection vDirection, boolean changesWithU,
        boolean changesWithV)
    {
        super(getSamplePoles(uDirection.getNumberOfPoles(), vDirection.getNumberOfPoles()),
            getSampleWeights(uDirection.getNumberOfPoles(), vDirection.getNumberOfPoles(), changesWithU, changesWithV),
            uDirection.getKnots(), vDirection.getKnots(), uDirection.getMultiplicities(),
            vDirection.getMultiplicities(), uDirection.degree(), vDirection.degree(), uDirection.periodic(),
            vDirection.periodic());
    }

    private static RangedArray2D<Vector3Dd> getSamplePoles(int rows, int columns)
    {
        RangedArray2D<Vector3Dd> poles = new RangedArray2D<>(1, rows, 1, columns);
        for (int row = 1; row <= rows; row++) {
            for (int column = 1; column <= columns; column++) {
                poles.setValue(row, column, new Vector3Dd(row + 0.1 * column, 1.5 * column,
                    (row * row + 2 * column) % 5));
            }
        }
        return poles;
    }

    private static RangedArray2DOfDoubles getSampleWeights(int rows, int columns, boolean changesWithU,
        boolean changesWithV)
    {
        RangedArray2DOfDoubles weights = new RangedArray2DOfDoubles(1, rows, 1, columns);
        for (int row = 1; row <= rows; row++) {
            for (int column = 1; column <= columns; column++) {
                weights.setValue(row, column, (changesWithU ? 1. + 0.25 * (row % 3) : 1.) *
                    (changesWithV ? 1. + 0.5 * (column % 2) : 1.));
            }
        }
        return weights;
    }
}
