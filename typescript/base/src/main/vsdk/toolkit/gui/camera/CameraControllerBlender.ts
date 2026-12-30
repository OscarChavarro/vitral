import { Math as JavaMath } from "../../../../java/lang/Math.js";
import { Matrix4x4d } from "../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Camera } from "../../environment/camera/Camera.js";
import { CameraController } from "./CameraController.js";
import { KeyEvent } from "../KeyEvent.js";
import type { MouseEvent } from "../MouseEvent.js";

/**
 * Moves the camera with the numeric keypad, in the style of Blender.
 *
 * Keys: 4 and 6 turn the camera, and its position, 5 degrees around the z
 * axis, 2 and 8 around its left axis; with Ctrl they move it instead along
 * its left axis (4 and 6) or its up axis (2 and 8). + and - move it along its
 * front axis, 1 resets its rotation and 5 switches between the perspective
 * and the orthogonal projections. The moves are of `STEP` units (the delta
 * movement is not used), and after a key the orthogonal zoom follows the
 * distance from the camera to the origin. The mouse does not change it.
 */
export class CameraControllerBlender extends CameraController {
    /** Distance that the keys move the camera */
    private static readonly STEP = 100.0;

    /// BORROW: controlled camera, of the caller; must outlive this controller
    private cameraRef: Camera;

    /// BORROW: `cameraRef`: kept in attribute `cameraRef`
    public constructor(cameraRef: Camera) {
        super();
        this.cameraRef = cameraRef;
    }

    /**
     * Turns the camera, and its position around the origin, by the angle
     * (radians) around the axis.
     */
    private turnAroundOrigin(angle: number, rotationAxis: Vector3Dd): void {
        const turn = new Matrix4x4d().axisRotation(angle, rotationAxis);
        CameraController.setPose(
            this.cameraRef,
            turn.multiply(this.cameraRef.getPosition()),
            this.cameraRef.getFocusedPosition(),
            turn.multiply(this.cameraRef.getRotation()),
        );
    }

    /**
     * Moves the camera, and its focused position, by the given vector.
     */
    private move(translation: Vector3Dd): void {
        CameraController.setPose(
            this.cameraRef,
            this.cameraRef.getPosition().add(translation),
            this.cameraRef.getFocusedPosition().add(translation),
            this.cameraRef.getRotation(),
        );
    }

    /**
     * Turns the camera by the angle around the axis, or with Ctrl moves it by
     * `STEP` along the direction.
     */
    private turnOrMove(control: boolean, angle: number, rotationAxis: Vector3Dd, direction: Vector3Dd): void {
        if (control) {
            this.move(direction.multiply(CameraControllerBlender.STEP));
        } else {
            this.turnAroundOrigin(angle, rotationAxis);
        }
    }

    public override processKeyPressedEvent(keyEvent: KeyEvent): boolean {
        const R = this.cameraRef.getRotation();
        const front = CameraController.axis(R, 0);
        const left = CameraController.axis(R, 1);
        const up = CameraController.axis(R, 2);
        const zAxis = new Vector3Dd(0, 0, 1);
        const angle = JavaMath.toRadians(5);
        const control = (keyEvent.getModifierMask() & KeyEvent.MASK_CTRL) !== 0;

        switch (keyEvent.getKeycode()) {
            case KeyEvent.KEY_NUM5:
                this.cameraRef.setProjectionMode(
                    CameraController.otherProjectionMode(this.cameraRef.getProjectionMode()),
                );
                break;
            case KeyEvent.KEY_NUM4:
                this.turnOrMove(control, -angle, zAxis, left);
                break;
            case KeyEvent.KEY_NUM6:
                this.turnOrMove(control, angle, zAxis, left.multiply(-1));
                break;
            case KeyEvent.KEY_NUM2:
                this.turnOrMove(control, -angle, left, up.multiply(-1));
                break;
            case KeyEvent.KEY_NUM8:
                this.turnOrMove(control, angle, left, up);
                break;
            case KeyEvent.KEY_NUM1:
                CameraController.setPose(
                    this.cameraRef,
                    this.cameraRef.getPosition(),
                    this.cameraRef.getFocusedPosition(),
                    new Matrix4x4d(),
                );
                break;
            case KeyEvent.KEY_NUMPLUS:
                this.move(front.multiply(CameraControllerBlender.STEP));
                break;
            case KeyEvent.KEY_NUMMINUS:
                this.move(front.multiply(-CameraControllerBlender.STEP));
                break;
            default:
                return false;
        }

        // Heuristic to simulate Blender's orthogonal behavior
        const distance = this.cameraRef.getPosition().length();
        if (distance < 0.1) {
            this.cameraRef.setOrthogonalZoom(10);
        } else {
            this.cameraRef.setOrthogonalZoom(1 / distance);
        }
        return true;
    }

    public override processKeyReleasedEvent(_keyEvent: KeyEvent): boolean {
        return false;
    }

    public override processMousePressedEvent(_e: MouseEvent): boolean {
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

    public override processMouseDraggedEvent(_e: MouseEvent): boolean {
        return false;
    }

    public override processMouseWheelEvent(_e: MouseEvent): boolean {
        return false;
    }

    /// BORROW (return): controlled camera, of the program that gave it to the controller
    public override getCamera(): Camera {
        return this.cameraRef;
    }

    /// BORROW: `cameraRef`: camera of the caller, kept by the controller; must outlive it or be replaced before
    public override setCamera(cameraRef: Camera): void {
        this.cameraRef = cameraRef;
    }

    /**
     * The keys move the camera by `STEP`: the delta movement is not used.
     */
    public override setDeltaMovement(_factor: number): void {}
}
