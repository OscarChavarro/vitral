#include <math.h>

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/scene/SceneWalker.h"
#include "vsdk/toolkit/environment/scene/WalkCommandSource.h"
#include "vsdk/toolkit/gui/camera/CameraControllerWalker.h"

const long CameraControllerWalker::FORWARD_MOVES[2] = { 0x19, 0x32 };
const long CameraControllerWalker::SIDE_MOVES[2] = { 0x18, 0x28 };
const long CameraControllerWalker::ANGLE_TURNS[3] = { 640, 1280, 320 };



long CameraControllerWalker::clampMove(long move)
{
    if (move > WalkCommand::MAXIMUM_MOVE)
    {
        return WalkCommand::MAXIMUM_MOVE;
    }
    if (move < -WalkCommand::MAXIMUM_MOVE)
    {
        return -WalkCommand::MAXIMUM_MOVE;
    }
    return move;
}

CameraControllerWalker::CameraControllerWalker(Camera *inCameraRef, SceneWalker *inWalkerRef)
    : cameraRef(inCameraRef), walkerRef(inWalkerRef), flying(inCameraRef), forward(FALSE), backward(FALSE), turnLeft(FALSE),
      turnRight(FALSE), strafeLeft(FALSE), strafeRight(FALSE), running(FALSE), strafing(FALSE), alwaysRunning(FALSE),
      turnHeld(0), mouseTurn(0), mouseMove(0), lastMouseX(0), lastMouseY(0), started(FALSE), startTime(0.0), ticsDone(0),
      commandSourceRef(NULL)
{
    updateCamera();
}

void CameraControllerWalker::setCommandSource(WalkCommandSource *sourceRef)
{
    commandSourceRef = sourceRef;
}

BOOLEAN CameraControllerWalker::isFlying() const
{
    return walkerRef->getStatus() == SceneWalker::NO_GROUND;
}

void CameraControllerWalker::setCamera(Camera *inCameraRef)
{
    cameraRef = inCameraRef;
    flying.setCamera(inCameraRef);
    updateCamera();
}

/**
The moves of the one who walks are its own: the factor changes the flight
*/
void CameraControllerWalker::setDeltaMovement(double factor)
{
    flying.setDeltaMovement(factor);
}

BOOLEAN CameraControllerWalker::setKey(const KeyEvent &keyEvent, BOOLEAN down)
{
    running = (keyEvent.getModifierMask() & KeyEvent::MASK_SHIFT) != 0;
    strafing = (keyEvent.getModifierMask() & KeyEvent::MASK_ALT) != 0;
    switch (keyEvent.getKeycode())
    {
        case KeyEvent::KEY_UP:
        case KeyEvent::KEY_w:
        case KeyEvent::KEY_W:
            forward = down;
            return TRUE;
        case KeyEvent::KEY_DOWN:
        case KeyEvent::KEY_s:
        case KeyEvent::KEY_S:
            backward = down;
            return TRUE;
        case KeyEvent::KEY_LEFT:
            turnLeft = down;
            return TRUE;
        case KeyEvent::KEY_RIGHT:
            turnRight = down;
            return TRUE;
        case KeyEvent::KEY_a:
        case KeyEvent::KEY_A:
        case KeyEvent::KEY_COMMA:
            strafeLeft = down;
            return TRUE;
        case KeyEvent::KEY_d:
        case KeyEvent::KEY_D:
        case KeyEvent::KEY_PERIOD:
            strafeRight = down;
            return TRUE;
        case KeyEvent::KEY_CAPSLOCK:
            if (down)
            {
                alwaysRunning = !alwaysRunning;
            }
            return TRUE;
        default:
            return FALSE;
    }
}

BOOLEAN CameraControllerWalker::processKeyPressedEvent(const KeyEvent &keyEvent)
{
    if (isFlying())
    {
        return flying.processKeyPressedEvent(keyEvent);
    }
    return setKey(keyEvent, TRUE);
}

BOOLEAN CameraControllerWalker::processKeyReleasedEvent(const KeyEvent &keyEvent)
{
    if (isFlying())
    {
        return flying.processKeyReleasedEvent(keyEvent);
    }
    return setKey(keyEvent, FALSE);
}

BOOLEAN CameraControllerWalker::processMousePressedEvent(const MouseEvent &e)
{
    if (isFlying())
    {
        return flying.processMousePressedEvent(e);
    }
    lastMouseX = e.getX();
    lastMouseY = e.getY();
    return TRUE;
}

BOOLEAN CameraControllerWalker::processMouseReleasedEvent(const MouseEvent &e)
{
    if (isFlying())
    {
        return flying.processMouseReleasedEvent(e);
    }
    return TRUE;
}

