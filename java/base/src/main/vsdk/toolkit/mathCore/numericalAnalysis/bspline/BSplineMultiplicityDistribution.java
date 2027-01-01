package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

/**
 * This enumeration describes the form of the
 * sequence of multiplicities. It is:
 *
 * Constant if all the multiplicities have the same
 * value.
 *
 * QuasiConstant if all the internal knots have the
 * same multiplicity and if the first and last knot
 * have a different multiplicity.
 *
 * NonConstant in other cases.
 */
public enum BSplineMultiplicityDistribution
{
    MULTIPLICITY_DISTRIBUTION_NON_CONSTANT,
    MULTIPLICITY_DISTRIBUTION_CONSTANT,
    MULTIPLICITY_DISTRIBUTION_QUASI_CONSTANT
}
