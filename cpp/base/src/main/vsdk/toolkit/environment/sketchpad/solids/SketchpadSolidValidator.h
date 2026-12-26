#ifndef __SKETCHPAD_SOLID_VALIDATOR__
#define __SKETCHPAD_SOLID_VALIDATOR__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidCheck.h"

class SketchpadPolyhedron;

/**
Says if a set of faces is the boundary of a solid, and if it is not, why. The
tolerances are relative to the size of the solid.
*/
class SketchpadSolidValidator {
  private:
    static int classify(const java::ArrayList<Vector3Dd> &positions, const java::ArrayList<int> &loop,
        const Vector3Dd &normal, const Vector3Dd &point, double tolerance);
    static bool isSimple(const java::ArrayList<Vector3Dd> &positions, const java::ArrayList<int> &loop,
        const Vector3Dd &normal, double tolerance);
    static SketchpadSolidCheck checkFans(const SketchpadPolyhedron &solid);
    static SketchpadSolidCheck checkIntersections(const SketchpadPolyhedron &solid);
    static int findShells(const SketchpadPolyhedron &solid, java::ArrayList<int> &outShells,
        java::ArrayList<bool> &outReversed);
    static double getWinding(const SketchpadPolyhedron &solid, const java::ArrayList<int> &shells, int shell,
        const Vector3Dd &point);

  public:
    /** A point is on a plane, or is the same as other, at this distance over the size of the solid */
    static constexpr double TOLERANCE = 1e-6;

    /** Loop of one face alone */
    static SketchpadSolidCheck checkFace(const SketchpadPolyhedron &solid, int face);
    /**
    @param solid after `complete`
    @param complete false to leave out the crossings between faces, that take
    the time of comparing each face with each edge
    */
    static SketchpadSolidCheck check(const SketchpadPolyhedron &solid, bool complete = true);
    /** @return NOT_CONVEX if a point is outside the plane of a face; `check` must be right before */
    static SketchpadSolidCheck checkConvex(const SketchpadPolyhedron &solid);
    /**
    Turns the faces that look to the wrong side.
    @param outReversed places of the faces that were turned
    @return false, without changes, if no orientation is right
    */
    static bool orient(SketchpadPolyhedron &solid, java::ArrayList<int> &outReversed);
};

#endif
