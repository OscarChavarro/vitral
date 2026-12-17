#ifndef __FILLED_REGION__
#define __FILLED_REGION__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_IndexedVertex.h"

/**
Connected piece of the interior of a polygon. The outer contour is
counterclockwise and the holes are clockwise.
*/
class _FilledRegion {
  private:
    ArrayList<_IndexedVertex> outer;
    ArrayList< ArrayList<_IndexedVertex> > holes;

  public:
    // Only used by ArrayList
    _FilledRegion() : outer(), holes() {}
    explicit _FilledRegion(const ArrayList<_IndexedVertex> &inOuter)
        : outer(inOuter), holes() {}

    const ArrayList<_IndexedVertex> &getOuter() const { return outer; }
    const ArrayList< ArrayList<_IndexedVertex> > &getHoles() const
    {
        return holes;
    }
    void addHole(const ArrayList<_IndexedVertex> &hole) { holes.add(hole); }
};

#endif
