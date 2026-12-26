#ifndef __SKETCHPAD_VIEW_SET_3__
#define __SKETCHPAD_VIEW_SET_3__

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadPick.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadPresentation3.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadView3.h"

class SketchpadBounds3;
class SketchpadModel;
class SketchpadPicker;

/**
How a drawing in space is seen (JOHNSON_1963): its four views, where each one
is in the scope, and the work planes, that give to new points the coordinate
that a view does not show.

Top is over front, side at the right of front, and perspective in the other
corner; or only one of them takes all the scope.
*/
class SketchpadViewSet3 {
  public:
    typedef SketchpadView3::Kind Kind;

    /** Value of the layout with all the views; the others are a `Kind` */
    static const int FOUR_VIEWS = -1;

  private:
    SketchpadView3 views[SketchpadView3::COUNT];
    SketchpadPresentation3::Value presentations[SketchpadView3::COUNT];
    int layout;
    // Where the three work planes meet: x that of side, y front, z top
    Vector3Dd workPoint;

  public:
    SketchpadViewSet3();

    const SketchpadView3 &getView(int kind) const { return views[kind]; }
    SketchpadView3 &getView(int kind) { return views[kind]; }
    SketchpadPresentation3::Value getPresentation(int kind) const { return presentations[kind]; }
    void setPresentation(int kind, SketchpadPresentation3::Value value) { presentations[kind] = value; }
    int getLayout() const { return layout; }
    void setLayout(int value) { layout = value; }
    /** @return the name of a view, or `four` */
    static const char *getLayoutName(int layout);
    /** @return the view with that name, `FOUR_VIEWS` for `four`, or -2 */
    static int findLayout(const char *nameRef);

    // Work planes
    /** @return the coordinate of the plane of an orthographic view: z for top, y for front, x for side */
    double getWorkPlane(int kind) const;
    void setWorkPlane(int kind, double value);
    const Vector3Dd &getWorkPoint() const { return workPoint; }
    /** The three planes pass by a point; the perspective works on the plane parallel to it by the same point */
    void setWorkPoint(const Vector3Dd &value) { workPoint = value; }
    /** @return the point of the work plane that is seen at a place of a view */
    Vector3Dd placeOnWorkPlane(int kind, double u, double v) const;

    // Places in the scope
    bool isShown(int kind) const { return layout == FOUR_VIEWS || layout == kind; }
    void getViewport(int kind, double &outCenterX, double &outCenterY, double &outHalf) const;
    /** @return the view at a place of the scope */
    Kind findView(double scopeX, double scopeY) const;
    void toView(int kind, double scopeX, double scopeY, double &outU, double &outV) const;
    /** @return false if the point is not seen in the view, that must be shown */
    bool toScope(int kind, const Vector3Dd &point, double &outScopeX, double &outScopeY) const;
    /** @return units of the space in the pick tolerance, at a depth of a view */
    double getTolerance(int kind, double depth) const;
    /** What is at a place of the scope, with its view and real depths */
    SketchpadPick pick(const SketchpadPicker &picker, const SketchpadModel &model, double scopeX,
        double scopeY) const;

    // Knobs. `u` and `v` are places of the view, -1..1
    void move(int kind, double u, double v);
    /** Exponential, as in the flat pictures. The perspective goes nearer without changing its convergence */
    void zoom(int kind, double amount, double u, double v);
    /** Turns the eye of the perspective around what it looks at (radians) */
    void turn(double azimuth, double elevation);
    /** Exponential: more convergence with the eye nearer, so that the size of the drawing stays */
    void converge(double amount);
    void showAll(const SketchpadBounds3 &bounds);
};

#endif
