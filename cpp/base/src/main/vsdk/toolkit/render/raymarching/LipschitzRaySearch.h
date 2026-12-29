//= References:                                                             =
//= [KALR1989] Kalra, Devendra and Barr, Alan H. "Guaranteed Ray            =
//=     Intersections with Implicit Surfaces", Computer Graphics 23(3),     =
//=     SIGGRAPH '89 Proceedings, 1989.                                     =
//=     PDF: doc/references/[KALR1989]_*.pdf                                =

#ifndef __LIPSCHITZ_RAY_SEARCH__
#define __LIPSCHITZ_RAY_SEARCH__

#include "vsdk/toolkit/render/raymarching/RayRootSearch.h"

/**
"Algorithm B, Ray Intersection" of [KALR1989], section 3.2: the test compares
the field and its derivative at the middle of a segment with the largest change
that their Lipschitz constants allow.

Departure from the paper: a segment is also rejected by the value at its middle
and L, as the boxes are, because that needs no derivative.
*/
class LipschitzRaySearch final : public RayRootSearch {
  protected:
    Inclusion test(double lowT, double highT, bool crosses, double& outMiddleValue) override;

  public:
    /** The parameters are those of `RayRootSearch` */
    LipschitzRaySearch(const LipschitzField& field, const Vector3Dd& origin, const Vector3Dd& direction,
        double startT, int maximumSteps)
        : RayRootSearch(field, origin, direction, startT, maximumSteps) {}
};

#endif
