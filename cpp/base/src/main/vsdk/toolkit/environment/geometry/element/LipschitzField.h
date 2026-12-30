//= References:                                                             =
//= [KALR1989] Kalra, Devendra and Barr, Alan H. "Guaranteed Ray            =
//=     Intersections with Implicit Surfaces", Computer Graphics 23(3),     =
//=     SIGGRAPH '89 Proceedings, 1989.                                     =
//=     PDF: doc/references/[KALR1989]_*.pdf                                =
//= [GALI2020] Galin, Eric, Guerin, Eric, Paris, Axel and Peytavie, Adrien. =
//=     "Segment Tracing Using Local Lipschitz Bounds", Computer Graphics   =
//=     Forum 39(2), Eurographics 2020, 2020.                               =
//=     PDF: doc/references/[GALI2020]_*.pdf                                =

#ifndef __LIPSCHITZ_FIELD__
#define __LIPSCHITZ_FIELD__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
A scalar field f whose surface is f = 0 and whose solid is f < 0, with bounds
for how fast it changes: the "LG-surface" of [KALR1989], section 2.2. The
geometries that have one give it in `Geometry::getLipschitzField`.

With those bounds, the value at one point proves that there is no surface
around it. A bound may be larger than needed: the results are still right, with
more work.

Departure from the paper: its regions are boxes, and G belongs to a ray. Here
the regions are balls (the paper notes that L gives the sphere around the box)
and the second bound is that of the gradient, in any direction. For a ray with
direction v, G = gradientLipschitzConstant * |v|^2.

All the methods can be called by several threads.
*/
class LipschitzField {
  public:
    /** Relative error of `signedDistanceBound` */
    static constexpr double DISTANCE_SPREAD = 1.2;

    virtual ~LipschitzField() {}

    virtual double fieldAt(const Vector3Dd& point) const = 0;
    virtual Vector3Dd fieldGradientAt(const Vector3Dd& point) const = 0;

    /** @return at least the largest length of the gradient in the ball: L of [KALR1989], equation 6 */
    virtual double lipschitzConstant(const Vector3Dd& center, double radius) const = 0;

    /** @return at least the largest change of the gradient, by unit of distance, in the ball */
    virtual double gradientLipschitzConstant(const Vector3Dd& center, double radius) const = 0;

    /**
    The field at a position of a ray, and limits of its slope along the ray in
    the segment that starts there: the local bound of [GALI2020], section 3.2.
    The two limits have their sign, and a ray that goes away from the surface
    is known; the paper has the largest magnitude.

    By default the slope is that at the middle of the segment, plus what the
    gradient may change. It may be another function with the same surface and
    sides as the field.
    @param direction of any length: the slope is by unit of t
    @param length of the segment, in units of t
    */
    virtual void sampleSegment(const Vector3Dd& origin, const Vector3Dd& direction, double t, double length,
        double& outValue, double& outLowestSlope, double& outHighestSlope) const;

    /**
    @return a distance from the point that contains no surface, with the sign
    of the field: the largest radius r with |f| >= L(r) r, as in figure 4 of
    [KALR1989], found with a relative error of 20 %
    */
    double signedDistanceBound(const Vector3Dd& point) const;
};

#endif
