import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Camera } from "../../environment/camera/Camera.js";
import { SceneWalker } from "../../environment/scene/SceneWalker.js";
import { WalkCommand } from "../../environment/scene/WalkCommand.js";
import type { WalkCommandSource } from "../../environment/scene/WalkCommandSource.js";
import { CameraController } from "./CameraController.js";
import { CameraControllerAquynza } from "./CameraControllerAquynza.js";
import { KeyEvent } from "../KeyEvent.js";
import type { MouseEvent } from "../MouseEvent.js";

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
export class CameraControllerWalker extends CameraController {
    // The moves and the turns of a command: walking, running, and the slow
    // turn, in the units of the Doom engine (forwardmove, sidemove and angleturn)
    private static readonly FORWARD_MOVES: readonly number[] = [0x19, 0x32];
    private static readonly SIDE_MOVES: readonly number[] = [0x18, 0x28];
    private static readonly ANGLE_TURNS: readonly number[] = [640, 1280, 320];
    private static readonly SLOW_TURN = 2;

    /// A turn goes slow while it is held less tics than these (SLOWTURNTICS: the first 5 tics)
    public static readonly SLOW_TURN_TICS = 6;
    /// The most tics that a tick runs, so a pause does not run the one who walks far
    public static readonly MAXIMUM_TICS_PER_TICK = 10;
    /// The turn of a pixel of the mouse, in 1/65536 of a turn
    public static readonly MOUSE_TURN = 8;
    /// The moves and the turns, walking and running
    public static readonly WALK = 0;
    public static readonly RUN = 1;

    /// BORROW: controlled camera, of the caller; must outlive this controller
    private cameraRef: Camera;
    /// BORROW: walker of the caller; must outlive this controller
    private readonly walkerRef: SceneWalker;
    // The camera while the one who walks has no ground
    private readonly flying: CameraControllerAquynza;
    private forward: boolean;
    private backward: boolean;
    private turnLeft: boolean;
    private turnRight: boolean;
    private strafeLeft: boolean;
    private strafeRight: boolean;
    private running: boolean;
    private strafing: boolean;
    private alwaysRunning: boolean;
    private turnHeld: number;
    private mouseTurn: number;
    private mouseMove: number;
    private lastMouseX: number;
    private lastMouseY: number;
    private started: boolean;
    private startTime: number;
    private ticsDone: number;
    /// BORROW: command source of the caller, null for the keys and the mouse; must outlive its use here
    private commandSourceRef: WalkCommandSource | null;

    /**
    The controller of the camera of the one who walks, which must outlive it
    */
    /// BORROW: `inCameraRef`: kept in attribute `cameraRef`, `cameraRef`
    /// BORROW: `inWalkerRef`: kept in attribute `walkerRef`
    public constructor(inCameraRef: Camera, inWalkerRef: SceneWalker) {
        super();
        this.cameraRef = inCameraRef;
        this.walkerRef = inWalkerRef;
        this.flying = new CameraControllerAquynza(inCameraRef);
        this.forward = false;
        this.backward = false;
        this.turnLeft = false;
        this.turnRight = false;
        this.strafeLeft = false;
        this.strafeRight = false;
        this.running = false;
        this.strafing = false;
        this.alwaysRunning = false;
        this.turnHeld = 0;
        this.mouseTurn = 0;
        this.mouseMove = 0;
        this.lastMouseX = 0;
        this.lastMouseY = 0;
        this.started = false;
        this.startTime = 0.0;
        this.ticsDone = 0;
        this.commandSourceRef = null;
        this.updateCamera();
    }

    /**
    @param sourceRef where the commands of the next tics come from, or null for
    the keys and the mouse
    */
    /// BORROW: `sourceRef`: kept in attribute `commandSourceRef`
    public setCommandSource(sourceRef: WalkCommandSource | null): void {
        this.commandSourceRef = sourceRef;
    }

    private static clampMove(move: number): number {
        if (move > WalkCommand.MAXIMUM_MOVE) {
            return WalkCommand.MAXIMUM_MOVE;
        }
        if (move < -WalkCommand.MAXIMUM_MOVE) {
            return -WalkCommand.MAXIMUM_MOVE;
        }
        return move;
    }

