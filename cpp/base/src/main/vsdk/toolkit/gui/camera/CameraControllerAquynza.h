#ifndef __CAMERA_CONTROLLER_AQUYNZA__
#define __CAMERA_CONTROLLER_AQUYNZA__

#include "vsdk/toolkit/gui/camera/CameraController.h"
class Camera;

/**
Flies the camera from its own point of view.

Keys: the arrows turn it (yaw and pitch, by an angle that depends on the
field of view), S and s roll it 5 degrees, x/X, y/Y and z/Z move it by the
delta movement along the axes, the view volume keys of `CameraController`
(A/a, N/n, F/f and p) change its view volume, and i prints it.

Mouse: dragging with button 1 turns it, with button 2 moves it sideways
and up or down, and with button 3 advances and rolls it; the wheel widens
or narrows its view volume.
*/
class CameraControllerAquynza : public CameraController {
public:
    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner); never deleted here.
    explicit CameraControllerAquynza(Camera* cameraRef);
    virtual ~CameraControllerAquynza() {}

    double getDeltaMovement() const;
    void setDeltaMovement(double val) override;

    bool processKeyPressedEvent(const KeyEvent& keyEvent) override;
    bool processKeyReleasedEvent(const KeyEvent& keyEvent) override;
    bool processMousePressedEvent(const MouseEvent& e) override;
    bool processMouseReleasedEvent(const MouseEvent& e) override;
    bool processMouseClickedEvent(const MouseEvent& e) override;
    bool processMouseMovedEvent(const MouseEvent& e) override;
    bool processMouseDraggedEvent(const MouseEvent& e) override;
    bool processMouseWheelEvent(const MouseEvent& e) override;

    /// BORROW (return): controlled camera, of the program that gave it to the controller; never
    /// deleted by the caller.
    Camera* getCamera() override;
    /// BORROW: `cameraRef`: camera of the caller, kept by the controller; must outlive it or be
    /// replaced before; never deleted here.
    void setCamera(Camera* cameraRef) override;

private:
    /// BORROW: controlled camera, of the caller; must outlive this controller; never deleted here.
    Camera* cameraRef;
    int oldMouseX;
    int oldMouseY;
    double deltaMovement;

    void turn(double yawChange, double pitchChange, double rollChange);
    void turnWithDrag(int deltaX, int deltaY);
};

#endif
