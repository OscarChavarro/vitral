#ifndef __CMR_CNTRLLR_GGL_ERTH__
#define __CMR_CNTRLLR_GGL_ERTH__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/camera/CameraController.h"
class Camera;

/**
Flies the camera over the ground plane z = 0, in the style of Google Earth.

Mouse: dragging moves the camera so the point of the ground under the
mouse follows it; the wheel raises (forward) or lowers (backward) it.

Keys: z and Z lower and raise it, the arrows turn it (yaw and pitch, by an
angle that depends on the field of view), S and s roll it 5 degrees, x/X
and y/Y move it along the axes by the last height step, N/n and F/f move
the near and far planes by 0.5, A/a and p change the view volume as in
`CameraController`, and i prints it.

A height step is a tenth of the power of ten nearest to the height, and
the camera stays between `MINIMUM_HEIGHT` and `MAXIMUM_HEIGHT`; when its
height changes, the near and far planes follow the height before it.
*/
class CameraControllerGoogleEarth : public CameraController {
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /** Lowest height that the camera goes down to */
    static const double MINIMUM_HEIGHT;

    /** Height that the camera stays under */
    static const double MAXIMUM_HEIGHT;

    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner); never deleted here.
    explicit CameraControllerGoogleEarth(Camera* cameraRef);
    virtual ~CameraControllerGoogleEarth() {}

    /**
    @return the distance that the keys x/X and y/Y move the camera: the
    last height step
    */
    double getJumpStep() const;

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

    /**
    The keys move the camera by the height step: the delta movement is not
    used.
    */
    void setDeltaMovement(double factor);

    /**
    Raises the camera by the given distance, below `MAXIMUM_HEIGHT`, and
    fits the near and far planes to the height before it.
    */
    void zoomOut(double jumpValue);

    /**
    Lowers the camera by the given distance, down to `MINIMUM_HEIGHT`, and
    fits the near and far planes to the height before it.
    */
    void zoomIn(double jumpValue);

private:
    /// BORROW: controlled camera, of the caller; must outlive this controller; never deleted here.
    Camera* cameraRef;
    double jumpStep;
    int xOld;
    int yOld;

    /// BORROW: `pointRef`: valid during the call; never deleted here.
    BOOLEAN groundPoint(int x, int y, Vector3Dd* pointRef) const;
    static double heightStep(double height);
    void changeHeight(double change);
    BOOLEAN stepHeight(int direction);
    void turn(double yawChange, double pitchChange, double rollChange);
};

#endif