BOOLEAN CameraControllerWalker::processMouseClickedEvent(const MouseEvent &e)
{
    if (isFlying())
    {
        return flying.processMouseClickedEvent(e);
    }
    return FALSE;
}

BOOLEAN CameraControllerWalker::processMouseMovedEvent(const MouseEvent &e)
{
    if (isFlying())
    {
        return flying.processMouseMovedEvent(e);
    }
    lastMouseX = e.getX();
    lastMouseY = e.getY();
    return FALSE;
}

BOOLEAN CameraControllerWalker::processMouseDraggedEvent(const MouseEvent &e)
{
    if (isFlying())
    {
        return flying.processMouseDraggedEvent(e);
    }
    // To the right turns right, up walks forward
    mouseTurn -= (e.getX() - lastMouseX) * MOUSE_TURN;
    mouseMove -= e.getY() - lastMouseY;
    lastMouseX = e.getX();
    lastMouseY = e.getY();
    return TRUE;
}

BOOLEAN CameraControllerWalker::processMouseWheelEvent(const MouseEvent &e)
{
    if (isFlying())
    {
        return flying.processMouseWheelEvent(e);
    }
    return FALSE;
}

WalkCommand CameraControllerWalker::buildCommand()
{
    const long speed = (running || alwaysRunning) ? (long)RUN : (long)WALK;
    long forwardMove = 0;
    long sideMove = 0;
    long angleTurn = 0;

    // The turns start slow, as with the keyboard of the engine
    if (turnLeft || turnRight)
    {
        turnHeld++;
    }
    else
    {
        turnHeld = 0;
    }
    const long turnSpeed = turnHeld < SLOW_TURN_TICS ? SLOW_TURN : speed;
    if (strafing)
    {
        if (turnRight)
        {
            sideMove += SIDE_MOVES[speed];
        }
        if (turnLeft)
        {
            sideMove -= SIDE_MOVES[speed];
        }
    }
    else
    {
        if (turnRight)
        {
            angleTurn -= ANGLE_TURNS[turnSpeed];
        }
        if (turnLeft)
        {
            angleTurn += ANGLE_TURNS[turnSpeed];
        }
    }
    if (forward)
    {
        forwardMove += FORWARD_MOVES[speed];
    }
    if (backward)
    {
        forwardMove -= FORWARD_MOVES[speed];
    }
    if (strafeRight)
    {
        sideMove += SIDE_MOVES[speed];
    }
    if (strafeLeft)
    {
        sideMove -= SIDE_MOVES[speed];
    }

    // The mouse moves of the tic
    angleTurn += mouseTurn;
    forwardMove += mouseMove;
    mouseTurn = 0;
    mouseMove = 0;
    // The turn is a short, as the angleturn of the engine
    return WalkCommand(clampMove(forwardMove), clampMove(sideMove), ((short)(angleTurn)));
}

/**
Runs the tics that are due at the given time, in seconds
*/
void CameraControllerWalker::tick(double inCurrentTime)
{
    if (isFlying())
    {
        flying.tick(inCurrentTime);
        return;
    }
    if (!started)
    {
        started = TRUE;
        startTime = inCurrentTime;
        ticsDone = 0;
        return;
    }
    const long due = ((long)((inCurrentTime - startTime) * walkerRef->getTicsPerSecond()));
    if (due - ticsDone > MAXIMUM_TICS_PER_TICK)
    {
        ticsDone = due - MAXIMUM_TICS_PER_TICK;
    }
    if (due <= ticsDone)
    {
        return;
    }
    // The tics stop at the one that stops the one who walks (the player leaves the map)
    for (; ticsDone < due && walkerRef->getStatus() == SceneWalker::WALKING; ticsDone++)
    {
        if (commandSourceRef == NULL)
        {
            walkerRef->tic(buildCommand());
            continue;
        }
        /// BORROW: result of `WalkCommandSource::nextCommand`; valid in this function; never
        /// deleted here.
        const WalkCommand *commandRef = commandSourceRef->nextCommand();
        if (commandRef == NULL)
        {
            break;
        }
        walkerRef->tic(*commandRef);
    }
    updateCamera();
}

void CameraControllerWalker::updateCamera()
{
    if (cameraRef == NULL || isFlying())
    {
        return;
    }
    const Vector3Dd eye = walkerRef->getEyePosition();
    const double yaw = walkerRef->getYaw();
    cameraRef->setUpDirect(Vector3Dd(0, 0, 1));
    cameraRef->setPosition(eye);
    cameraRef->setFocusedPositionMaintainingOrthogonality(eye.add(Vector3Dd(cos(yaw), sin(yaw), 0.0)));
}

const Class CameraControllerWalker::CLASS = { "CameraControllerWalker", &CameraController::CLASS };

const Class *CameraControllerWalker::getClass() const
{
    return &CLASS;
}
