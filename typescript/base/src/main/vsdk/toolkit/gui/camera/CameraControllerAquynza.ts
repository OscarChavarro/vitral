import { Math as JavaMath } from "../../../../java/lang/Math.js";
import { Matrix4x4d } from "../../mathCore/linealAlgebra/Matrix4x4d.js";
import type { Camera } from "../../environment/camera/Camera.js";
import { CameraController } from "./CameraController.js";
import { KeyEvent } from "../KeyEvent.js";
import { MouseEvent } from "../MouseEvent.js";

/**
 * Flies the camera from its own point of view.
 *
 * Keys: the arrows turn it (yaw and pitch, by an angle that depends on the
 * field of view), S and s roll it 5 degrees, x/X, y/Y and z/Z move it by the
 * delta movement along the axes, the view volume keys of `CameraController`
 * (A/a, N/n, F/f and p) change its view volume, and i prints it.
 *
 * Mouse: dragging with button 1 turns it, with button 2 moves it sideways
 * and up or down, and with button 3 advances and rolls it; the wheel widens
 * or narrows its view volume.
 */
export class CameraControllerAquynza extends CameraController {
    /// BORROW: controlled camera, of the caller; must outlive this controller
    private cameraRef: Camera;
    private oldMouseX: number;
    private oldMouseY: number;
    private deltaMovement: number;

    /// BORROW: `cameraRef`: kept in attribute `cameraRef`
    public constructor(cameraRef: Camera) {
        super();
        this.cameraRef = cameraRef;
        this.oldMouseX = 0;
        this.oldMouseY = 0;
        this.deltaMovement = 0.25;
    }

    public getDeltaMovement(): number {
        return this.deltaMovement;
    }

    public override setDeltaMovement(val: number): void {
        this.deltaMovement = val;
    }

    /**
     * Turns the camera, in place, by the given changes of its Euler angles.
     */
    private turn(yawChange: number, pitchChange: number, rollChange: number): void {
        CameraController.setPose(
            this.cameraRef,
            this.cameraRef.getPosition(),
            this.cameraRef.getFocusedPosition(),
            CameraController.turned(this.cameraRef.getRotation(), yawChange, pitchChange, rollChange),
        );
    }

    public override processKeyPressedEvent(keyEvent: KeyEvent): boolean {
        const angleStep = CameraController.angleStepForFov(this.cameraRef.getFov());
        /// BORROW: attribute `cameraRef`; valid in this function
        const cameraRef = this.cameraRef;
        const delta = this.deltaMovement;

        switch (keyEvent.getKeycode()) {
            case KeyEvent.KEY_UP:
                this.turn(0, -angleStep, 0);
                return true;
            case KeyEvent.KEY_DOWN:
                this.turn(0, angleStep, 0);
                return true;
            case KeyEvent.KEY_LEFT:
                this.turn(angleStep, 0, 0);
                return true;
            case KeyEvent.KEY_RIGHT:
                this.turn(-angleStep, 0, 0);
                return true;
            case KeyEvent.KEY_S:
                this.turn(0, 0, -JavaMath.toRadians(5));
                return true;
            case KeyEvent.KEY_s:
                this.turn(0, 0, JavaMath.toRadians(5));
                return true;

            case KeyEvent.KEY_x:
                CameraController.translate(cameraRef, -delta, 0, 0);
                return true;
            case KeyEvent.KEY_X:
                CameraController.translate(cameraRef, delta, 0, 0);
                return true;
            case KeyEvent.KEY_y:
                CameraController.translate(cameraRef, 0, -delta, 0);
                return true;
            case KeyEvent.KEY_Y:
                CameraController.translate(cameraRef, 0, delta, 0);
                return true;
            case KeyEvent.KEY_z:
                CameraController.translate(cameraRef, 0, 0, -delta);
                return true;
            case KeyEvent.KEY_Z:
                CameraController.translate(cameraRef, 0, 0, delta);
                return true;

            case KeyEvent.KEY_i:
                console.log(String(cameraRef));
                return false;

            default:
                return CameraController.changeViewVolumeWithKey(cameraRef, keyEvent.getKeycode());
        }
    }

    public override processKeyReleasedEvent(_keyEvent: KeyEvent): boolean {
        return false;
    }

    public override processMousePressedEvent(e: MouseEvent): boolean {
        this.oldMouseX = e.getX();
        this.oldMouseY = e.getY();
        return false;
    }

    public override processMouseReleasedEvent(_e: MouseEvent): boolean {
        return false;
    }

    public override processMouseClickedEvent(_e: MouseEvent): boolean {
        return false;
    }

    public override processMouseMovedEvent(_e: MouseEvent): boolean {
        return false;
    }

    /**
     * Turns the camera around its up axis by -0.01 radians per unit of the
     * horizontal change of the mouse, after turning it around its left axis
     * by 0.01 radians per unit of the vertical change.
     */
    private turnWithDrag(deltaX: number, deltaY: number): void {
        let R = this.cameraRef.getRotation();
        const left = CameraController.axis(R, 1);
        const up = CameraController.axis(R, 2);

        R = new Matrix4x4d().axisRotation(0.01 * deltaY, left.x(), left.y(), left.z()).multiply(R);
        R = new Matrix4x4d().axisRotation(-0.01 * deltaX, up.x(), up.y(), up.z()).multiply(R);
        CameraController.setPose(this.cameraRef, this.cameraRef.getPosition(), this.cameraRef.getFocusedPosition(), R);
    }

    public override processMouseDraggedEvent(e: MouseEvent): boolean {
        const deltaX = CameraController.clampDragDelta(e.getX() - this.oldMouseX);
        const deltaY = CameraController.clampDragDelta(e.getY() - this.oldMouseY);
        const modifiers = e.getModifiers();

        this.oldMouseX = e.getX();
        this.oldMouseY = e.getY();

        if ((modifiers & MouseEvent.BUTTON1_DOWN_MASK) !== 0) {
            this.turnWithDrag(deltaX, deltaY);
            return true;
        }
        if ((modifiers & MouseEvent.BUTTON2_DOWN_MASK) !== 0) {
            CameraController.moveWithDrag(this.cameraRef, deltaX, deltaY, this.deltaMovement / 5);
            return true;
        }
        if ((modifiers & MouseEvent.BUTTON3_DOWN_MASK) !== 0) {
            CameraController.advanceWithDrag(this.cameraRef, deltaX, deltaY, this.deltaMovement / 5);
            return true;
        }
        return false;
    }

    public override processMouseWheelEvent(e: MouseEvent): boolean {
        CameraController.changeViewVolume(this.cameraRef, e.getClicks());
        return e.getClicks() !== 0;
    }

    /// BORROW (return): controlled camera, of the program that gave it to the controller
    public override getCamera(): Camera {
        return this.cameraRef;
    }

    /// BORROW: `cameraRef`: camera of the caller, kept by the controller; must outlive it or be replaced before
    public override setCamera(cameraRef: Camera): void {
        this.cameraRef = cameraRef;
    }
}
