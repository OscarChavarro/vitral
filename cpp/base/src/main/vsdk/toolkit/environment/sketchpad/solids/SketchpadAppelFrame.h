#ifndef __SKETCHPAD_APPEL_FRAME__
#define __SKETCHPAD_APPEL_FRAME__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadView3.h"

class SketchpadPolyhedron;

/**
The space where Appel's algorithm works for a view: always a perspective from
the origin, with the eye at 10 units of what it looks at.

`HiddenLineRenderer` finds what is hidden with the rays to the position of the
camera, also when its projection is parallel. So a parallel view is changed
into a perspective that gives the same picture: the point `(u, v, depth)` of
the view goes to `Z (u, v, 1)` with `1 / Z` linear in the depth. It is a
projective transformation: planes, straight lines, what is in front of what,
and the picture stay exactly the same.

It also gives the same size to all the drawings, because some tolerances of
the renderer are absolute.
*/
class SketchpadAppelFrame {
  private:
    SketchpadView3 view;
    Vector3Dd right;
    Vector3Dd up;
    Vector3Dd toEye;
    Vector3Dd eye;
    // Parallel view: the weight is 1 at the nearest depth, 1/2 at the farthest
    double nearest;
    double depthRange;

  public:
    static constexpr double DISTANCE = 10.0;

    SketchpadAppelFrame(const SketchpadView3 &inView, const java::ArrayList<SketchpadPolyhedron> &solids);
    /** @return the view of the transformed solids that gives the same picture */
    SketchpadView3 getView() const;
    Vector3Dd transform(const Vector3Dd &point) const;
    double getWeight(const Vector3Dd &point) const;
    /**
    @param t parameter of a point in a transformed segment
    @return its parameter in the segment, from the weights of the two ends
    */
    static double getParameter(double t, double startWeight, double endWeight)
    {
        return t * startWeight / (t * startWeight + (1.0 - t) * endWeight);
    }
};

#endif
