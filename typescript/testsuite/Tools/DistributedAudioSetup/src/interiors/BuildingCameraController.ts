import {
    Camera,
    CameraController,
    CameraControllerOrbiter,
    CameraControllerWalker,
    KeyEvent,
    Matrix4x4d,
    Vector3Dd,
    type MouseEvent,
} from "@vitral/base";
import { BuildingWalker } from "./BuildingWalker";
import type { BuildingScene } from "./BuildingScene";
import type { PlanPoint } from "./InteriorTypes";

/** From above in an oblique direction, as a plan, around a point, or from the eyes of who walks */
export type BuildingCameraMode = "above" | "plan" | "orbit" | "walk";

/**
The camera of the virtual world. From above and as a plan it has no perspective, three steps of zoom and four
directions; to drag moves the floor with the pointer, and the wheel gives any other zoom. The other two modes are the ones
of `CameraControllerOrbiter` and `CameraControllerWalker`.
*/
export class BuildingCameraController extends CameraController {
    /** Half of the height of the view in each step, in meters */
    private static readonly HALF_HEIGHTS: readonly number[] = [14.0, 7.0, 3.5];
    private static readonly SMALLEST_HALF_HEIGHT = 0.5;
    private static readonly LARGEST_HALF_HEIGHT = 80.0;
    private static readonly WHEEL_FACTOR = 1.1;
    private static readonly KEY_MOVE = 0.1;
    private static readonly ORBIT_ZOOM_FACTOR = 1.5;
    private static readonly ELEVATION = (50.0 * Math.PI) / 180.0;
    /** With parallel rays it only has to be over all */
    private static readonly DISTANCE = 100.0;
    private static readonly NEAR_PLANE = 0.05;
    private static readonly FAR_PLANE = 250.0;
    private static readonly FIELD_OF_VIEW = 60.0;
    private static readonly ORBIT_CENTER_HEIGHT = 1.0;
    private static readonly ORBIT_ELEVATION = (35.0 * Math.PI) / 180.0;

    private camera: Camera;
    private readonly orbiter: CameraControllerOrbiter;
    private walker: BuildingWalker | null = null;
    private walkerController: CameraControllerWalker | null = null;
    private mode: BuildingCameraMode = "above";
    private center: PlanPoint = { x: 0.0, y: 0.0 };
    private direction = 0;
    private halfHeight = BuildingCameraController.HALF_HEIGHTS[1];
    private dragged: { x: number; y: number } | null = null;
    private scene: BuildingScene | null = null;

    public constructor(camera: Camera) {
        super();
        this.camera = camera;
        this.orbiter = new CameraControllerOrbiter(camera);
        camera.setNearPlaneDistance(BuildingCameraController.NEAR_PLANE);
        camera.setFarPlaneDistance(BuildingCameraController.FAR_PLANE);
        this.place();
    }

    public getMode(): BuildingCameraMode {
        return this.mode;
    }

    public setMode(newMode: BuildingCameraMode): void {
        if (newMode === this.mode) {
            return;
        }
        if (this.mode === "orbit") {
            const point = this.orbiter.getPointOfInterest();
            this.center = { x: point.x(), y: point.y() };
        } else if (this.walker !== null) {
            this.center = this.walker.getPlace();
        }
        this.mode = newMode;
        this.walker = null;
        this.walkerController = null;
        this.camera.setFov(BuildingCameraController.FIELD_OF_VIEW);
        if (newMode === "walk") {
            this.camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
            this.walker = new BuildingWalker(
                this.findPlaceInside(),
                this.yawOf(this.direction),
                this.scene?.listObstacles() ?? [],
            );
            this.walkerController = new CameraControllerWalker(this.camera, this.walker);
        } else if (newMode === "orbit") {
            this.camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
            this.placeOrbit();
        } else {
            this.place();
        }
    }

    /** Takes the walls of the building, for who walks */
    public setScene(newScene: BuildingScene | null): void {
        this.scene = newScene;
        this.walker?.setObstacles(newScene?.listObstacles() ?? []);
    }

    /** Puts the building in the middle of the view, as near as it fits */
    public fit(): void {
        const bounds = this.scene?.getBounds() ?? null;
        if (bounds === null || this.mode === "walk") {
            return;
        }
        const { lowest, highest } = bounds;
        this.center = { x: (lowest.x + highest.x) / 2.0, y: (lowest.y + highest.y) / 2.0 };
        const size = Math.hypot(highest.x - lowest.x, highest.y - lowest.y) / 2.0;
        const steps = BuildingCameraController.HALF_HEIGHTS;
        this.halfHeight = [...steps].reverse().find((step) => step >= 0.8 * size) ?? 0.8 * size;
        if (this.mode === "orbit") {
            this.placeOrbit();
        } else {
            this.place();
        }
    }

