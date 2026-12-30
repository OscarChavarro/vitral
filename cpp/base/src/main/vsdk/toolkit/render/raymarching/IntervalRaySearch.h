//= References:                                                             =
//= [MITC1990] Mitchell, Don P. "Robust Ray Intersection with Interval      =
//=     Arithmetic", Proceedings of Graphics Interface '90, 1990.           =
//=     PDF: doc/references/[MITC1990]_*.pdf                                =

#ifndef __INTERVAL_RAY_SEARCH__
#define __INTERVAL_RAY_SEARCH__

#include "vsdk/toolkit/render/raymarching/RayRootSearch.h"

class IntervalField;

/**
The interval root isolation of [MITC1990], section 3: the field and its
derivative along the ray are evaluated with the whole segment as an interval.
Without a zero in the first one there is no root, and without a zero in the
second one the field is monotonic.

As in section 4 of the paper, the derivative is the product of the direction
of the ray and the gradient (equation 7), so no expression along the ray is
needed.
*/
class IntervalRaySearch final : public RayRootSearch {
  private:
    /// BORROW: field of the caller; valid during the call that makes this object; never deleted
    /// here.
    const IntervalField& intervals;

  protected:
    Inclusion test(double lowT, double highT, bool crosses, double& outMiddleValue) override;

  public:
    /** The parameters are those of `RayRootSearch` */
    IntervalRaySearch(const IntervalField& field, const Vector3Dd& origin, const Vector3Dd& direction, double startT,
        int maximumSteps);
};

#endif
