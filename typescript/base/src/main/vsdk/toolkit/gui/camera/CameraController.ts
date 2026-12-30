import { Math as JavaMath } from "../../../../java/lang/Math.js";
import { Matrix4x4d } from "../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "../../environment/camera/Camera.js";
import { Controller } from "../Controller.js";
import { KeyEvent } from "../KeyEvent.js";
import type { MouseEvent } from "../MouseEvent.js";

/**
 * A `CameraController` changes a `Camera` from the keyboard and the mouse.
 * Besides the interface of the controllers, this class gives them the
 * operations they share: the steps of the view volume (field of view,
 * orthogonal zoom, near and far planes) and the moves of the camera.
 *
 * The rotation matrix of a camera has its front, left and up axes as
 * columns 0, 1 and 2.
 */
export abstract class CameraController extends Controller {
    /** Tolerance of the comparisons with the limits of the view volume */
    protected static readonly EPSILON = 0.0001;

    /** Largest change of a mouse coordinate that a drag event applies */
    protected static readonly MAXIMUM_DRAG_DELTA = 5;

    public abstract processKeyPressedEvent(keyEvent: KeyEvent): boolean;

    public abstract processKeyReleasedEvent(keyEvent: KeyEvent): boolean;

    public abstract processMousePressedEvent(e: MouseEvent): boolean;

    public abstract processMouseReleasedEvent(e: MouseEvent): boolean;

    public abstract processMouseClickedEvent(e: MouseEvent): boolean;

    public abstract processMouseMovedEvent(e: MouseEvent): boolean;

    public abstract processMouseDraggedEvent(e: MouseEvent): boolean;

    public abstract processMouseWheelEvent(e: MouseEvent): boolean;

    /// BORROW (return): controlled camera, of the program that gave it to the controller
    public abstract getCamera(): Camera;
    /// BORROW: `cameraRef`: camera of the caller, kept by the controller; must outlive it or be replaced before
    public abstract setCamera(cameraRef: Camera): void;
    public abstract setDeltaMovement(factor: number): void;

    public tick(_inCurrentTime: number): void {}

    /**
     * @return the angle, in radians, that an arrow key turns the camera: the
     * narrower the field of view (in degrees), the smaller the angle
     */
    protected static angleStepForFov(fov: number): number {
        if (fov > 90) return JavaMath.toRadians(10);
        if (fov > 45) return JavaMath.toRadians(5);
        if (fov > 15) return JavaMath.toRadians(2.5);
        if (fov > 5) return JavaMath.toRadians(1);
        return JavaMath.toRadians(0.1);
    }

    /**
     * @return the distance one step farther: the step is a tenth of the order
     * of magnitude of the distance, it doubles from one million on, and the
     * result stops at ten million
     */
    protected static augmentLogarithmic(val: number): number {
        const epsilon = CameraController.EPSILON;
        if (val < 0.001) return val + 0.0001;
        if (val < 0.01) return val + 0.001;
        if (val < 0.1 - epsilon) return val + 0.01;
        if (val < 1 - epsilon) return val + 0.1;
        if (val < 10 - epsilon) return val + 1;
        if (val < 100 - epsilon) return val + 10;
        if (val < 1000 - epsilon) return val + 100;
        if (val < 10000 - epsilon) return val + 1000;
        if (val < 100000 - epsilon) return val + 10000;
        if (val < 1000000 - epsilon) return val + 100000;
        if (val < 10000000 - epsilon) return val * 2;
        return 10000000;
    }

    /**
     * @return the distance one step closer, undoing `augmentLogarithmic`: it
     * halves over ten million, and the result stops at 0.0001
     */
    protected static diminishLogarithmic(val: number): number {
        const epsilon = CameraController.EPSILON;
        if (val > 10000000 + epsilon) return val / 2;
        if (val > 1000000 + epsilon) return val - 1000000;
        if (val > 100000 + epsilon) return val - 100000;
        if (val > 10000 + epsilon) return val - 10000;
        if (val > 1000 + epsilon) return val - 1000;
        if (val > 100 + epsilon) return val - 100;
        if (val > 10 + epsilon) return val - 10;
        if (val > 1 + epsilon) return val - 1;
        if (val > 0.1 + epsilon) return val - 0.1;
        if (val > 0.01 + epsilon) return val - 0.01;
        if (val > 0.001 + epsilon) return val - 0.001;
        if (val > 0.0001 + epsilon) return val - 0.0001;
        return 0.0001;
    }

