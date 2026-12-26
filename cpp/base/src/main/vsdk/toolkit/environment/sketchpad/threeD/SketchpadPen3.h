#ifndef __SKETCHPAD_PEN_3__
#define __SKETCHPAD_PEN_3__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadPick.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadPlace3.h"

class SketchpadDocument;
class SketchpadPicker;
class SketchpadRegisters;

/**
The light pen on a picture in space, in any of its views. `SketchpadPen` has
one and gives it the positions and the buttons.

An orthographic view only changes the two coordinates that it shows. A new
point takes the other one from the work plane, that passes by the last point
that was used. In the perspective things move in the plane parallel to the
view, or along the ray of the view. When the pen goes to other view the
movement continues there.
*/
class SketchpadPen3 {
  private:
    /// BORROW: owned by the session, that also owns this object; never deleted here.
    SketchpadDocument *documentRef;
    double scopeX;
    double scopeY;
    int view;
    SketchpadPick pick;
    bool alongRay;
    bool snapping;

    // What moves: 0 for nothing
    int movingId;
    java::ArrayList<int> moved;
    bool movingIsNew;
    // Since the last change of view: the view, the places of the moved
    // things, and that of the pen in the space
    int motionView;
    bool motionAlongRay;
    java::ArrayList<Vector3Dd> origins;
    Vector3Dd start;
    double startV;
    Vector3Dd workPointBefore;

    // The constraint in construction and its variables until now
    int pendingType;
    int pendingVariation;
    java::ArrayList<int> pendingVariables;

    int getPointedId() const;
    void setWorkPoint(const Vector3Dd &position);
    void select(int pointId);
    void beginMotion(int id, double depth);
    void anchorMotion(double depth);
    void updateMotion();
    void clearMotion();
    SketchpadResult endMotion(bool merging);
    bool isAtSameDepth(int id) const;
    int makePoint();
    void keepOnLines(int pointId);

    SketchpadResult draw();
    SketchpadResult beginMove();
    SketchpadResult createInstance(int masterPictureId);
    SketchpadResult createConstraint(const SketchpadRegisters &registers);
    SketchpadResult addVariable();
    SketchpadResult createNumber();
    SketchpadResult collectGarbage(bool tracking);

  public:
    /// BORROW: `inDocumentRef`: see `documentRef`.
    explicit SketchpadPen3(SketchpadDocument *inDocumentRef);

    const SketchpadPick &getPick() const { return pick; }
    bool isMoving() const { return movingId != 0; }
    int getMovingId() const { return movingId; }
    const java::ArrayList<int> &getMoved() const { return moved; }
    /** @return the variables that the constraint in construction still needs */
    int getPendingCount() const;

    /** With it, in the perspective, up is away from the eye and down is towards it */
    bool isAlongRay() const { return alongRay; }
    void setAlongRay(bool value) { alongRay = value; }
    /** Without it the pen does not take what is there: new points over others, movements without merge */
    bool isSnapping() const { return snapping; }
    void setSnapping(bool value) { snapping = value; }
    /**
    Points at other of the things that are at that place, until the pen moves
    @param index in the candidates of the pick
    */
    SketchpadResult choose(int index);

    void moveTo(double inScopeX, double inScopeY, const SketchpadPicker &picker);
    /** @param tracking false if the pen is out of the scope */
    SketchpadResult press(int button, const SketchpadRegisters &registers, bool tracking);
    /** Ends the movement where it is */
    SketchpadResult lose();
    void cancel();
    /** Size of an instance, and its rotation around the line of sight (radians, clockwise) */
    SketchpadResult turnKnob(double sizeFactor, double angle);
};

#endif
