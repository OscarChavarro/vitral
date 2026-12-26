#ifndef __SKETCHPAD_VISIBILITY_COMPARISON__
#define __SKETCHPAD_VISIBILITY_COMPARISON__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadVisibilityDifference.h"

class SketchpadEdgeVisibility;
class SketchpadPolyhedron;
class SketchpadSolidProjection;
class SketchpadView3;

/**
Compares the answers of Appel's algorithm and of the method of Roberts for the
same convex modules, edge by edge, inside of the view. Each difference is
explained by a test on the geometry, not by its size: GRAZING is only for the
rays that a module hides, or stops hiding, when it grows or shrinks by the
tolerance of the renderer.
*/
class SketchpadVisibilityComparison {
  private:
    java::ArrayList<SketchpadVisibilityDifference> differences;
    int edgeCount;
    double comparedLength;

    void explain(const java::ArrayList<SketchpadPolyhedron> &solids, const SketchpadSolidProjection &projection,
        SketchpadVisibilityDifference &inOutDifference) const;

  public:
    /** Of the size of a solid: the `bigEpsilon` of its queries (1e-5), and what the perspective of
    `SketchpadAppelFrame` can stretch it (4) */
    static constexpr double RENDERER_TOLERANCE = 4e-5;
    /** Differences shorter than this in the view are not looked at: a thousandth of an address of the scope */
    static constexpr double VIEW_EPSILON = 2e-6;

    SketchpadVisibilityComparison() : edgeCount(0), comparedLength(0.0) {}
    void compare(const java::ArrayList<SketchpadPolyhedron> &solids, const SketchpadView3 &view,
        const java::ArrayList<SketchpadEdgeVisibility> &roberts,
        const java::ArrayList<SketchpadEdgeVisibility> &appel);

    const java::ArrayList<SketchpadVisibilityDifference> &getDifferences() const { return differences; }
    int getCount(SketchpadVisibilityDifference::Reason reason) const;
    /** @return edges that were compared */
    int getEdgeCount() const { return edgeCount; }
    /** @return the length of all of them in the view */
    double getComparedLength() const { return comparedLength; }
    /** @return a line for each difference */
    java::String getText(const java::ArrayList<SketchpadPolyhedron> &solids) const;
};

#endif
