#ifndef __NURBS_TOLERANCES__
#define __NURBS_TOLERANCES__

#include <cfloat>

#include "java/lang/Double.h"

/**
 * Tolerances of the NURBS curves and surfaces: the values that decide when two of their numbers are the same. The algorithms on arrays of
 * knots and poles do not know them: they receive as an argument the tolerance that they need.
 */
class NurbsTolerances {
public:
    NurbsTolerances() = delete;

    /**
     * The least positive number. A weight has to be greater, and two weights whose difference is not greater are the same. It only avoids
     * a division by zero: it is not a distance.
     */
    static constexpr double RESOLUTION = java::Double::MIN_NORMAL;

    /** The precision of the numbers: the difference between 1 and the next one. */
    static constexpr double COMPUTATIONAL = DBL_EPSILON;

    /** Two points whose distance is not greater are the same, in the units of the model. */
    static constexpr double CONFUSION = 1.e-7;

    /** Two parameters whose difference is not greater are the same. */
    static constexpr double PARAMETRIC_CONFUSION = CONFUSION * 0.01;

    /**
     * Tolerance of the parameters that corresponds to one of the points, for a curve whose length is about 100 when its parameter changes
     * by 1.
     */
    static constexpr double getParametric(const double tolerance) { return tolerance * 0.01; }
};

#endif
