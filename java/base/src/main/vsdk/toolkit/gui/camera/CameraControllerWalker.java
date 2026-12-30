package vsdk.toolkit.gui.camera;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.scene.SceneWalker;
import vsdk.toolkit.environment.scene.WalkCommand;
import vsdk.toolkit.environment.scene.WalkCommandSource;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;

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
public class CameraControllerWalker extends CameraController
{
    /// A turn goes slow while it is held less tics than these (SLOWTURNTICS: the first 5 tics)
    public static final int SLOW_TURN_TICS = 6;

    /// The most tics that a tick runs, so a pause does not run the one who walks far
    public static final int MAXIMUM_TICS_PER_TICK = 10;

    /// The turn of a pixel of the mouse, in 1/65536 of a turn
    public static final int MOUSE_TURN = 8;

    /// The moves and the turns, walking and running
    public static final int WALK = 0;
    public static final int RUN = 1;

    // The moves and the turns of a command: walking, running, and the slow
    // turn, in the units of the Doom engine (forwardmove, sidemove and angleturn)
    private static final int[] FORWARD_MOVES = { 0x19, 0x32 };
    private static final int[] SIDE_MOVES = { 0x18, 0x28 };
    private static final int[] ANGLE_TURNS = { 640, 1280, 320 };
    private static final int SLOW_TURN = 2;

    /// BORROW: controlled camera, of the caller; must outlive this controller.
    private Camera cameraRef;
    /// BORROW: walker of the caller; must outlive this controller.
    private final SceneWalker walkerRef;

    // The camera while the one who walks has no ground
    private final CameraControllerAquynza flying;

    private boolean forward;
    private boolean backward;
    private boolean turnLeft;
    private boolean turnRight;
    private boolean strafeLeft;
    private boolean strafeRight;
    private boolean running;
    private boolean strafing;
    private boolean alwaysRunning;
    private int turnHeld;
    private int mouseTurn;
    private int mouseMove;
    private int lastMouseX;
    private int lastMouseY;
    private boolean started;
    private double startTime;
    private long ticsDone;
    /// BORROW: command source of the caller, null for the keys and the mouse; must outlive its use
    /// here.
    private WalkCommandSource commandSourceRef;

    /**
    The controller of the camera of the one who walks, which must outlive it
    */
    /// BORROW: `inCameraRef`: kept in attribute `cameraRef` (see its owner).
    /// BORROW: `inWalkerRef`: kept in attribute `walkerRef` (see its owner).
    public CameraControllerWalker(Camera inCameraRef, SceneWalker inWalkerRef)
    {
        cameraRef = inCameraRef;
        walkerRef = inWalkerRef;
        flying = new CameraControllerAquynza(inCameraRef);
        forward = false;
        backward = false;
        turnLeft = false;
        turnRight = false;
        strafeLeft = false;
        strafeRight = false;
        running = false;
        strafing = false;
        alwaysRunning = false;
        turnHeld = 0;
        mouseTurn = 0;
        mouseMove = 0;
        lastMouseX = 0;
        lastMouseY = 0;
        started = false;
        startTime = 0.0;
        ticsDone = 0;
        commandSourceRef = null;
        updateCamera();
    }

    /**
    @param sourceRef where the commands of the next tics come from, or null for
    the keys and the mouse
    */
    /// BORROW: `sourceRef`: kept in attribute `commandSourceRef` (see its owner).
    public void setCommandSource(WalkCommandSource sourceRef)
    {
        commandSourceRef = sourceRef;
    }

    private static int clampMove(int move)
    {
        if ( move > WalkCommand.MAXIMUM_MOVE ) {
            return WalkCommand.MAXIMUM_MOVE;
        }
        if ( move < -WalkCommand.MAXIMUM_MOVE ) {
            return -WalkCommand.MAXIMUM_MOVE;
        }
        return move;
    }

    private boolean isFlying()
    {
        return walkerRef.getStatus() == SceneWalker.NO_GROUND;
    }

    /// BORROW (return): controlled camera, of the program that gave it to the controller.
    @Override
    public Camera getCamera()
    {
        return cameraRef;
    }

    /// BORROW: `inCameraRef`: camera of the caller, kept by the controller; must outlive it or be
    /// replaced before.
    @Override
    public void setCamera(Camera inCameraRef)
    {
        cameraRef = inCameraRef;
        flying.setCamera(inCameraRef);
        updateCamera();
    }

    /**
    The moves of the one who walks are its own: the factor changes the flight
    */
    @Override
    public void setDeltaMovement(double factor)
    {
        flying.setDeltaMovement(factor);
    }

    private boolean setKey(KeyEvent keyEvent, boolean down)
    {
        running = (keyEvent.getModifierMask() & KeyEvent.MASK_SHIFT) != 0;
        strafing = (keyEvent.getModifierMask() & KeyEvent.MASK_ALT) != 0;
        switch ( keyEvent.getKeycode() ) {
            case KeyEvent.KEY_UP:
            case KeyEvent.KEY_w:
            case KeyEvent.KEY_W:
                forward = down;
                return true;
            case KeyEvent.KEY_DOWN:
            case KeyEvent.KEY_s:
            case KeyEvent.KEY_S:
                backward = down;
                return true;
            case KeyEvent.KEY_LEFT:
                turnLeft = down;
                return true;
            case KeyEvent.KEY_RIGHT:
                turnRight = down;
                return true;
            case KeyEvent.KEY_a:
            case KeyEvent.KEY_A:
            case KeyEvent.KEY_COMMA:
                strafeLeft = down;
                return true;
            case KeyEvent.KEY_d:
            case KeyEvent.KEY_D:
            case KeyEvent.KEY_PERIOD:
                strafeRight = down;
                return true;
            case KeyEvent.KEY_CAPSLOCK:
                if ( down ) {
                    alwaysRunning = !alwaysRunning;
                }
                return true;
            default:
                return false;
        }
    }

