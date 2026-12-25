import { Math as JavaMath } from "../../../java/lang/Math.js";
import { Matrix4x4d } from "../common/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../common/linealAlgebra/Vector3Dd.js";
import type { Camera } from "../environment/camera/Camera.js";
import { CameraController } from "./CameraController.js";
import { KeyEvent } from "./KeyEvent.js";
import { MouseEvent } from "./MouseEvent.js";

/**
 * Orbits the camera around a point of interest.
 *
 * Keys: the arrows orbit it (by an angle that depends on the field of view),
 * S and s roll it 5 degrees, x/X, y/Y and z/Z move it by the delta movement
 * along the axes (and the point of interest to its focused position), the
 * view volume keys of `CameraController` (A/a, N/n, F/f and p) change its
 * view volume, and i prints it.
 *
 * Mouse: dragging with button 1 orbits it, with button 2 moves it sideways
 * and up or down (and the point of interest to its focused position), and
 * with button 3 advances and rolls it; the wheel widens or narrows its view
 * volume.
 */
export class CameraControllerOrbiter extends CameraController {
    private camera: Camera;
    private oldMouseX: number;
    private oldMouseY: number;
    private deltaMovement: number;
    private pointOfInterest: Vector3Dd;

    public constructor(camera: Camera) {
        super();
        this.camera = camera;
        this.oldMouseX = 0;
        this.oldMouseY = 0;
        this.deltaMovement = 0.25;
        this.pointOfInterest = new Vector3Dd(0, 0, 0);
    }

    public getDeltaMovement(): number {
        return this.deltaMovement;
    }

    public override setDeltaMovement(val: number): void {
        this.deltaMovement = val;
    }

    public getPointOfInterest(): Vector3Dd {
        return new Vector3Dd(this.pointOfInterest);
    }

    /**
     * @param pointOfInterest the point to orbit around; null means the origin
     */
    public setPointOfInterest(pointOfInterest: Vector3Dd | null): void {
        if (pointOfInterest === null) {
            this.pointOfInterest = new Vector3Dd(0, 0, 0);
            return;
        }
        this.pointOfInterest = Vector3Dd.copyOf(pointOfInterest);
    }

    /**
     * Turns the camera position around the point of interest: by the pitch
     * change around its left axis, then by the yaw change around its up axis,
     * and makes it look at the point.
     * @return false, changing nothing, when the camera is at the point of
     * interest or would look along its up axis
     */
    private orbitAroundPointOfInterest(yawDelta: number, pitchDelta: number): boolean {
        const eyePosition = this.camera.getPosition();
        let offset = eyePosition.subtract(this.pointOfInterest);

        if (offset.length() < 1e-9) {
            return false;
        }

        const R = this.camera.getRotation();
        const axisLeft = CameraController.axis(R, 1).normalized();
        const axisUp = CameraController.axis(R, 2).normalized();

        if (Math.abs(pitchDelta) > 0) {
            offset = new Matrix4x4d()
                .axisRotation(pitchDelta, axisLeft.x(), axisLeft.y(), axisLeft.z())
                .multiply(offset);
        }
        if (Math.abs(yawDelta) > 0) {
            offset = new Matrix4x4d().axisRotation(yawDelta, axisUp.x(), axisUp.y(), axisUp.z()).multiply(offset);
        }

        const newEyePosition = this.pointOfInterest.add(offset);
        const newFrontDirection = this.pointOfInterest.subtract(newEyePosition).normalized();
        if (Math.abs(newFrontDirection.dotProduct(this.camera.getUp())) > 0.99999) {
            return false;
        }

        this.camera.setPosition(newEyePosition);
        this.camera.setFocusedPositionMaintainingOrthogonality(this.pointOfInterest);
        return true;
    }

    /**
     * Moves the camera by the given distances along the axes, and the point
     * of interest to its new focused position.
     */
    private translateWithPointOfInterest(dx: number, dy: number, dz: number): void {
        this.pointOfInterest = CameraController.translate(this.camera, dx, dy, dz);
    }

    /**
     * Rolls the camera, in place, by the given angle (radians).
     */
    private roll(rollChange: number): void {
        CameraController.setPose(
            this.camera,
            this.camera.getPosition(),
            this.camera.getFocusedPosition(),
            CameraController.turned(this.camera.getRotation(), 0, 0, rollChange),
        );
    }

    public override processKeyPressedEvent(keyEvent: KeyEvent): boolean {
        const angleStep = CameraController.angleStepForFov(this.camera.getFov());
        const delta = this.deltaMovement;

        switch (keyEvent.getKeycode()) {
            case KeyEvent.KEY_UP:
                return this.orbitAroundPointOfInterest(0, -angleStep);
            case KeyEvent.KEY_DOWN:
                return this.orbitAroundPointOfInterest(0, angleStep);
            case KeyEvent.KEY_LEFT:
                return this.orbitAroundPointOfInterest(angleStep, 0);
            case KeyEvent.KEY_RIGHT:
                return this.orbitAroundPointOfInterest(-angleStep, 0);
            case KeyEvent.KEY_S:
                this.roll(-JavaMath.toRadians(5));
                return true;
            case KeyEvent.KEY_s:
                this.roll(JavaMath.toRadians(5));
                return true;

            case KeyEvent.KEY_x:
                this.translateWithPointOfInterest(-delta, 0, 0);
                return true;
            case KeyEvent.KEY_X:
                this.translateWithPointOfInterest(delta, 0, 0);
                return true;
            case KeyEvent.KEY_y:
                this.translateWithPointOfInterest(0, -delta, 0);
                return true;
            case KeyEvent.KEY_Y:
                this.translateWithPointOfInterest(0, delta, 0);
                return true;
            case KeyEvent.KEY_z:
                this.translateWithPointOfInterest(0, 0, -delta);
                return true;
            case KeyEvent.KEY_Z:
                this.translateWithPointOfInterest(0, 0, delta);
                return true;

            case KeyEvent.KEY_i:
                console.log(String(this.camera));
                return false;

            default:
                return CameraController.changeViewVolumeWithKey(this.camera, keyEvent.getKeycode());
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

    public override processMouseDraggedEvent(e: MouseEvent): boolean {
        const deltaX = CameraController.clampDragDelta(e.getX() - this.oldMouseX);
        const deltaY = CameraController.clampDragDelta(e.getY() - this.oldMouseY);
        const modifiers = e.getModifiers();

        this.oldMouseX = e.getX();
        this.oldMouseY = e.getY();

        if ((modifiers & MouseEvent.BUTTON1_DOWN_MASK) !== 0) {
            return this.orbitAroundPointOfInterest(-0.01 * deltaX, 0.01 * deltaY);
        }
        if ((modifiers & MouseEvent.BUTTON2_DOWN_MASK) !== 0) {
            this.pointOfInterest = CameraController.moveWithDrag(this.camera, deltaX, deltaY, this.deltaMovement / 5);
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