    /** Pixels of a meter are not the same in each zoom: the grid of the gestures follows them */
    public getHalfHeight(): number {
        return this.mode === "orbit" || this.mode === "walk"
            ? BuildingCameraController.HALF_HEIGHTS[1]
            : this.halfHeight;
    }

    /** @param count 1 to see nearer, -1 to see farther */
    public zoom(count: number): void {
        if (this.mode === "walk") {
            return;
        }
        if (this.mode === "orbit") {
            const point = this.orbiter.getPointOfInterest();
            const arm = this.camera.getPosition().subtract(point);
            const factor = Math.pow(BuildingCameraController.ORBIT_ZOOM_FACTOR, -count);
            this.camera.setPosition(point.add(arm.multiply(factor)));
            return;
        }
        const steps = BuildingCameraController.HALF_HEIGHTS;
        const next =
            count > 0
                ? steps.find((step) => step < 0.99 * this.halfHeight)
                : [...steps].reverse().find((step) => step > 1.01 * this.halfHeight);
        this.halfHeight = next ?? this.halfHeight;
        this.place();
    }

    /** Turns the view 90 degrees. @param count 1 for counterclockwise */
    public turn(count: number): void {
        if (this.mode === "walk") {
            return;
        }
        this.direction = (this.direction + count + 4) % 4;
        if (this.mode === "orbit") {
            const point = this.orbiter.getPointOfInterest();
            const arm = this.camera.getPosition().subtract(point);
            const turned = new Matrix4x4d().axisRotation((count * Math.PI) / 2.0, 0.0, 0.0, 1.0).multiply(arm);
            this.camera.setUpDirect(new Vector3Dd(0.0, 0.0, 1.0));
            this.camera.setPosition(point.add(turned));
            this.camera.setFocusedPositionMaintainingOrthogonality(point);
            return;
        }
        this.place();
    }

    /** Whether the view changes by itself, and needs `tick` */
    public isAnimated(): boolean {
        return this.mode === "walk";
    }

    public override tick(time: number): void {
        this.walkerController?.tick(time);
    }

    public override processKeyPressedEvent(event: KeyEvent): boolean {
        if (this.walkerController !== null) {
            return this.walkerController.processKeyPressedEvent(event);
        }
        if (this.mode === "orbit") {
            return this.orbiter.processKeyPressedEvent(event);
        }
        const step = BuildingCameraController.KEY_MOVE * this.camera.getViewportYSize();
        switch (event.getKeycode()) {
            case KeyEvent.KEY_LEFT:
                return this.slide(step, 0.0);
            case KeyEvent.KEY_RIGHT:
                return this.slide(-step, 0.0);
            case KeyEvent.KEY_UP:
                return this.slide(0.0, step);
            case KeyEvent.KEY_DOWN:
                return this.slide(0.0, -step);
            default:
                return false;
        }
    }

    public override processKeyReleasedEvent(event: KeyEvent): boolean {
        return this.walkerController?.processKeyReleasedEvent(event) ?? false;
    }

    public override processMousePressedEvent(event: MouseEvent): boolean {
        this.dragged = { x: event.getX(), y: event.getY() };
        return (this.getPart()?.processMousePressedEvent(event) ?? false) as boolean;
    }

    public override processMouseReleasedEvent(event: MouseEvent): boolean {
        this.dragged = null;
        return this.getPart()?.processMouseReleasedEvent(event) ?? false;
    }

    public override processMouseClickedEvent(event: MouseEvent): boolean {
        return this.getPart()?.processMouseClickedEvent(event) ?? false;
    }

    public override processMouseMovedEvent(event: MouseEvent): boolean {
        return this.getPart()?.processMouseMovedEvent(event) ?? false;
    }

    public override processMouseDraggedEvent(event: MouseEvent): boolean {
        const part = this.getPart();
        if (part !== null) {
            return part.processMouseDraggedEvent(event);
        }
        const before = this.dragged ?? { x: event.getX(), y: event.getY() };
        this.dragged = { x: event.getX(), y: event.getY() };
        // The events are in pixels of the page, and the camera in the ones of the canvas
        const ratio = globalThis.devicePixelRatio ?? 1.0;
        return this.slide((event.getX() - before.x) * ratio, (event.getY() - before.y) * ratio);
    }