    @Override
    public boolean processKeyPressedEvent(KeyEvent keyEvent)
    {
        if ( isFlying() ) {
            return flying.processKeyPressedEvent(keyEvent);
        }
        return setKey(keyEvent, true);
    }

    @Override
    public boolean processKeyReleasedEvent(KeyEvent keyEvent)
    {
        if ( isFlying() ) {
            return flying.processKeyReleasedEvent(keyEvent);
        }
        return setKey(keyEvent, false);
    }

    @Override
    public boolean processMousePressedEvent(MouseEvent e)
    {
        if ( isFlying() ) {
            return flying.processMousePressedEvent(e);
        }
        lastMouseX = e.getX();
        lastMouseY = e.getY();
        return true;
    }

    @Override
    public boolean processMouseReleasedEvent(MouseEvent e)
    {
        if ( isFlying() ) {
            return flying.processMouseReleasedEvent(e);
        }
        return true;
    }

    @Override
    public boolean processMouseClickedEvent(MouseEvent e)
    {
        if ( isFlying() ) {
            return flying.processMouseClickedEvent(e);
        }
        return false;
    }

    @Override
    public boolean processMouseMovedEvent(MouseEvent e)
    {
        if ( isFlying() ) {
            return flying.processMouseMovedEvent(e);
        }
        lastMouseX = e.getX();
        lastMouseY = e.getY();
        return false;
    }

    @Override
    public boolean processMouseDraggedEvent(MouseEvent e)
    {
        if ( isFlying() ) {
            return flying.processMouseDraggedEvent(e);
        }
        // To the right turns right, up walks forward
        mouseTurn -= (e.getX() - lastMouseX) * MOUSE_TURN;
        mouseMove -= e.getY() - lastMouseY;
        lastMouseX = e.getX();
        lastMouseY = e.getY();
        return true;
    }

    @Override
    public boolean processMouseWheelEvent(MouseEvent e)
    {
        if ( isFlying() ) {
            return flying.processMouseWheelEvent(e);
        }
        return false;
    }

    private WalkCommand buildCommand()
    {
        final int speed = (running || alwaysRunning) ? RUN : WALK;
        int forwardMove = 0;
        int sideMove = 0;
        int angleTurn = 0;

        // The turns start slow, as with the keyboard of the engine
        if ( turnLeft || turnRight ) {
            turnHeld++;
        }
        else {
            turnHeld = 0;
        }
        final int turnSpeed = turnHeld < SLOW_TURN_TICS ? SLOW_TURN : speed;
        if ( strafing ) {
            if ( turnRight ) {
                sideMove += SIDE_MOVES[speed];
            }
            if ( turnLeft ) {
                sideMove -= SIDE_MOVES[speed];
            }
        }
        else {
            if ( turnRight ) {
                angleTurn -= ANGLE_TURNS[turnSpeed];
            }
            if ( turnLeft ) {
                angleTurn += ANGLE_TURNS[turnSpeed];
            }
        }
        if ( forward ) {
            forwardMove += FORWARD_MOVES[speed];
        }
        if ( backward ) {
            forwardMove -= FORWARD_MOVES[speed];
        }
        if ( strafeRight ) {
            sideMove += SIDE_MOVES[speed];
        }
        if ( strafeLeft ) {
            sideMove -= SIDE_MOVES[speed];
        }

        // The mouse moves of the tic
        angleTurn += mouseTurn;
        forwardMove += mouseMove;
        mouseTurn = 0;
        mouseMove = 0;
        // The turn is a short, as the angleturn of the engine
        return new WalkCommand(clampMove(forwardMove), clampMove(sideMove), (short)angleTurn);
    }

    /**
    Runs the tics that are due at the given time, in seconds
    */
    @Override
    public void tick(double inCurrentTime)
    {
        if ( isFlying() ) {
            flying.tick(inCurrentTime);
            return;
        }
        if ( !started ) {
            started = true;
            startTime = inCurrentTime;
            ticsDone = 0;
            return;
        }
        final long due = (long)((inCurrentTime - startTime) * walkerRef.getTicsPerSecond());
        if ( due - ticsDone > MAXIMUM_TICS_PER_TICK ) {
            ticsDone = due - MAXIMUM_TICS_PER_TICK;
        }
        if ( due <= ticsDone ) {
            return;
        }
        // The tics stop at the one that stops the one who walks (the player leaves the map)
        for ( ; ticsDone < due && walkerRef.getStatus() == SceneWalker.WALKING; ticsDone++ ) {
            /// BORROW: result of `WalkCommandSource.nextCommand`; valid in this method.
            final WalkCommand commandRef = commandSourceRef == null ? buildCommand() : commandSourceRef.nextCommand();
            if ( commandRef == null ) {
                break;
            }
            walkerRef.tic(commandRef);
        }
        updateCamera();
    }

    private void updateCamera()
    {
        if ( cameraRef == null || isFlying() ) {
            return;
        }
        final Vector3Dd eye = walkerRef.getEyePosition();
        final double yaw = walkerRef.getYaw();
        cameraRef.setUpDirect(new Vector3Dd(0, 0, 1));
        cameraRef.setPosition(eye);
        cameraRef.setFocusedPositionMaintainingOrthogonality(eye.add(new Vector3Dd(Math.cos(yaw), Math.sin(yaw), 0.0)));
    }
}
