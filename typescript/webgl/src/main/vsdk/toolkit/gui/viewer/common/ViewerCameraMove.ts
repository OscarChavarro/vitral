import { Vector3Dd, type Camera, type CameraControllerOrbiter } from "@vitral/base";

/**
Moves the camera of a viewer to a selection in 250 ms, eased: it keeps its
distance to the point of interest of the orbiter and turns around the target
until it looks at it, from the side a facing direction gives (against that
direction) or, without one, keeping its direction. The camera stays upright,
with the vertical of the model up; looking along it, the camera keeps the
side it had. The orbiter then turns around the target.
*/
export class ViewerCameraMove {
    private static readonly MILLISECONDS = 250;
    private static readonly EPSILON = 1.0e-6;

    private frame: number | null = null;

    public constructor(
        private readonly camera: Camera,
        private readonly orbiter: CameraControllerOrbiter,
        private readonly up: Vector3Dd,
        private readonly repaint: () => void,
    ) {}

    public moveTo(target: Vector3Dd, facing: Vector3Dd | null = null): void {
        this.stop();
        const camera = this.camera;
        const fromFocus = this.orbiter.getPointOfInterest();
        const fromPosition = new Vector3Dd(camera.getPosition());
        const distance = fromPosition.distance(fromFocus);
        if (distance < ViewerCameraMove.EPSILON) {
            return;
        }
        const fromDirection = fromPosition.subtract(fromFocus).multiply(1 / distance);
        const toDirection = facing ?? fromDirection;
        const angle = Math.acos(Math.max(-1, Math.min(1, fromDirection.dotProduct(toDirection))));
        const shift = target.subtract(fromFocus);
        if (shift.length() < ViewerCameraMove.EPSILON && angle < ViewerCameraMove.EPSILON) {
            return;
        }
        const turn = ViewerCameraMove.turnAxis(fromDirection, toDirection);
        const start = performance.now();
        const step = (now: number): void => {
            const s = Math.min(1, (now - start) / ViewerCameraMove.MILLISECONDS);
            const eased = s * (2 - s);
            const focus = fromFocus.add(shift.multiply(eased));
            const direction = fromDirection
                .multiply(Math.cos(eased * angle))
                .add(turn.multiply(Math.sin(eased * angle)));
            camera.setPosition(focus.add(direction.multiply(distance)));
            camera.setFocusedPositionMaintainingOrthogonality(focus);
            camera.setUpMaintainingOrthogonality(this.up);
            this.orbiter.setPointOfInterest(focus);
            this.frame = s < 1 ? requestAnimationFrame(step) : null;
            this.repaint();
        };
        this.frame = requestAnimationFrame(step);
    }

    public stop(): void {
        if (this.frame !== null) {
            cancelAnimationFrame(this.frame);
            this.frame = null;
        }
    }

    /**
    @return the unit vector perpendicular to `from`, in the plane of `from`
    and `to`, toward `to`; any perpendicular one when they are parallel
    */
    private static turnAxis(from: Vector3Dd, to: Vector3Dd): Vector3Dd {
        const toward = to.subtract(from.multiply(from.dotProduct(to)));
        if (toward.length() > ViewerCameraMove.EPSILON) {
            return toward.normalized();
        }
        const axis = Math.abs(from.x()) < 0.9 ? new Vector3Dd(1, 0, 0) : new Vector3Dd(0, 1, 0);
        return from.crossProduct(axis).normalized();
    }
}