    private isFlying(): boolean {
        return this.walkerRef.getStatus() === SceneWalker.NO_GROUND;
    }

    /// BORROW (return): controlled camera, of the program that gave it to the controller
    public getCamera(): Camera {
        return this.cameraRef;
    }

    /// BORROW: `inCameraRef`: camera of the caller, kept by the controller; must outlive it or be replaced before
    public setCamera(inCameraRef: Camera): void {
        this.cameraRef = inCameraRef;
        this.flying.setCamera(inCameraRef);
        this.updateCamera();
    }

    /**
    The moves of the one who walks are its own: the factor changes the flight
    */
    public setDeltaMovement(factor: number): void {
        this.flying.setDeltaMovement(factor);
    }

    private setKey(keyEvent: KeyEvent, down: boolean): boolean {
        this.running = (keyEvent.getModifierMask() & KeyEvent.MASK_SHIFT) !== 0;
        this.strafing = (keyEvent.getModifierMask() & KeyEvent.MASK_ALT) !== 0;
        switch (keyEvent.getKeycode()) {
            case KeyEvent.KEY_UP:
            case KeyEvent.KEY_w:
            case KeyEvent.KEY_W:
                this.forward = down;
                return true;
            case KeyEvent.KEY_DOWN:
            case KeyEvent.KEY_s:
            case KeyEvent.KEY_S:
                this.backward = down;
                return true;
            case KeyEvent.KEY_LEFT:
                this.turnLeft = down;
                return true;
            case KeyEvent.KEY_RIGHT:
                this.turnRight = down;
                return true;
            case KeyEvent.KEY_a:
            case KeyEvent.KEY_A:
            case KeyEvent.KEY_COMMA:
                this.strafeLeft = down;
                return true;
            case KeyEvent.KEY_d:
            case KeyEvent.KEY_D:
            case KeyEvent.KEY_PERIOD:
                this.strafeRight = down;
                return true;
            case KeyEvent.KEY_CAPSLOCK:
                if (down) {
                    this.alwaysRunning = !this.alwaysRunning;
                }
                return true;
            default:
                return false;
        }
    }

    public processKeyPressedEvent(keyEvent: KeyEvent): boolean {
        if (this.isFlying()) {
            return this.flying.processKeyPressedEvent(keyEvent);
        }
        return this.setKey(keyEvent, true);
    }

    public processKeyReleasedEvent(keyEvent: KeyEvent): boolean {
        if (this.isFlying()) {
            return this.flying.processKeyReleasedEvent(keyEvent);
        }
        return this.setKey(keyEvent, false);
    }

    public processMousePressedEvent(e: MouseEvent): boolean {
        if (this.isFlying()) {
            return this.flying.processMousePressedEvent(e);
        }
        this.lastMouseX = e.getX();
        this.lastMouseY = e.getY();
        return true;
    }

    public processMouseReleasedEvent(e: MouseEvent): boolean {
        if (this.isFlying()) {
            return this.flying.processMouseReleasedEvent(e);
        }
        return true;
    }

    public processMouseClickedEvent(e: MouseEvent): boolean {
        if (this.isFlying()) {
            return this.flying.processMouseClickedEvent(e);
        }
        return false;
    }

    public processMouseMovedEvent(e: MouseEvent): boolean {
        if (this.isFlying()) {
            return this.flying.processMouseMovedEvent(e);
        }
        this.lastMouseX = e.getX();
        this.lastMouseY = e.getY();
        return false;
    }

    public processMouseDraggedEvent(e: MouseEvent): boolean {
        if (this.isFlying()) {
            return this.flying.processMouseDraggedEvent(e);
        }
        // To the right turns right, up walks forward
        this.mouseTurn -= (e.getX() - this.lastMouseX) * CameraControllerWalker.MOUSE_TURN;
        this.mouseMove -= e.getY() - this.lastMouseY;
        this.lastMouseX = e.getX();
        this.lastMouseY = e.getY();
        return true;
    }

