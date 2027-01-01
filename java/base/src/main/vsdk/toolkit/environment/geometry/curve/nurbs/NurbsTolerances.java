package vsdk.toolkit.environment.geometry.curve.nurbs;

/**
 * Tolerances of the NURBS curves and surfaces: the values that decide when two of their numbers are the same. The
 * algorithms on arrays of knots and poles do not know them: they receive as an argument the tolerance that they need.
 */
public class NurbsTolerances
{
    /**
     * The least positive number. A weight has to be greater, and two weights whose difference is not greater are the
     * same. It only avoids a division by zero: it is not a distance.
     */
    public static final double RESOLUTION = Double.MIN_NORMAL;
    /** The precision of the numbers: the difference between 1 and the next one. */
    public static final double COMPUTATIONAL = Math.ulp(1.0);
    /** Two points whose distance is not greater are the same, in the units of the model. */
    public static final double CONFUSION = 1.e-7;
    /** Two parameters whose difference is not greater are the same. */
    public static final double PARAMETRIC_CONFUSION = CONFUSION * 0.01;

    /**
     * Tolerance of the parameters that corresponds to one of the points, for a curve whose length is about 100 when its
     * parameter changes by 1.
     */
    public static double getParametric(double tolerance)
    {
        return tolerance * 0.01;
    }
}
