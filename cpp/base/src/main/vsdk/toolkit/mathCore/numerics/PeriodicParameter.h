#ifndef __PERIODIC_PARAMETER__
#define __PERIODIC_PARAMETER__

/** Moves the parameters of a periodic curve or surface into its period. */
class PeriodicParameter {
public:
    /**
     * Return a value in the range <firstParameter, lastParameter> by
     * adding or removing the period <lastParameter - firstParameter> to
     * <U>.
     * ATTENTION!!!
     *   It is expected but not checked that (lastParameter > firstParameter)
     */
    static double getInPeriod(const double parameter, const double firstParameter, const double lastParameter);
};

#endif