    public processMouseWheelEvent(e: MouseEvent): boolean {
        if (this.isFlying()) {
            return this.flying.processMouseWheelEvent(e);
        }
        return false;
    }

    private buildCommand(): WalkCommand {
        const speed = this.running || this.alwaysRunning ? CameraControllerWalker.RUN : CameraControllerWalker.WALK;
        let forwardMove = 0;
        let sideMove = 0;
        let angleTurn = 0;
        // The turns start slow, as with the keyboard of the engine
        if (this.turnLeft || this.turnRight) {
            this.turnHeld++;
        } else {
            this.turnHeld = 0;
        }
        const turnSpeed =
            this.turnHeld < CameraControllerWalker.SLOW_TURN_TICS ? CameraControllerWalker.SLOW_TURN : speed;
        if (this.strafing) {
            if (this.turnRight) {
                sideMove += CameraControllerWalker.SIDE_MOVES[speed]!;
            }
            if (this.turnLeft) {
                sideMove -= CameraControllerWalker.SIDE_MOVES[speed]!;
            }
        } else {
            if (this.turnRight) {
                angleTurn -= CameraControllerWalker.ANGLE_TURNS[turnSpeed]!;
            }
            if (this.turnLeft) {
                angleTurn += CameraControllerWalker.ANGLE_TURNS[turnSpeed]!;
            }
        }
        if (this.forward) {
            forwardMove += CameraControllerWalker.FORWARD_MOVES[speed]!;
        }
        if (this.backward) {
            forwardMove -= CameraControllerWalker.FORWARD_MOVES[speed]!;
        }
        if (this.strafeRight) {
            sideMove += CameraControllerWalker.SIDE_MOVES[speed]!;
        }
        if (this.strafeLeft) {
            sideMove -= CameraControllerWalker.SIDE_MOVES[speed]!;
        }
        // The mouse moves of the tic
        angleTurn += this.mouseTurn;
        forwardMove += this.mouseMove;
        this.mouseTurn = 0;
        this.mouseMove = 0;
        // The turn is a short, as the angleturn of the engine
        return new WalkCommand(
            CameraControllerWalker.clampMove(forwardMove),
            CameraControllerWalker.clampMove(sideMove),
            (angleTurn << 16) >> 16,
        );
    }

    /**
    Runs the tics that are due at the given time, in seconds
    */
    public override tick(inCurrentTime: number): void {
        if (this.isFlying()) {
            this.flying.tick(inCurrentTime);
            return;
        }
        if (!this.started) {
            this.started = true;
            this.startTime = inCurrentTime;
            this.ticsDone = 0;
            return;
        }
        const due = Math.trunc((inCurrentTime - this.startTime) * this.walkerRef.getTicsPerSecond());
        if (due - this.ticsDone > CameraControllerWalker.MAXIMUM_TICS_PER_TICK) {
            this.ticsDone = due - CameraControllerWalker.MAXIMUM_TICS_PER_TICK;
        }
        if (due <= this.ticsDone) {
            return;
        }
        // The tics stop at the one that stops the one who walks (the player leaves the map)
        for (; this.ticsDone < due && this.walkerRef.getStatus() === SceneWalker.WALKING; this.ticsDone++) {
            /// BORROW: result of `WalkCommandSource.nextCommand`; valid in this function
            const commandRef =
                this.commandSourceRef === null ? this.buildCommand() : this.commandSourceRef.nextCommand();
            if (commandRef === null) {
                break;
            }
            this.walkerRef.tic(commandRef);
        }
        this.updateCamera();
    }

    /**
    C++ also returns when the camera is null; the TypeScript camera is never null
    */
    private updateCamera(): void {
        if (this.isFlying()) {
            return;
        }
        const eye = this.walkerRef.getEyePosition();
        const yaw = this.walkerRef.getYaw();
        this.cameraRef.setUpDirect(new Vector3Dd(0, 0, 1));
        this.cameraRef.setPosition(eye);
        this.cameraRef.setFocusedPositionMaintainingOrthogonality(
            eye.add(new Vector3Dd(Math.cos(yaw), Math.sin(yaw), 0.0)),
        );
    }
}
