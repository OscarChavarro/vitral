#ifndef __CAMERA_CONTROLLER_ORBITER__
#define __CAMERA_CONTROLLER_ORBITER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/camera/CameraController.h"
class Camera;

/**
Orbits the camera around a point of interest.

Keys: the arrows orbit it (by an angle that depends on the field of view),
S and s roll it 5 degrees, x/X, y/Y and z/Z move it by the delta movement
along the axes (and the point of interest to its focused position), the
view volume keys of `CameraController` (A/a, N/n, F/f and p) change its
view volume, and i prints it.

Mouse: dragging with button 1 orbits it, with button 2 moves it sideways
and up or down (and the point of interest to its focused position), and
with button 3 advances and rolls it; the wheel widens or narrows its view
volume.

Turbo C++ port note: Java takes a null point of interest as the origin; here the
point is a value.
*/
class CameraControllerOrbiter : public CameraController {
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner); never deleted here.
    explicit CameraControllerOrbiter(Camera* cameraRef);
    virtual ~CameraControllerOrbiter() {}

    double getDeltaMovement() const;
    void setDeltaMovement(double val);

    Vector3Dd getPointOfInterest() const;
    void setPointOfInterest(const Vector3Dd& pointOfInterest);

    BOOLEAN processKeyPressedEvent(const KeyEvent& keyEvent);
    BOOLEAN processKeyReleasedEvent(const KeyEvent& keyEvent);
    BOOLEAN processMousePressedEvent(const MouseEvent& e);
    BOOLEAN processMouseReleasedEvent(const MouseEvent& e);
    BOOLEAN processMouseClickedEvent(const MouseEvent& e);
    BOOLEAN processMouseMovedEvent(const MouseEvent& e);
    BOOLEAN processMouseDraggedEvent(const MouseEvent& e);
    BOOLEAN processMouseWheelEvent(const MouseEvent& e);

    /// BORROW (return): controlled camera, of the program that gave it to the controller; never
    /// deleted by the caller.
    Camera* getCamera();
    /// BORROW: `cameraRef`: camera of the caller, kept by the controller; must outlive it or be
    /// replaced before; never deleted here.
    void setCamera(Camera* cameraRef);

private:
    /// BORROW: controlled camera, of the caller; must outlive this controller; never deleted here.
    Camera* cameraRef;
    int oldMouseX;
    int oldMouseY;
    double deltaMovement;
    Vector3Dd pointOfInterest;

    BOOLEAN orbitAroundPointOfInterest(double yawDelta, double pitchDelta);
    void translateWithPointOfInterest(double dx, double dy, double dz);
};

#endif
