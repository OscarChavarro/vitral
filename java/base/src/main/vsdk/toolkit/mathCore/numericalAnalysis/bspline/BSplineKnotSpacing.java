package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

/**
 * This enumeration describes the repartition of the
 * knots sequence. If all the knots differ by the
 * same positive constant from the preceding knot the
 * spacing is uniform, else it is not uniform.
 */
public enum BSplineKnotSpacing
{
    KNOT_SPACING_NON_UNIFORM,
    KNOT_SPACING_UNIFORM
}
