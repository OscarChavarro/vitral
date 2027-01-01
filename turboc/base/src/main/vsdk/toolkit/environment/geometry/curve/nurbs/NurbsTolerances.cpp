#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsTolerances.h"

#include <float.h>

// Constant expressions, so they have their values before the static objects of other files are built.
const double NurbsTolerances::RESOLUTION = DBL_MIN;
const double NurbsTolerances::COMPUTATIONAL = DBL_EPSILON;
const double NurbsTolerances::CONFUSION = 1.e-7;
const double NurbsTolerances::PARAMETRIC_CONFUSION = 1.e-7 * 0.01;
