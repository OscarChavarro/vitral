package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

/**
 * This enumeration is used in the classes NurbsCurve and
 * NurbsSurface to describe the repartition of the set of knots.
 */
public enum BSplineKnotDistribution
{
    KNOT_DISTRIBUTION_NON_UNIFORM,
    KNOT_DISTRIBUTION_UNIFORM,
    KNOT_DISTRIBUTION_QUASI_UNIFORM,
    KNOT_DISTRIBUTION_PIECEWISE_BEZIER
}
