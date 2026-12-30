import { Math as JavaMath } from "../../../../java/lang/Math.js";
import { Date as JavaDate } from "../../../../java/util/Date.js";
import { VSDK } from "../../common/VSDK.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "../../environment/camera/Camera.js";
import { InfinitePlane } from "../../environment/geometry/surface/InfinitePlane.js";
import { Gizmo } from "./Gizmo.js";

/**
Java's `InfinitePlaneGizmo.PlaneSnapshot` is a record whose compact constructor
validates the three components and then replaces each with a defensive copy —
the plane and the point cloned, the normal normalized. Those copies happen in
the constructor below for the same reason: the snapshot is posted from one
place and read from another, and neither may see the other's later edits.
*/
export class PlaneSnapshot {
    private readonly plane: InfinitePlane;
    private readonly point: Vector3Dd;
    private readonly normal: Vector3Dd;

    public constructor(plane: InfinitePlane | null, point: Vector3Dd | null, normal: Vector3Dd | null) {
        if (plane === null) {
            throw new Error("plane cannot be null");
        }
        if (point === null) {
            throw new Error("point cannot be null");
        }
        if (normal === null || normal.length() < VSDK.EPSILON) {
            throw new Error("normal cannot be null or zero");
        }
        this.plane = new InfinitePlane(plane);
        this.point = new Vector3Dd(point);
        this.normal = normal.normalized();
    }

    public getPlane(): InfinitePlane {
        return this.plane;
    }

    public getPoint(): Vector3Dd {
        return this.point;
    }

    public getNormal(): Vector3Dd {
        return this.normal;
    }
}

/**
Port of `vsdk.toolkit.gui.gizmo.InfinitePlaneGizmo`.

A gizmo that carries a cutting plane posted by a tangible-interface marker: the
plane itself, the point the marker sits at, and the normal it points along.
Like {@link RayGizmo}, it hides itself once no data has arrived for
{@link DEFAULT_DISABLE_TIME} seconds, which is what `update` checks.

Java holds the pending snapshot in an `AtomicReference` because its producer
and its consumer are two OS threads. A browser page runs both on one event
loop, where a plain field already has the get-and-set semantics the contract
asks for: nothing can interleave between the read and the write in
{@link acquireSnapshot}. The contract itself — latest update wins, consumed
exactly once, the current plane untouched for the rest of the frame — is
unchanged. This is the same reading recorded for `RayGizmo`.
*/
export class InfinitePlaneGizmo extends Gizmo {
    public static readonly DEFAULT_DISABLE_TIME = 2.0;
    public static readonly DEFAULT_FRAME_COLOR = new ColorRgb(1, 1, 1);
    /// Fraction of the visible area of the viewport the frame of the plane
    /// should cover
    private static readonly VIEWPORT_AREA_FRACTION = 0.125;
    /// Lower bound for the cosine of the angle between the normal of the
    /// plane and the front vector of the camera, so the frame does not grow
    /// without bound when the plane is seen edge-on
    private static readonly MIN_PROJECTED_COSINE = 0.1;

    /// OWN: part of this object until `InfinitePlaneGizmo.setPlane`
    private pendingSnapshot: PlaneSnapshot | null = null;

    private currentPlane: InfinitePlane;
    private currentPoint: Vector3Dd;
    private currentNormal: Vector3Dd;

    private lastDataTime: JavaDate;
    private previousDataTime: JavaDate;
    private visible: boolean;
    private disableAfterElapsedSeconds: number;
    private frameColor: ColorRgb;

    public constructor() {
        super();
        this.currentPoint = new Vector3Dd(0, 0, 0);
        this.currentNormal = new Vector3Dd(0, 0, 1);
        this.currentPlane = new InfinitePlane(this.currentNormal, this.currentPoint);

        this.lastDataTime = new JavaDate();
        this.previousDataTime = new JavaDate();
        this.visible = true;
        this.disableAfterElapsedSeconds = InfinitePlaneGizmo.DEFAULT_DISABLE_TIME;
        this.frameColor = InfinitePlaneGizmo.DEFAULT_FRAME_COLOR;
    }

    /**
    Java overloads `setPlane` on three arguments and on two, the two-argument
    one building the plane from the point and the normal. TypeScript spells
    that as one optional first argument.
    */
    public setPlane(plane: InfinitePlane | null, point: Vector3Dd | null, normal: Vector3Dd | null): void;
    public setPlane(point: Vector3Dd | null, normal: Vector3Dd | null): void;
    public setPlane(a: InfinitePlane | Vector3Dd | null, b: Vector3Dd | null, c?: Vector3Dd | null): void {
        if (c === undefined) {
            const point: Vector3Dd | null = a as Vector3Dd | null;
            const normal: Vector3Dd | null = b;
            if (point === null || normal === null || normal.length() < VSDK.EPSILON) {
                return;
            }
            this.setPlane(new InfinitePlane(normal, point), point, normal);
            return;
        }

        /// BORROW: parameter `a`; valid in this function
        const planeRef: InfinitePlane | null = a as InfinitePlane | null;
        if (planeRef === null || b === null || c === null || c.length() < VSDK.EPSILON) {
            return;
        }

        this.pendingSnapshot = new PlaneSnapshot(planeRef, b, c);
        this.visible = true;
        this.recordDataArrival();
    }

    /// OWN (return): the last snapshot not taken yet, or null when there is no new one; the caller owns it
    public acquireSnapshot(): PlaneSnapshot | null {
        /// OWN: taken from `pendingSnapshot`; returned to the caller
        const snap: PlaneSnapshot | null = this.pendingSnapshot;
        this.pendingSnapshot = null;
        if (snap === null) {
            return null;
        }

        this.currentPlane = new InfinitePlane(snap.getPlane());
        this.currentPoint = new Vector3Dd(snap.getPoint());
        this.currentNormal = snap.getNormal().normalized();
        return snap;
    }

