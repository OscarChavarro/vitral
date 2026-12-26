#ifndef __SKETCHPAD_SESSION__
#define __SKETCHPAD_SESSION__

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayFile.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadPicker.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadDocument.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadPen.h"

class SketchpadDisplayOutput;
class SketchpadVisibility3;

/**
A user, or a script, at the scope: the document, the pen and the display file.
Every shell has one, and gives it positions, buttons and knobs.
*/
class SketchpadSession {
  private:
    SketchpadDocument document;
    SketchpadPen pen;
    SketchpadDisplayFile displayFile;
    SketchpadPicker picker;
    /// BORROW: of the caller, valid while this object is or until other is set, or null; never deleted here.
    SketchpadVisibility3 *visibilityRef;
    bool showingTracking;
    // Since there is an output
    bool showingInk;
    long displayedRevision;
    java::String message;
    // Of the last `present`
    SketchpadDisplayFile presentedFile;

    void note(const SketchpadResult &result);
    void addTracking();
    void addInk();

    SketchpadSession(const SketchpadSession &);
    SketchpadSession &operator=(const SketchpadSession &);

  public:
    SketchpadSession();

    SketchpadDocument &getDocument() { return document; }
    const SketchpadDocument &getDocument() const { return document; }
    SketchpadPen &getPen() { return pen; }
    const SketchpadPen &getPen() const { return pen; }

    /** Makes the display file again if something changed */
    const SketchpadDisplayFile &getDisplayFile();
    /** The cross that follows the pen is part of the display file */
    void setShowingTracking(bool value);
    /**
    Shows the drawing in an output, if it changed since the last time. An
    output that does not show the movement waits for its end. As in the thesis,
    while nothing is drawn the word INK is shown, for the pen to have something
    to touch; it is of no entity.
    @param again true to send everything as new
    @return false if nothing was sent
    */
    bool present(SketchpadDisplayOutput &output, bool again);

    // Input. All the coordinates are of the scope, -1..1
    void movePen(double scopeX, double scopeY, double milliseconds);
    void losePen();
    SketchpadResult press(int button);
    /** The pen is put at a place and a button pressed there */
    SketchpadResult pressAt(int button, double scopeX, double scopeY);
    void cancel();
    /** In a drawing in space, of the view where the pen is */
    void moveWindow(double scopeDx, double scopeDy);
    /**
    Exponential: 1 makes the scope to show 2.7 times more
    @param scopeX and `scopeY` place that does not move
    */
    void zoomWindow(double amount, double scopeX, double scopeY);
    /** The window shows all the picture */
    void showAll();
    /** The perspective goes around the drawing (radians) */
    void turnView(double azimuth, double elevation);
    /** Exponential: changes the convergence of the perspective, and not the size of the drawing */
    void changeConvergence(double amount);
    /** Who finds the hidden lines, or null for wireframes */
    /// BORROW: `inVisibilityRef`: see `visibilityRef`.
    void setVisibility(SketchpadVisibility3 *inVisibilityRef);
    /** The display file is made again, without a change in the drawing: something else that it shows changed */
    void refreshDisplay() { displayedRevision = -1; }
    SketchpadResult turnKnob(double sizeFactor, double angle);
    /**
    To call when there is nothing else to do: continues a solution that did
    not end.
    @return true if the drawing changed
    */
    bool idle();

    /** @return the problem of the last action, or an empty text */
    const java::String &getMessage() const { return message; }
    void setMessage(const java::String &value) { message = value; }
};

#endif