    public override processMouseWheelEvent(event: MouseEvent): boolean {
        const part = this.getPart();
        if (part !== null) {
            return part.processMouseWheelEvent(event);
        }
        const factor = Math.pow(BuildingCameraController.WHEEL_FACTOR, event.getClicks());
        this.halfHeight = Math.max(
            BuildingCameraController.SMALLEST_HALF_HEIGHT,
            Math.min(BuildingCameraController.LARGEST_HALF_HEIGHT, this.halfHeight * factor),
        );
        this.place();
        return true;
    }

    public override getCamera(): Camera {
        return this.camera;
    }

    public override setCamera(newCamera: Camera): void {
        this.camera = newCamera;
        this.orbiter.setCamera(newCamera);
        this.walkerController?.setCamera(newCamera);
    }

    public override setDeltaMovement(factor: number): void {
        this.orbiter.setDeltaMovement(factor);
    }

    /** The controller of the modes that have one of Vitral */
    private getPart(): CameraController | null {
        return this.mode === "orbit" ? this.orbiter : this.walkerController;
    }

    private yawOf(direction: number): number {
        return ((this.mode === "plan" ? 90.0 : 45.0) * Math.PI) / 180.0 + (direction * Math.PI) / 2.0;
    }

    /** What is in the middle of the view of before stays there, with the same size */
    private placeOrbit(): void {
        const { ORBIT_ELEVATION, ORBIT_CENTER_HEIGHT, FIELD_OF_VIEW } = BuildingCameraController;
        const yaw = this.yawOf(this.direction);
        const distance = this.halfHeight / Math.tan((FIELD_OF_VIEW * Math.PI) / 360.0);
        const back = -distance * Math.cos(ORBIT_ELEVATION);
        const point = new Vector3Dd(this.center.x, this.center.y, ORBIT_CENTER_HEIGHT);
        const arm = new Vector3Dd(back * Math.cos(yaw), back * Math.sin(yaw), distance * Math.sin(ORBIT_ELEVATION));
        this.camera.setPosition(point.add(arm));
        this.camera.setUpDirect(new Vector3Dd(0.0, 0.0, 1.0));
        this.camera.setFocusedPositionMaintainingOrthogonality(point);
        this.orbiter.setPointOfInterest(point);
    }

    private place(): void {
        const { ELEVATION, DISTANCE } = BuildingCameraController;
        const yaw = this.yawOf(this.direction);
        const elevation = this.mode === "plan" ? Math.PI / 2.0 : ELEVATION;
        const ahead = new Vector3Dd(Math.cos(yaw), Math.sin(yaw), 0.0);
        const upwards = new Vector3Dd(0.0, 0.0, 1.0);
        const front = ahead.multiply(Math.cos(elevation)).add(upwards.multiply(-Math.sin(elevation)));
        const top = ahead.multiply(Math.sin(elevation)).add(upwards.multiply(Math.cos(elevation)));
        const left = top.crossProduct(front);
        let rotation = new Matrix4x4d();
        [front, left, top].forEach((axis, column) => {
            rotation = rotation.withVal(0, column, axis.x()).withVal(1, column, axis.y()).withVal(2, column, axis.z());
        });
        const center = new Vector3Dd(this.center.x, this.center.y, 0.0);
        this.camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        this.camera.setRotation(rotation);
        this.camera.setPosition(center.subtract(front.multiply(DISTANCE)));
        this.camera.setOrthogonalZoom(1.0 / this.halfHeight);
    }

    /** Moves the floor with the pointer, which goes some pixels */
    private slide(pixelsX: number, pixelsY: number): boolean {
        const scale = (2.0 * this.halfHeight) / this.camera.getViewportYSize();
        const yaw = this.yawOf(this.direction);
        const elevation = this.mode === "plan" ? Math.PI / 2.0 : BuildingCameraController.ELEVATION;
        const ahead = (pixelsY * scale) / Math.sin(elevation);
        const side = -pixelsX * scale;
        this.center = {
            x: this.center.x + ahead * Math.cos(yaw) + side * Math.sin(yaw),
            y: this.center.y + ahead * Math.sin(yaw) - side * Math.cos(yaw),
        };
        this.place();
        return true;
    }

    /** The center of the view when it is in a room; otherwise, the middle of the first room */
    private findPlaceInside(): PlanPoint {
        const rooms = this.scene?.getInterior().elements.filter((element) => element.type === "room") ?? [];
        if (rooms.length === 0 || this.scene === null || this.scene.hasFloorAt(this.center)) {
            return this.center;
        }
        const floor = this.scene.listPolygons(rooms[0].id, "floor")[0];
        if (floor === undefined) {
            return this.center;
        }
        const sum = floor.points.reduce((total, point) => total.add(point), new Vector3Dd());
        return { x: sum.x() / floor.points.length, y: sum.y() / floor.points.length };
    }
}
