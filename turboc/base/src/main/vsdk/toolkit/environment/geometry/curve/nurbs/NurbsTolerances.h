#ifndef __NURBS_TOLERANCES__
#define __NURBS_TOLERANCES__

/**
 * Tolerances of the NURBS curves and surfaces: the values that decide when two of their numbers are the same. The algorithms on arrays of
 * knots and poles do not know them: they receive as an argument the tolerance that they need.
 */
class NurbsTolerances {
private:
    // Not implemented
    NurbsTolerances();

public:
    /**
     * The least positive number. A weight has to be greater, and two weights whose difference is not greater are the same. It only avoids
     * a division by zero: it is not a distance.
     */
    static const double RESOLUTION;

    /** The precision of the numbers: the difference between 1 and the next one. */
    static const double COMPUTATIONAL;

    /** Two points whose distance is not greater are the same, in the units of the model. */
    static const double CONFUSION;

    /** Two parameters whose difference is not greater are the same. */
    static const double PARAMETRIC_CONFUSION;

    /**
     * Tolerance of the parameters that corresponds to one of the points, for a curve whose length is about 100 when its parameter changes
     * by 1.
     */
    static double getParametric(const double tolerance) { return tolerance * 0.01; }
};

#endif
