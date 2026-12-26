#ifndef __SKETCHPAD_SOLID_PROJECTION__
#define __SKETCHPAD_SOLID_PROJECTION__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidLineClass.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadView3.h"

class SketchpadPolyhedron;
class SketchpadSolidEdge;

/**
A view as the algorithms of visibility need it: which side of a face is seen,
where the eye is from a point, and the part of an edge that is in the view.
*/
class SketchpadSolidProjection {
  private:
    SketchpadView3 view;
    Vector3Dd right;
    Vector3Dd up;
    Vector3Dd toEye;
    Vector3Dd eye;

    void getHomogeneous(const Vector3Dd &point, double &outU, double &outV, double &outW) const;

  public:
    /** Angle, or distance over the size of what is seen, that is nothing */
    static constexpr double EPSILON = 1e-9;

    explicit SketchpadSolidProjection(const SketchpadView3 &inView);
    const SketchpadView3 &getView() const { return view; }
    bool isPerspective() const { return view.isPerspective(); }
    /** @return the eye of a perspective */
    const Vector3Dd &getEye() const { return eye; }
    /** @return the unitary direction to the eye from everywhere, if it is not a perspective */
    const Vector3Dd &getDirectionToEye() const { return toEye; }

    /**
    @return how much the outer side of a face looks to the eye: the distance
    from its plane to the eye, or the cosine of the angle in a parallel view
    */
    double getFacing(const SketchpadPolyhedron &solid, int face) const;
    /** @return 1 if a face looks to the eye, -1 if it looks away, 0 if it is seen on edge */
    int getSide(const SketchpadPolyhedron &solid, int face) const;
    /** @return HIDDEN if none of the two faces of the edge looks to the eye */
    SketchpadSolidLineClass::Value getLineClass(const SketchpadPolyhedron &solid,
        const SketchpadSolidEdge &edge) const;
    /**
    Cuts a segment to the square -1..1 of the view, and to what is in front of
    the eye.
    @return false if nothing is left
    */
    bool clip(const Vector3Dd &start, const Vector3Dd &end, double &inOutStart, double &inOutEnd) const;
};

#endif
