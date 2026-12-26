#ifndef __SKETCHPAD_COMMANDS_3__
#define __SKETCHPAD_COMMANDS_3__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadPlace3.h"

class SketchpadDocument;

/**
The commands that are only of the pictures in space, over a document and with
its rules: each one is done completely or not at all, it can be undone, and
the constraints are satisfied after it. What does not depend on the dimension
(delete, merge, fix, attachers, constraints...) is in `SketchpadDocument`.
*/
class SketchpadCommands3 {
  private:
    SketchpadDocument &document;

    SketchpadResult end(const SketchpadResult &result);
    int resolvePoint(const SketchpadPlace3 &place, SketchpadResult &outProblem);
    SketchpadResult checkEntity(int id) const;

  public:
    explicit SketchpadCommands3(SketchpadDocument &inDocument) : document(inDocument) {}

    /** @return a problem if the current picture is flat, or the mode has no space */
    SketchpadResult check() const;

    SketchpadResult createPoint(const SketchpadPlace3 &place);
    SketchpadResult createLine(const SketchpadPlace3 &start, const SketchpadPlace3 &end);
    /** @param rotation axis times angle, in radians */
    SketchpadResult createInstance(int masterPictureId, const Vector3Dd &position, double scale,
        const Vector3Dd &rotation);
    /** A number that shows the distance of two points. @return the scalar */
    SketchpadResult createDistance(int startId, int endId);
    /** Moves an entity without turning it; the place is that of its first point */
    SketchpadResult moveEntity(int id, const Vector3Dd &position);
    SketchpadResult setInstance(int id, double scale, const Vector3Dd &rotation);
    /**
    The ends of a line share a coordinate.
    @param view an orthographic one, where the line will be horizontal or
    vertical, whatever is nearer; with the perspective, the nearest of the
    three coordinates
    */
    SketchpadResult alignLine(int id, int view);

    /** Puts the constraints, or at least the points of the instances, in order after a change of the pen */
    void settle();

    /** @return the constraint in space with the letter of a flat one, or -1; those in space stay */
    static int toSpaceType(int type);
};

#endif
