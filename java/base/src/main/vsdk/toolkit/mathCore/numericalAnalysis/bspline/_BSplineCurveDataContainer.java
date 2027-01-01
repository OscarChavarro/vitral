package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

/** Auxiliary structure providing buffers for poles and knots used in evaluation of bspline. */
public class _BSplineCurveDataContainer
{
    private final double[] poles;
    private final double[] knots;
    private final double[] derivatives;

    /** @param dimension number of dimensions of the points, without the weight */
    public _BSplineCurveDataContainer(int dimension)
    {
        poles = new double[(BSplineCurveAlgorithms.getMaximumDegree() + 1) * (dimension + 1)];
        knots = new double[2 * BSplineCurveAlgorithms.getMaximumDegree()];
        derivatives = new double[dimension * 4];
    }

    public double[] getDerivatives()
    {
        return derivatives;
    }

    public double[] getPoles()
    {
        return poles;
    }

    public double[] getKnots()
    {
        return knots;
    }
}
