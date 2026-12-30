import { Math as JavaMath } from "../../../../java/lang/Math.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Camera } from "../../environment/camera/Camera.js";
import { InfinitePlane } from "../../environment/geometry/surface/InfinitePlane.js";
import { CameraController } from "./CameraController.js";
import { KeyEvent } from "../KeyEvent.js";
import type { MouseEvent } from "../MouseEvent.js";
import { CameraRaySampler } from "../../environment/camera/CameraRaySampler.js";

/**
 * Flies the camera over the ground plane z = 0, in the style of Google Earth.
 *
 * Mouse: dragging moves the camera so the point of the ground under the
 * mouse follows it; the wheel raises (forward) or lowers (backward) it.
 *
 * Keys: z and Z lower and raise it, the arrows turn it (yaw and pitch, by an
 * angle that depends on the field of view), S and s roll it 5 degrees, x/X
 * and y/Y move it along the axes by the last height step, N/n and F/f move
 * the near and far planes by 0.5, A/a and p change the view volume as in
 * `CameraController`, and i prints it.
 *
 * A height step is a tenth of the power of ten nearest to the height, and
 * the camera stays between `MINIMUM_HEIGHT` and `MAXIMUM_HEIGHT`; when its
 * height changes, the near and far planes follow the height before it.
 */
export class CameraControllerGoogleEarth extends CameraController {
    /** Lowest height that the camera goes down to */
    public static readonly MINIMUM_HEIGHT = 12;

    /** Height that the camera stays under */
    public static readonly MAXIMUM_HEIGHT = 1.0e24;

    /// BORROW: controlled camera, of the caller; must outlive this controller
    private cameraRef: Camera;
    private jumpStep: number;
    private xOld = 0;
    private yOld = 0;

    /// BORROW: `cameraRef`: kept in attribute `cameraRef`
    public constructor(cameraRef: Camera) {
        super();
        this.cameraRef = cameraRef;
        this.jumpStep = 0.00000000000000001;
    }

    /**
     * @return the distance that the keys x/X and y/Y move the camera: the
     * last height step
     */
    public getJumpStep(): number {
        return this.jumpStep;
    }

    public override processMousePressedEvent(e: MouseEvent): boolean {
        this.xOld = e.getX();
        this.yOld = e.getY();
        this.cameraRef.updateVectors();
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
     * @return the point where the ray of the pixel hits the ground plane, or
     * null if it does not
     */
    private groundPoint(x: number, y: number): Vector3Dd | null {
        const ground = new InfinitePlane(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, 0));
        /// OWN: released at the end of this function
        const hit = ground.doIntersectionFirstHit(new CameraRaySampler(this.cameraRef).generateRay(x, y));
        if (hit === null) {
            return null;
        }
        return hit.getOrigin().add(hit.getDirection().multiply(hit.getT()));
    }

    public override processMouseDraggedEvent(e: MouseEvent): boolean {
        const pointA = this.groundPoint(this.xOld, this.yOld);
        const pointB = this.groundPoint(e.getX(), e.getY());
        if (pointA === null || pointB === null) {
            return false;
        }

        const d = pointB.subtract(pointA);
        const currentPosition = this.cameraRef.getPosition();
        this.cameraRef.setPosition(
            new Vector3Dd(currentPosition.x() - d.x(), currentPosition.y() - d.y(), currentPosition.z()),
        );

        this.xOld = e.getX();
        this.yOld = e.getY();
        return true;
    }

    /**
     * @return a tenth of the power of ten nearest to the height (which must
     * be positive)
     */
    private static heightStep(height: number): number {
        return Math.pow(10, Math.floor(Math.log10(height) + 0.5) - 1);
    }

    /**
     * Moves the camera, and its focused position, up by the given distance
     * (down for a negative one), and sets the near and far planes to 0.1 and
     * 110 times the height before the change.
     */
    private changeHeight(change: number): void {
        const eyePosition = this.cameraRef.getPosition();
        const focusedPosition = this.cameraRef.getFocusedPosition();
        const height = eyePosition.z();

        this.cameraRef.setNearPlaneDistance(height * 0.1);
        this.cameraRef.setFarPlaneDistance(height * 110);
        CameraController.setPose(
            this.cameraRef,
            eyePosition.withZ(height + change),
            focusedPosition.withZ(focusedPosition.z() + change),
            this.cameraRef.getRotation(),
        );
    }

    /**
     * Raises (for a positive direction) or lowers the camera by one height
     * step.
     * @return false, changing nothing, if the camera is not over the ground,
     * or if it would leave the range of heights
     */
    private stepHeight(direction: number): boolean {
        const height = this.cameraRef.getPosition().z();
        if (!(height > 0)) {
            return false;
        }
        this.jumpStep = CameraControllerGoogleEarth.heightStep(height);
        const newHeight = height + direction * this.jumpStep;
        if (
            newHeight < CameraControllerGoogleEarth.MINIMUM_HEIGHT ||
            newHeight >= CameraControllerGoogleEarth.MAXIMUM_HEIGHT
        ) {
            return false;
        }
        this.changeHeight(direction * this.jumpStep);
        return true;
    }

    public override processMouseWheelEvent(e: MouseEvent): boolean {
        if (e.getClicks() > 0) {
            return this.stepHeight(1);
        }
        if (e.getClicks() < 0) {
            return this.stepHeight(-1);
        }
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
        const step = this.jumpStep;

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
                CameraController.translate(cameraRef, -step, 0, 0);
                return true;
            case KeyEvent.KEY_X:
                CameraController.translate(cameraRef, step, 0, 0);
                return true;
            case KeyEvent.KEY_y:
                CameraController.translate(cameraRef, 0, -step, 0);
                return true;
            case KeyEvent.KEY_Y:
                CameraController.translate(cameraRef, 0, step, 0);
                return true;
            case KeyEvent.KEY_z:
                return this.stepHeight(-1);
            case KeyEvent.KEY_Z:
                return this.stepHeight(1);

            case KeyEvent.KEY_N:
                cameraRef.setNearPlaneDistance(cameraRef.getNearPlaneDistance() + 0.5);
                return true;
            case KeyEvent.KEY_n:
                cameraRef.setNearPlaneDistance(cameraRef.getNearPlaneDistance() - 0.5);
                return true;
            case KeyEvent.KEY_F:
                cameraRef.setFarPlaneDistance(cameraRef.getFarPlaneDistance() + 0.5);
                return true;
            case KeyEvent.KEY_f:
                cameraRef.setFarPlaneDistance(cameraRef.getFarPlaneDistance() - 0.5);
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

    /**
     * The keys move the camera by the height step: the delta movement is not
     * used.
     */
    public override setDeltaMovement(_factor: number): void {}

    /**
     * Raises the camera by the given distance, below `MAXIMUM_HEIGHT`, and
     * fits the near and far planes to the height before it.
     */
    public zoomOut(jumpValue: number): void {
        if (this.cameraRef.getPosition().z() + jumpValue < CameraControllerGoogleEarth.MAXIMUM_HEIGHT) {
            this.changeHeight(jumpValue);
        }
    }

    /**
     * Lowers the camera by the given distance, down to `MINIMUM_HEIGHT`, and
     * fits the near and far planes to the height before it.
     */
    public zoomIn(jumpValue: number): void {
        if (this.cameraRef.getPosition().z() - jumpValue >= CameraControllerGoogleEarth.MINIMUM_HEIGHT) {
            this.changeHeight(-jumpValue);
        }
    }
}
