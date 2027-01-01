// Created on: 1993-03-10
// Created by: Philippe DAUTRY

#ifndef __BOUNDED_SURFACE__
#define __BOUNDED_SURFACE__

#include "vsdk/toolkit/environment/geometry/surface/nurbs/DifferentiableSurface.h"

/**
 * The root class for bounded surfaces in 3D space. A
 * bounded surface is defined by a rectangle in its 2D parametric space, i.e.
 * - its u parameter, which ranges between two finite
 * values u0 and u1, referred to as "First u
 * parameter" and "Last u parameter" respectively, and
 * - its v parameter, which ranges between two finite
 * values v0 and v1, referred to as "First v
 * parameter" and the "Last v parameter" respectively.
 * The surface is limited by four curves which are the
 * boundaries of the surface:
 * - its u0 and u1 isoparametric curves in the u parametric direction, and
 * - its v0 and v1 isoparametric curves in the v parametric direction.
 * A bounded surface is finite.
 * The common behavior of all bounded surfaces is
 * described by the DifferentiableSurface class.
 * NurbsSurface is the concrete class.
 */
class BoundedSurface : public DifferentiableSurface {

public:
};

#endif