    public update(): void {
        if (this.inactivityThresholdExceeded()) {
            this.visible = false;
        }
        this.previousDataTime = this.lastDataTime;
    }

    public getPlane(): InfinitePlane {
        return this.currentPlane;
    }

    public getPoint(): Vector3Dd {
        return this.currentPoint;
    }

    public getNormal(): Vector3Dd {
        return this.currentNormal;
    }

    public isVisible(): boolean {
        return this.visible;
    }

    public setVisible(visible: boolean): void {
        this.visible = visible;
    }

    public getDisableAfterElapsedSeconds(): number {
        return this.disableAfterElapsedSeconds;
    }

    public setDisableAfterElapsedSeconds(disableAfterElapsedSeconds: number): void {
        this.disableAfterElapsedSeconds = disableAfterElapsedSeconds;
    }

    public getLastDataTime(): JavaDate {
        return this.lastDataTime;
    }

    public getPreviousDataTime(): JavaDate {
        return this.previousDataTime;
    }

    public getFrameColor(): ColorRgb {
        return this.frameColor;
    }

    public setFrameColor(frameColor: ColorRgb | null): void {
        if (frameColor !== null) {
            this.frameColor = frameColor;
        }
    }

    /**
    Builds the square frame that represents the plane of this gizmo, as seen
    from a camera: a square centered at the point of the plane, contained in
    it, oriented so one of its sides is as parallel as possible to the screen,
    and sized so it covers a fixed fraction of the area of the viewport (the
    more the plane is seen edge-on, the larger it is, up to a limit).

    @param cameraRef camera that views the gizmo; its vectors are updated
    @return the 4 corners of the frame, in the order they are drawn as a
    closed contour, or null if the plane is degenerate
    */
    /// BORROW: `cameraRef`: valid during the call
    public buildFrameCorners(cameraRef: Camera | null): Vector3Dd[] | null {
        if (cameraRef === null || this.currentNormal.length() < VSDK.EPSILON) {
            return null;
        }

        cameraRef.updateVectors();

        const p = this.currentPoint;
        const n = this.currentNormal.normalized();
        const u = InfinitePlaneGizmo.buildTangent(n, cameraRef);
        const v = n.crossProduct(u).normalized();
        const halfSide = InfinitePlaneGizmo.calculateHalfSide(cameraRef, p, n);

        return [
            p.add(u.multiply(-halfSide)).add(v.multiply(-halfSide)),
            p.add(u.multiply(halfSide)).add(v.multiply(-halfSide)),
            p.add(u.multiply(halfSide)).add(v.multiply(halfSide)),
            p.add(u.multiply(-halfSide)).add(v.multiply(halfSide)),
        ];
    }

    /**
    @param normal normal of the plane, normalized
    @param cameraRef camera that views the gizmo
    @return a unit vector contained in the plane, as aligned with the screen
    as the orientation of the plane allows
    */
    /// BORROW: `cameraRef`: valid during the call
    private static buildTangent(normal: Vector3Dd, cameraRef: Camera): Vector3Dd {
        let tangent = normal.crossProduct(cameraRef.getFront());

        if (tangent.length() < VSDK.EPSILON) {
            tangent = normal.crossProduct(cameraRef.getUp());
        }
        if (tangent.length() < VSDK.EPSILON) {
            tangent = normal.crossProduct(cameraRef.getLeft());
        }
        if (tangent.length() < VSDK.EPSILON) {
            tangent = new Vector3Dd(1, 0, 0);
        }
        return tangent.normalized();
    }

    /**
    @param cameraRef camera that views the gizmo, with its vectors updated
    @param center center of the frame
    @param normal normal of the plane, normalized
    @return half of the length of the side of the frame
    */
    /// BORROW: `cameraRef`: valid during the call
    private static calculateHalfSide(cameraRef: Camera, center: Vector3Dd, normal: Vector3Dd): number {
        const aspect = Math.max(1.0e-6, cameraRef.getViewportXSize() / cameraRef.getViewportYSize());
        let visibleHeight: number;

        if (cameraRef.getProjectionMode() === Camera.PROJECTION_MODE_ORTHOGONAL) {
            visibleHeight = 2.0 / Math.max(cameraRef.getOrthogonalZoom(), 1.0e-6);
        } else {
            let depth = center.subtract(cameraRef.getPosition()).dotProduct(cameraRef.getFront());

            depth = Math.max(cameraRef.getNearPlaneDistance(), Math.abs(depth));
            visibleHeight = 2.0 * depth * Math.tan(JavaMath.toRadians(cameraRef.getFov()) / 2.0);
        }
        const visibleWidth = visibleHeight * aspect;

        let projectedCosine = Math.abs(normal.dotProduct(cameraRef.getFront().normalized()));

        projectedCosine = Math.max(InfinitePlaneGizmo.MIN_PROJECTED_COSINE, projectedCosine);

        const side = Math.sqrt(
            (visibleWidth * visibleHeight * InfinitePlaneGizmo.VIEWPORT_AREA_FRACTION) / projectedCosine,
        );

        return side * 0.5;
    }

    private recordDataArrival(): void {
        this.previousDataTime = this.lastDataTime;
        this.lastDataTime = new JavaDate();
    }

    private inactivityThresholdExceeded(): boolean {
        const elapsed: number = (new JavaDate().getTime() - this.lastDataTime.getTime()) / 1000.0;
        return this.disableAfterElapsedSeconds > 0.0 && elapsed > this.disableAfterElapsedSeconds;
    }
}
