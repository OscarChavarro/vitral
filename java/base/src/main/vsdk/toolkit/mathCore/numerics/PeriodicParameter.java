package vsdk.toolkit.mathCore.numerics;

/** Moves the parameters of a periodic curve or surface into its period. */
public class PeriodicParameter
{
    /** A parameter that is not less, in absolute value, stands for infinity: the operations with it could overflow. */
    private static final double LEAST_INFINITE_PARAMETER = 1.e+100;

    /**
     * Return a value in the range <firstParameter, lastParameter> by
     * adding or removing the period <lastParameter - firstParameter> to
     * <U>.
     * ATTENTION!!!
     *   It is expected but not checked that (lastParameter > firstParameter)
     */
    public static double getInPeriod(double parameter, double firstParameter, double lastParameter)
    {
        if (isInfinite(parameter) || isInfinite(firstParameter) || isInfinite(lastParameter)) {
            // In order to avoid FLT_Overflow exception
            return parameter;
        }

        double period = lastParameter - firstParameter;

        if (period < Math.ulp(lastParameter)) {
            return parameter;
        }

        double numberOfPeriods = Math.ceil((firstParameter - parameter) / period);
        // A positive quotient can underflow to zero, but its ceiling is at least one.
        if (parameter < firstParameter && numberOfPeriods < 1.0) {
            numberOfPeriods = 1.0;
        }
        return Math.max(firstParameter, parameter + period * numberOfPeriods);
    }

    private static boolean isInfinite(double parameter)
    {
        return Math.abs(parameter) >= LEAST_INFINITE_PARAMETER;
    }
}
