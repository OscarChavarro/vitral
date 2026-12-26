#ifndef __SKETCHPAD_ROBERTS_ORACLE__
#define __SKETCHPAD_ROBERTS_ORACLE__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadEdgeVisibility.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidCheck.h"

class SketchpadPolyhedron;
class SketchpadSolidProjection;
class SketchpadView3;

/**
Hidden lines by the method of Roberts (ROBERTS_1963): each convex module is
an intersection of half-spaces, and it hides the part of an edge whose rays to
the eye pass by its inside. The rays of an edge are a plane region (a triangle
with the eye, or a strip in a parallel view), so that the part that a module
hides is found by cutting that region with each half-space, without searching.

Its answers are the reference for `SketchpadAppelBackend`. Limits: convex
modules only, and two modules that cross do not make new edges.

What is near is decided always in the same way:
- a face is seen on edge, and does not look to the eye, under
  `SketchpadSolidProjection::EPSILON`;
- a module hides only if the rays go inside it deeper than `EPSILON` times its
  size: to touch a face, or to go along it, does not hide;
- parts of edges as `SketchpadIntervalSet` says.
*/
class SketchpadRobertsOracle {
  private:
    static bool cut(const SketchpadPolyhedron &solid, const Vector3Dd (&corner)[3], double depth,
        const double (&start)[8], bool perspective, double &outStart, double &outEnd);
    static bool hide(const SketchpadPolyhedron &solid, const SketchpadSolidProjection &projection,
        const Vector3Dd &start, const Vector3Dd &end, double &outStart, double &outEnd);

  public:
    static constexpr double EPSILON = 1e-9;

    /**
    @param outEdges all the edges of all the solids, in their order
    @return NOT_CONVEX if a solid is not a convex module
    */
    static SketchpadSolidCheck compute(const java::ArrayList<SketchpadPolyhedron> &solids,
        const SketchpadView3 &view, java::ArrayList<SketchpadEdgeVisibility> &outEdges);

    /**
    If a module, made greater by a distance (or smaller, if it is negative),
    hides a point that is not of it. For the explanation of differences.
    */
    static bool isHiding(const SketchpadPolyhedron &solid, const SketchpadSolidProjection &projection,
        const Vector3Dd &point, double growth);
};

#endif
