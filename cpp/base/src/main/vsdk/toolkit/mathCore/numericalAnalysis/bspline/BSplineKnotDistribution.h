// Created on: 1993-02-22
// Created by: Modelistation

#ifndef __B_SPLINE_KNOT_DISTRIBUTION__
#define __B_SPLINE_KNOT_DISTRIBUTION__

/**
 * This enumeration is used in the classes NurbsCurve and
 * NurbsSurface to describe the repartition of the set of knots.
 */
enum BSplineKnotDistribution {
    KNOT_DISTRIBUTION_NON_UNIFORM,
    KNOT_DISTRIBUTION_UNIFORM,
    KNOT_DISTRIBUTION_QUASI_UNIFORM,
    KNOT_DISTRIBUTION_PIECEWISE_BEZIER
};

#endif
