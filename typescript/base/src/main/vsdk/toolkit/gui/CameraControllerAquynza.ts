import { Math as JavaMath } from "../../../java/lang/Math.js";
import { Matrix4x4d } from "../common/linealAlgebra/Matrix4x4d.js";
import type { Camera } from "../environment/camera/Camera.js";
import { CameraController } from "./CameraController.js";
import { KeyEvent } from "./KeyEvent.js";
import { MouseEvent } from "./MouseEvent.js";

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
    private camera: Camera;
    private oldMouseX: number;
    private oldMouseY: number;
    private deltaMovement: number;

    public constructor(camera: Camera) {
        super();
        this.camera = camera;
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
            this.camera,
            this.camera.getPosition(),
            this.camera.getFocusedPosition(),
            CameraController.turned(this.camera.getRotation(), yawChange, pitchChange, rollChange),
        );
    }

    public override processKeyPressedEvent(keyEvent: KeyEvent): boolean {
        const angleStep = CameraController.angleStepForFov(this.camera.getFov());
        const camera = this.camera;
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
                CameraController.translate(camera, -delta, 0, 0);
                return true;
            case KeyEvent.KEY_X:
                CameraController.translate(camera, delta, 0, 0);
                return true;
            case KeyEvent.KEY_y:
                CameraController.translate(camera, 0, -delta, 0);
                return true;
            case KeyEvent.KEY_Y:
                CameraController.translate(camera, 0, delta, 0);
                return true;
            case KeyEvent.KEY_z:
                CameraController.translate(camera, 0, 0, -delta);
                return true;
            case KeyEvent.KEY_Z:
                CameraController.translate(camera, 0, 0, delta);
                return true;

            case KeyEvent.KEY_i:
                console.log(String(camera));
                return false;

            default:
                return CameraController.changeViewVolumeWithKey(camera, keyEvent.getKeycode());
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
        let R = this.camera.getRotation();
        const left = CameraController.axis(R, 1);
        const up = CameraController.axis(R, 2);

        R = new Matrix4x4d().axisRotation(0.01 * deltaY, left.x(), left.y(), left.z()).multiply(R);
        R = new Matrix4x4d().axisRotation(-0.01 * deltaX, up.x(), up.y(), up.z()).multiply(R);
        CameraController.setPose(this.camera, this.camera.getPosition(), this.camera.getFocusedPosition(), R);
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
            CameraController.moveWithDrag(this.camera, deltaX, deltaY, this.deltaMovement / 5);
            return true;
        }
        if ((modifiers & MouseEvent.BUTTON3_DOWN_MASK) !== 0) {
            CameraController.advanceWithDrag(this.camera, deltaX, deltaY, this.deltaMovement / 5);
            return true;
        }
        return false;
    }

    public override processMouseWheelEvent(e: MouseEvent): boolean {
        CameraController.changeViewVolume(this.camera, e.getClicks());
        return e.getClicks() !== 0;
    }

    public override getCamera(): Camera {
        return this.camera;
    }

    public override setCamera(camera: Camera): void {
        this.camera = camera;
    }
}