    /**
     * @return the field of view, in degrees, widened by the given number of
     * steps: steps of 0.1 degrees under 0.1, of 1 degree under 1 and of 5
     * degrees under 175 (a wider field of view stays)
     */
    protected static widenFov(fov: number, steps: number): number {
        const epsilon = CameraController.EPSILON;
        if (fov < 0.1 - epsilon) return fov + 0.1 * steps;
        if (fov < 1 - epsilon) return fov + steps;
        if (fov < 175 - epsilon) return fov + 5 * steps;
        return fov;
    }

    /**
     * @return the field of view, in degrees, narrowed by the given number of
     * steps: steps of 5 degrees over 5, of 1 degree over 1 and of 0.1 degrees
     * over 0.1 (a narrower field of view stays)
     */
    protected static narrowFov(fov: number, steps: number): number {
        const epsilon = CameraController.EPSILON;
        if (fov > 5 + epsilon) return fov - 5 * steps;
        if (fov > 1 + epsilon) return fov - steps;
        if (fov > 0.1 + epsilon) return fov - 0.1 * steps;
        return fov;
    }

    /**
     * Widens (for positive clicks) or narrows (for negative clicks) the view
     * volume of the camera: a perspective camera changes its field of view,
     * an orthogonal one divides (or multiplies) its zoom by twice the clicks.
     */
    /// BORROW: `cameraRef`: valid during the call
    protected static changeViewVolume(cameraRef: Camera, clicks: number): void {
        const orthogonal = cameraRef.getProjectionMode() === Camera.PROJECTION_MODE_ORTHOGONAL;
        if (clicks > 0) {
            if (orthogonal) {
                cameraRef.setOrthogonalZoom(cameraRef.getOrthogonalZoom() / (2 * clicks));
            } else {
                cameraRef.setFov(CameraController.widenFov(cameraRef.getFov(), clicks));
            }
        } else if (clicks < 0) {
            if (orthogonal) {
                cameraRef.setOrthogonalZoom(cameraRef.getOrthogonalZoom() * (-2 * clicks));
            } else {
                cameraRef.setFov(CameraController.narrowFov(cameraRef.getFov(), -clicks));
            }
        }
    }

    /**
     * Changes the view volume of the camera with the keys A and a (as one
     * click of the wheel forward and backward), N and n (the near plane one
     * step farther and closer), F and f (the same for the far plane) and p
     * (switches between the perspective and the orthogonal projections).
     * @return true for those keys; false, changing nothing, for the others
     */
    /// BORROW: `cameraRef`: valid during the call
    protected static changeViewVolumeWithKey(cameraRef: Camera, keycode: number): boolean {
        switch (keycode) {
            case KeyEvent.KEY_A:
                CameraController.changeViewVolume(cameraRef, 1);
                return true;
            case KeyEvent.KEY_a:
                CameraController.changeViewVolume(cameraRef, -1);
                return true;
            case KeyEvent.KEY_N:
                cameraRef.setNearPlaneDistance(CameraController.augmentLogarithmic(cameraRef.getNearPlaneDistance()));
                return true;
            case KeyEvent.KEY_n:
                cameraRef.setNearPlaneDistance(CameraController.diminishLogarithmic(cameraRef.getNearPlaneDistance()));
                return true;
            case KeyEvent.KEY_F:
                cameraRef.setFarPlaneDistance(CameraController.augmentLogarithmic(cameraRef.getFarPlaneDistance()));
                return true;
            case KeyEvent.KEY_f:
                cameraRef.setFarPlaneDistance(CameraController.diminishLogarithmic(cameraRef.getFarPlaneDistance()));
                return true;
            case KeyEvent.KEY_p:
                cameraRef.setProjectionMode(CameraController.otherProjectionMode(cameraRef.getProjectionMode()));
                return true;
            default:
                return false;
        }
    }

    /**
     * @return orthogonal for a perspective projection, perspective otherwise
     */
    protected static otherProjectionMode(projectionMode: number): number {
        if (projectionMode === Camera.PROJECTION_MODE_PERSPECTIVE) {
            return Camera.PROJECTION_MODE_ORTHOGONAL;
        }
        return Camera.PROJECTION_MODE_PERSPECTIVE;
    }

