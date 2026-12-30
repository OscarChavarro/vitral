#ifndef __CAMERA_NVIDIA_ORBIT_CONTROLLER__
#define __CAMERA_NVIDIA_ORBIT_CONTROLLER__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/camera/CameraController.h"
class Camera;

/**
Orbits the camera around a target as the viewer of the NVIDIA demos of 2003:
the y axis is up, and a camera without any turn looks along -z. The camera
never rolls, never goes over the poles, and stays between two distances
from the target.

Mouse: dragging with button 1 orbits the camera (half a turn from one side
of the viewport to the other), with button 3 changes its distance, and with
button 2 slides the target with the pointer. The size of the viewport is
the one of the camera. The keys and the wheel do nothing, as in the
original.

A program that draws in a part of its window can call `rotate`, `approach`
and `slide` itself. Their movements are parts of the picture: 1 is from one
side to the other one, to the right and down.

This class exists only in the C++ port.
*/
class CameraNvidiaOrbitController : public CameraController {
public:
    /**
    Places the camera at the given distance from the target, looking at it
    along -z.
    */
    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner); never deleted here.
    CameraNvidiaOrbitController(Camera* cameraRef, const Vector3Dd& target, double distance);
    virtual ~CameraNvidiaOrbitController() {}

    /**
    Places a camera that is turned `pitch` radians around the x axis and
    then `yaw` radians around the y axis; without them it looks along -z.
    */
    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    static void placeCamera(Camera* cameraRef, const Vector3Dd& position, double yaw, double pitch);

    /// Goes back to where the camera was when this controller was made.
    void restart();
    void rotate(double right, double down);
    void approach(double down);
    /// @param aspect width of the picture divided by its height
    void slide(double right, double down, double aspect);

    Vector3Dd getTarget() const;
    double getDistance() const;
    double getYaw() const;
    double getPitch() const;

    /// The distance stays between both. By default they are 60 and 3000.
    void setDistanceLimits(double closest, double furthest);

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
    /// The new camera goes to the place of this controller.
    /// BORROW: `cameraRef`: camera of the caller, kept by the controller; must outlive it or be
    /// replaced before; never deleted here.
    void setCamera(Camera* cameraRef) override;
    /// Does nothing: the movements depend only on the size of the picture.
    void setDeltaMovement(double factor) override;

private:
    /// Radians, a little less than a quarter of a turn
    static const double LARGEST_PITCH;

    /// BORROW: controlled camera, of the caller; must outlive this controller; never deleted here.
    Camera* cameraRef;
    Vector3Dd target;
    Vector3Dd startTarget;
    double yaw;
    double pitch;
    double distance;
    double startDistance;
    double closestDistance;
    double furthestDistance;
    int oldMouseX;
    int oldMouseY;

    void updateCamera();
};

#endif
