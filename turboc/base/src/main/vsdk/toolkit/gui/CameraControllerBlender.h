#ifndef __CAMERA_CONTROLLER_BLENDER__
#define __CAMERA_CONTROLLER_BLENDER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/CameraController.h"
class Camera;

/**
Moves the camera with the numeric keypad, in the style of Blender.

Keys: 4 and 6 turn the camera, and its position, 5 degrees around the z
axis, 2 and 8 around its left axis; with Ctrl they move it instead along
its left axis (4 and 6) or its up axis (2 and 8). + and - move it along its
front axis, 1 resets its rotation and 5 switches between the perspective
and the orthogonal projections. The moves are of `STEP` units (the delta
movement is not used), and after a key the orthogonal zoom follows the
distance from the camera to the origin. The mouse does not change it.
*/
class CameraControllerBlender : public CameraController {
public:
    static const Class CLASS;
    virtual const Class *getClass() const;

    explicit CameraControllerBlender(Camera* camera);
    virtual ~CameraControllerBlender() {}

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

    /**
    The keys move the camera by `STEP`: the delta movement is not used.
    */
    void setDeltaMovement(double factor);

private:
    /** Distance that the keys move the camera */
    static const double STEP;

    Camera* camera;

    void turnAroundOrigin(double angle, const Vector3Dd& rotationAxis);
    void move(const Vector3Dd& translation);
    void turnOrMove(BOOLEAN control, double angle,
        const Vector3Dd& rotationAxis, const Vector3Dd& direction);
};

#endif