    /**
     * @return the rotation with its Euler angles changed by the given angles
     * (radians); the pitch stays between -90 and 90 degrees
     */
    protected static turned(R: Matrix4x4d, yawChange: number, pitchChange: number, rollChange: number): Matrix4x4d {
        const yaw = R.obtainEulerYawAngle() + yawChange;
        let pitch = R.obtainEulerPitchAngle() + pitchChange;
        const roll = R.obtainEulerRollAngle() + rollChange;

        if (pitch < JavaMath.toRadians(-90)) {
            pitch = JavaMath.toRadians(-90);
        }
        if (pitch > JavaMath.toRadians(90)) {
            pitch = JavaMath.toRadians(90);
        }
        return R.eulerAnglesRotation(yaw, pitch, roll);
    }

    /**
     * @return the axis of the rotation in the given column: 0 for front, 1
     * for left and 2 for up
     */
    protected static axis(R: Matrix4x4d, column: number): Vector3Dd {
        return new Vector3Dd(R.get(0, column), R.get(1, column), R.get(2, column));
    }

    /**
     * Places the camera at the eye position, at the distance of the focused
     * position, and with the rotation (which gives its direction).
     */
    /// BORROW: `cameraRef`: valid during the call
    protected static setPose(
        cameraRef: Camera,
        eyePosition: Vector3Dd,
        focusedPosition: Vector3Dd,
        R: Matrix4x4d,
    ): void {
        cameraRef.setPosition(eyePosition);
        cameraRef.setFocusedPositionMaintainingOrthogonality(focusedPosition);
        cameraRef.setRotation(R);
    }

    /**
     * Moves the camera, and its focused position, by the given distances
     * along the axes.
     * @return the new focused position
     */
    /// BORROW: `cameraRef`: valid during the call
    protected static translate(cameraRef: Camera, dx: number, dy: number, dz: number): Vector3Dd {
        let eyePosition = cameraRef.getPosition();
        let focusedPosition = cameraRef.getFocusedPosition();
        eyePosition = new Vector3Dd(eyePosition.x() + dx, eyePosition.y() + dy, eyePosition.z() + dz);
        focusedPosition = new Vector3Dd(focusedPosition.x() + dx, focusedPosition.y() + dy, focusedPosition.z() + dz);
        CameraController.setPose(cameraRef, eyePosition, focusedPosition, cameraRef.getRotation());
        return focusedPosition;
    }

    /**
     * @return the change of a mouse coordinate, limited to
     * `MAXIMUM_DRAG_DELTA` in each direction
     */
    protected static clampDragDelta(delta: number): number {
        const maximum = CameraController.MAXIMUM_DRAG_DELTA;
        if (delta > maximum) return maximum;
        if (delta < -maximum) return -maximum;
        return delta;
    }

    /**
     * Moves the camera, and its focused position, against its left axis by
     * `step` times the horizontal change of the mouse, and against its up
     * axis by `step` times the vertical one.
     * @return the new focused position
     */
    /// BORROW: `cameraRef`: valid during the call
    protected static moveWithDrag(cameraRef: Camera, deltaX: number, deltaY: number, step: number): Vector3Dd {
        const R = cameraRef.getRotation();
        const left = CameraController.axis(R, 1);
        const up = CameraController.axis(R, 2);
        const eyePosition = cameraRef
            .getPosition()
            .subtract(left.multiply(step * deltaX))
            .subtract(up.multiply(step * deltaY));
        const focusedPosition = cameraRef
            .getFocusedPosition()
            .subtract(left.multiply(step * deltaX))
            .subtract(up.multiply(step * deltaY));
        CameraController.setPose(cameraRef, eyePosition, focusedPosition, R);
        return focusedPosition;
    }

    /**
     * Moves the camera back along its front axis by `step` times the vertical
     * change of the mouse (forward when the mouse goes up), and rolls it
     * around that axis by 0.01 radians per unit of the horizontal change.
     */
    /// BORROW: `cameraRef`: valid during the call
    protected static advanceWithDrag(cameraRef: Camera, deltaX: number, deltaY: number, step: number): void {
        const R = cameraRef.getRotation();
        const front = CameraController.axis(R, 0);
        const eyePosition = cameraRef.getPosition().subtract(front.multiply(step * deltaY));
        const roll = new Matrix4x4d().axisRotation(0.01 * deltaX, front.x(), front.y(), front.z());
        CameraController.setPose(cameraRef, eyePosition, cameraRef.getFocusedPosition(), roll.multiply(R));
    }
}
