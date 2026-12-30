//= References:                                                             =
//= [KALR1989] Kalra, Devendra and Barr, Alan H. "Guaranteed Ray            =
//=     Intersections with Implicit Surfaces", Computer Graphics 23(3),     =
//=     SIGGRAPH '89 Proceedings, 1989.                                     =
//=     PDF: doc/references/[KALR1989]_*.pdf                                =
//= [MITC1990] Mitchell, Don P. "Robust Ray Intersection with Interval      =
//=     Arithmetic", Proceedings of Graphics Interface '90, 1990.           =
//=     PDF: doc/references/[MITC1990]_*.pdf                                =

#ifndef __RAY_ROOT_SEARCH__
#define __RAY_ROOT_SEARCH__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class LipschitzField;

/**
First crossing of a ray with the surface of a field. A "root inclusion test"
tells if a segment of the ray has no crossing or exactly one; when it does not
know, the segment is divided in two. [MITC1990], section 3, describes this
scheme and notes that the algorithm of [KALR1989], section 3.2, is another case
of it: here each one is a subclass that gives its test.

The segments are given in order with `search`. Between two of them there must
be no surface: they are the boxes of a `SurfaceOctree`, or one segment is the
whole ray.

Departures from both papers:
- The side of the ray is remembered from one segment to the next one, so a
  crossing at the border of two boxes is not lost by the rounding.
- A double root (the ray touches the surface and does not cross it) is not a
  crossing.
*/
class RayRootSearch {
  protected:
    enum class Inclusion {
        NONE,
        /** The field only increases, or only decreases: the ends tell if there is a root */
        MONOTONIC,
        UNKNOWN
    };

    /// BORROW: field of the caller; valid during the call that makes this object; never deleted
    /// here.
    const LipschitzField& field;
    Vector3Dd origin;
    Vector3Dd direction;
    double speed;

    /**
    @param crosses the ends are at different sides, so there is a root
    @param outMiddleValue the field at the middle, if the test computes it
    */
    virtual Inclusion test(double lowT, double highT, bool crosses, double& outMiddleValue) = 0;

    Vector3Dd pointAt(double t) const { return origin.add(direction.multiply(t)); }
    double valueAt(double t);
    double slopeAt(double t);
    void countEvaluation() { evaluations++; }

  private:
    /** Relative length of the segments that are not divided */
    static constexpr double TOLERANCE = 1e-10;
    /** Enough to divide any segment down to the tolerance */
    static const int STACK_SIZE = 96;

    bool inside;
    int maximumSteps;
    long long steps;
    long long evaluations;
    double hitT;
    double abandonedT;

    double refine(double lowT, double highT);

  public:
    /**
    @param field in the coordinates of the ray; it must outlive this object
    @param startT where the ray starts, which decides its side
    @param maximumSteps segments to examine before giving up
    */
    RayRootSearch(const LipschitzField& field, const Vector3Dd& origin, const Vector3Dd& direction, double startT,
        int maximumSteps);
    virtual ~RayRootSearch() {}

    /** @return true if the search ended: with a crossing, or by the step limit */
    bool search(double fromT, double toT);

    /** @return the crossing, or infinite */
    double getHitT() const { return hitT; }
    /** @return where the step limit ended the search, or infinite */
    double getAbandonedT() const { return abandonedT; }
    long long getSteps() const { return steps; }
    /** @return evaluations of the field and of its derivative, with numbers or with intervals */
    long long getEvaluations() const { return evaluations; }
};

#endif
