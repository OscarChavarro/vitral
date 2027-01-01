// Created on: 1991-08-09
// Created by: Jean Claude VAUTHIER

#ifndef __B_SPLINE_KNOT_SPACING__
#define __B_SPLINE_KNOT_SPACING__

/**
 * This enumeration describes the repartition of the
 * knots sequence. If all the knots differ by the
 * same positive constant from the preceding knot the
 * spacing is uniform, else it is not uniform.
 */
enum BSplineKnotSpacing { KNOT_SPACING_NON_UNIFORM, KNOT_SPACING_UNIFORM };

#endif
