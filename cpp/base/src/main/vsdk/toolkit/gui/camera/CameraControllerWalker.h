#ifndef __VSDK_CAMERA_CONTROLLER_WALKER__
#define __VSDK_CAMERA_CONTROLLER_WALKER__

#include "vsdk/toolkit/environment/scene/WalkCommand.h"
#include "vsdk/toolkit/environment/scene/WalkCommandSource.h"
#include "vsdk/toolkit/gui/camera/CameraController.h"
#include "vsdk/toolkit/gui/camera/CameraControllerAquynza.h"

class Camera;
class SceneWalker;

/**
Drives a camera from the eyes of the one who walks in a scene (SceneWalker), as the Doom engine drives the view of
the player: the keys and the mouse make the commands of the tics (WalkCommand, as G_BuildTiccmd), the one who walks
moves with them, and the camera looks from its eyes.
Keys: the arrows or W and S walk and turn, A and D, the comma and the period step sideways, the arrows step sideways
with Alt, Shift runs and Caps Lock runs always, as in the engine.  Dragging the mouse with a button down turns and
walks.  Only the walk: the other keys are left to the host, as what the one who walks does to the things of its
scene.
tick() runs the tics that are due at the tics per second of the one who walks.  With a WalkCommandSource
(setCommandSource) the commands come from it instead of the keys and the mouse, and the tics stop when it has no
more.  While it has no ground (NO_GROUND),
the events and the ticks go to a CameraControllerAquynza of the same camera, which flies.
*/
class CameraControllerWalker : public CameraController
{
  private:
    // The moves and the turns of a command: walking, running, and the slow
    // turn, in the units of the Doom engine (forwardmove, sidemove and angleturn)
    static constexpr int FORWARD_MOVES[2] = { 0x19, 0x32 };
    static constexpr int SIDE_MOVES[2] = { 0x18, 0x28 };
    static constexpr int ANGLE_TURNS[3] = { 640, 1280, 320 };
    static constexpr int SLOW_TURN = 2;

    static int clampMove(int move);

  public:
    /// A turn goes slow while it is held less tics than these (SLOWTURNTICS: the first 5 tics)
    static constexpr int SLOW_TURN_TICS = 6;

    /// The most tics that a tick runs, so a pause does not run the one who walks far
    static constexpr int MAXIMUM_TICS_PER_TICK = 10;

    /// The turn of a pixel of the mouse, in 1/65536 of a turn
    static constexpr int MOUSE_TURN = 8;

    /// The moves and the turns, walking and running
    static constexpr int WALK = 0;
    static constexpr int RUN = 1;

  private:
    /// BORROW: controlled camera, of the caller; must outlive this controller; never deleted here.
    Camera *cameraRef;
    /// BORROW: walker of the caller; must outlive this controller; never deleted here.
    SceneWalker *walkerRef;

    // The camera while the one who walks has no ground
    CameraControllerAquynza flying;

    bool forward;
    bool backward;
    bool turnLeft;
    bool turnRight;
    bool strafeLeft;
    bool strafeRight;
    bool running;
    bool strafing;
    bool alwaysRunning;
    int turnHeld;
    int mouseTurn;
    int mouseMove;
    int lastMouseX;
    int lastMouseY;
    bool started;
    double startTime;
    long int ticsDone;
    /// BORROW: command source of the caller, null for the keys and the mouse; must outlive its use
    /// here; never deleted here.
    WalkCommandSource *commandSourceRef;

    bool isFlying() const;
    bool setKey(const KeyEvent &keyEvent, bool down);
    WalkCommand buildCommand();
    void updateCamera();

  public:
    /**
    The controller of the camera of the one who walks, which must outlive it
    */
    /// BORROW: `inCameraRef`: kept in attribute `cameraRef`, `cameraRef` (see its owner); never
    /// deleted here.
    /// BORROW: `inWalkerRef`: kept in attribute `walkerRef` (see its owner); never deleted here.
    CameraControllerWalker(Camera *inCameraRef, SceneWalker *inWalkerRef);

    /**
    @param sourceRef where the commands of the next tics come from, or null for
    the keys and the mouse (not owned: it must outlive its use here)
    */
    /// BORROW: `sourceRef`: kept in attribute `commandSourceRef` (see its owner); never deleted
    /// here.
    void setCommandSource(WalkCommandSource *sourceRef);

    bool processKeyPressedEvent(const KeyEvent &keyEvent) override;
    bool processKeyReleasedEvent(const KeyEvent &keyEvent) override;
    bool processMousePressedEvent(const MouseEvent &e) override;
    bool processMouseReleasedEvent(const MouseEvent &e) override;
    bool processMouseClickedEvent(const MouseEvent &e) override;
    bool processMouseMovedEvent(const MouseEvent &e) override;
    bool processMouseDraggedEvent(const MouseEvent &e) override;
    bool processMouseWheelEvent(const MouseEvent &e) override;
    /// BORROW (return): controlled camera, of the program that gave it to the controller; never
    /// deleted by the caller.
    Camera *getCamera() override;
    /// BORROW: `inCameraRef`: camera of the caller, kept by the controller; must outlive it or be
    /// replaced before; never deleted here.
    void setCamera(Camera *inCameraRef) override;
    void setDeltaMovement(double factor) override;
    void tick(double inCurrentTime) override;
};

inline Camera *CameraControllerWalker::getCamera()
{
    return cameraRef;
}

#endif
