#ifndef __SKETCHPAD_PEN__
#define __SKETCHPAD_PEN__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadPick.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadPlace.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadRegisters.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadPen3.h"

class SketchpadDocument;
class SketchpadPicker;

/**
The light pen on a flat picture: where it is, what it points at, what moves
with it, and what each button does there.

There is no state "drawing": `draw` makes a line and leaves its end moving
with the pen. A movement ends with `stop`, with a fast flick, or with a button
that begins other thing.

When the current picture is in space, all goes to `SketchpadPen3`.
*/
class SketchpadPen {
  private:
    enum Motion {
        STILL = 0,
        MOVING,
        /** The end of an arc in construction: follows the circle */
        TURNING
    };

    /// BORROW: owned by the session, that also owns this object; never deleted here.
    SketchpadDocument *documentRef;
    SketchpadRegisters registers;
    // Of the pen, in scope and page
    double scopeX;
    double scopeY;
    double time;
    bool tracking;
    SketchpadPick pick;

    Motion motion;
    int movingId;
    java::ArrayList<int> moved;
    // Lines that the pen does not find while it moves
    java::ArrayList<int> tied;
    // Places of the moved things and of the pen when the movement began
    java::ArrayList<double> origins;
    double startX;
    double startY;
    bool moveIsNew;
    int circleCenterId;
    double sweep;
    bool holding;
    bool flickEnabled;
    // Variables of the constraint in construction that still have no thing
    java::ArrayList<int> pendingDummies;
    SketchpadPen3 spacePen;

    bool isInSpace() const;
    double getPageX() const;
    double getPageY() const;
    SketchpadPlace getPlace() const;
    void beginMotion(Motion kind, int id);
    void findTied();
    void updateMotion();
    SketchpadResult endMotion(bool merging);
    void clearMotion();

    SketchpadResult draw();
    SketchpadResult placeCenter();
    SketchpadResult beginMove();
    SketchpadResult createInstance();
    SketchpadResult copyDefinition(int slot);
    SketchpadResult createConstraint();
    SketchpadResult createText(bool number);
    SketchpadResult collectGarbage();

  public:
    /// BORROW: `inDocumentRef`: see `documentRef`.
    explicit SketchpadPen(SketchpadDocument *inDocumentRef);

    SketchpadRegisters &getRegisters() { return registers; }
    const SketchpadRegisters &getRegisters() const { return registers; }
    double getScopeX() const { return scopeX; }
    double getScopeY() const { return scopeY; }
    /** False while the pen is out of the scope */
    bool isTracking() const { return tracking; }
    const SketchpadPick &getPick() const { return isInSpace() ? spacePen.getPick() : pick; }
    bool isMoving() const { return motion != STILL || spacePen.isMoving(); }
    /** @return what moves with the pen, or 0 */
    int getMovingId() const { return motion == STILL ? spacePen.getMovingId() : movingId; }
    /** @return the variables that move with the pen */
    const java::ArrayList<int> &getMoved() const { return spacePen.isMoving() ? spacePen.getMoved() : moved; }
    int getCircleCenterId() const { return circleCenterId; }
    /** @return the variables that the constraint in construction still needs */
    int getPendingVariables() const
    {
        return static_cast<int>(pendingDummies.size()) + spacePen.getPendingCount();
    }
    bool isHolding() const { return holding; }
    bool isFlickEnabled() const { return flickEnabled; }
    /** With it, a fast movement leaves what the pen moves */
    void setFlickEnabled(bool value) { flickEnabled = value; }
    // Only in space: see `SketchpadPen3`
    bool isAlongRay() const { return spacePen.isAlongRay(); }
    void setAlongRay(bool value) { spacePen.setAlongRay(value); }
    void setSnapping(bool value) { spacePen.setSnapping(value); }
    SketchpadResult choose(int index);

    /**
    The pen is now at a place.
    @param milliseconds of any clock, to know its speed; 0 without speed
    */
    void moveTo(double inScopeX, double inScopeY, double milliseconds, const SketchpadPicker &picker);
    /** The pen left the scope, or the button of the mouse was released */
    SketchpadResult lose();
    SketchpadResult press(int button);
    /** Escape: leaves the drawing as before the movement in course */
    void cancel();
    /**
    Knob 4: changes the size and turns the thing that moves, or the one pointed at.
    */
    SketchpadResult turnKnob(double sizeFactor, double angle);
};

#endif
