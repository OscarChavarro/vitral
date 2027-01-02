package interiors.planar;

/** The grid of 0.05 m where coordinates are put */
public final class Grid
{
    /** Two lengths that differ in less than this are the same one */
    public static final double TOLERANCE = 1.0e-6;
    private static final double STEPS_PER_METER = 20.0;
    private static final double CLEAN_STEPS_PER_METER = 1.0e6;

    private Grid()
    {
    }

    public static double snapped(double value)
    {
        return rounded(value, STEPS_PER_METER);
    }

    /** @return the value without the noise of the last digits, so that it is written as it was typed */
    public static double cleaned(double value)
    {
        return rounded(value, CLEAN_STEPS_PER_METER);
    }

    private static double rounded(double value, double steps)
    {
        // The sum changes -0.0 into 0.0
        return Math.rint(value * steps) / steps + 0.0;
    }
}
