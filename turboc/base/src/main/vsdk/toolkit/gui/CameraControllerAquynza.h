#ifndef __CAMERA_CONTROLLER_AQUYNZA__
#define __CAMERA_CONTROLLER_AQUYNZA__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/CameraController.h"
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
    static const Class CLASS;
    virtual const Class *getClass() const;

    explicit CameraControllerAquynza(Camera* camera);
    virtual ~CameraControllerAquynza() {}

    double getDeltaMovement() const;
    void setDeltaMovement(double val);

    BOOLEAN processKeyPressedEvent(const KeyEvent& keyEvent);
    BOOLEAN processKeyReleasedEvent(const KeyEvent& keyEvent);
    BOOLEAN processMousePressedEvent(const MouseEvent& e);
    BOOLEAN processMouseReleasedEvent(const MouseEvent& e);
    BOOLEAN processMouseClickedEvent(const MouseEvent& e);
    BOOLEAN processMouseMovedEvent(const MouseEvent& e);
    BOOLEAN processMouseDraggedEvent(const MouseEvent& e);
    BOOLEAN processMouseWheelEvent(const MouseEvent& e);

    Camera* getCamera();
    void setCamera(Camera* camera);

private:
    Camera* camera;
    int oldMouseX;
    int oldMouseY;
    double deltaMovement;

    void turn(double yawChange, double pitchChange, double rollChange);
    void turnWithDrag(int deltaX, int deltaY);
};

#endif
