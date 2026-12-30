import { SurfaceDetail } from "./SurfaceDetail.js";
import { FundamentalEntity } from "../../../common/FundamentalEntity.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Ray } from "./Ray.js";
import { RaytraceStatistics } from "../../../mathCore/statistics/RaytraceStatistics.js";
import type { GeometryRayHit } from "../Geometry.js";
/**
RayHit describes the result of a ray/geometry intersection. It is a geometric
record: of the material it only knows an opaque index, that each integrator
resolves in its own table.
*/
export class RayHit extends FundamentalEntity implements GeometryRayHit {
    public static readonly DETAIL_NONE = SurfaceDetail.NONE;
    public static readonly DETAIL_POINT = SurfaceDetail.POINT;
    public static readonly DETAIL_NORMAL = SurfaceDetail.NORMAL;
    public static readonly DETAIL_UV = SurfaceDetail.UV;
    public static readonly DETAIL_TANGENT = SurfaceDetail.TANGENT;
    public static readonly DETAIL_ALL = SurfaceDetail.ALL;
    private static readonly ZERO_VECTOR: Vector3Dd = new Vector3Dd();

    private point!: Vector3Dd; // Intersection point coordinates
    private normal!: Vector3Dd; // Surface normal at intersection point
    private tangent!: Vector3Dd; // Surface tangent at intersection point
    // Note that surface binormal at intersection point must be calculated
    // by the application as the cross product (n x t).
    private u!: number; // Texture coordinate of intersection point
    private v!: number;
    // The intersection point in the coordinates of the geometry of the hit
    // body, before its placement, where solid textures are evaluated. Bodies
    // fill it together with `point`.
    private objectPoint!: Vector3Dd;
    // This can be null for miss results.
    private ray!: Ray | null; // Intersected ray with valid t at hit point
    private requiredDetailMask: number;
    private availableDetailMask!: number;
    private detailAvailabilityKnown!: boolean;
    private storeRay: boolean;
    private hitDistance!: number;
    private hitDistanceKnown!: boolean;
    // Identity of the hit primitive, -1 when unknown or not applicable: the
    // mesh of a TriangleMeshGroup and the triangle of that mesh (or of a
    // TriangleMesh). It belongs to the query, not to the geometry, so
    // threads sharing one geometry do not overwrite each other's result.
    private meshIndex!: number;
    private triangleIndex!: number;
    // Index of the hit primitive in the prepared scene, -1 when unknown
    private instanceIndex!: number;
    // Opaque material of the hit, -1 when unknown. Each level gives it in its
    // own numbering: a mesh, the index in its materials; a body, the index of
    // `SimpleBody.getAppearance`; a prepared scene, the one of its table.
    private materialIndex!: number;

    public constructor();
    public constructor(requiredDetailMask: number);
    public constructor(requiredDetailMask: number, storeRay: boolean);
    public constructor(other: RayHit);
    public constructor(a: number | RayHit = RayHit.DETAIL_ALL, storeRay: boolean = true) {
        super();
        /// BORROW: parameter `a`; valid in this function
        const otherRef: RayHit | null = a instanceof RayHit ? a : null;
        // RayHit(RayHit other): this(other.requiredDetailMask), then clone(other)
        this.requiredDetailMask = otherRef !== null ? otherRef.requiredDetailMask : (a as number);
        this.storeRay = otherRef !== null ? true : storeRay;
        this.clear();
        RaytraceStatistics.recordRayHitInstance();
        if (otherRef !== null) {
            this.clone(otherRef);
        }
    }

    public clear(): void {
        this.point = RayHit.ZERO_VECTOR;
        this.normal = RayHit.ZERO_VECTOR;
        this.tangent = RayHit.ZERO_VECTOR;
        this.u = 0;
        this.v = 0;
        this.objectPoint = RayHit.ZERO_VECTOR;
        this.ray = null;
        this.availableDetailMask = RayHit.DETAIL_NONE;
        this.detailAvailabilityKnown = false;
        this.hitDistance = 0;
        this.hitDistanceKnown = false;
        this.meshIndex = -1;
        this.triangleIndex = -1;
        this.instanceIndex = -1;
        this.materialIndex = -1;
    }

    public reset(newRequiredDetailMask: number): void {
        this.requiredDetailMask = newRequiredDetailMask;
        this.clear();
    }

    public resetForDistanceOnly(): void {
        this.requiredDetailMask = RayHit.DETAIL_NONE;
        this.ray = null;
        this.availableDetailMask = RayHit.DETAIL_NONE;
        this.detailAvailabilityKnown = false;
        this.hitDistance = 0;
        this.hitDistanceKnown = false;
        this.meshIndex = -1;
        this.triangleIndex = -1;
        this.instanceIndex = -1;
        this.materialIndex = -1;
    }

    /**
    `clone(other)` is Java's `clone(RayHit)`. `clone()` is the one RayHit
    inherits from `Entity`.
    */
    public override clone(): unknown;
    public override clone(other: RayHit): void;
    public override clone(other?: RayHit): unknown {
        if (other === undefined) {
            return super.clone();
        }
        RaytraceStatistics.recordHitInfoClone();
        this.requiredDetailMask = other.requiredDetailMask;
        this.storeRay = other.storeRay;
        this.availableDetailMask = other.availableDetailMask;
        this.detailAvailabilityKnown = other.detailAvailabilityKnown;
        this.hitDistance = other.hitDistance;
        this.hitDistanceKnown = other.hitDistanceKnown;
        this.meshIndex = other.meshIndex;
        this.triangleIndex = other.triangleIndex;
        this.instanceIndex = other.instanceIndex;
        this.materialIndex = other.materialIndex;
        this.point = other.point;
        this.normal = other.normal;
        this.tangent = other.tangent;
        this.u = other.u;
        this.v = other.v;
        this.objectPoint = other.objectPoint;
        this.ray = other.ray;
        return undefined;
    }

    // Legacy producers may leave availability unknown; requested is not available.
    public isDetailAvailabilityKnown(): boolean {
        return this.detailAvailabilityKnown;
    }
    public getAvailableDetailMask(): number {
        return this.availableDetailMask;
    }
    public beginDetailEvaluation(): void {
        this.availableDetailMask = RayHit.DETAIL_NONE;
        this.detailAvailabilityKnown = true;
    }
    public markDetailAvailable(mask: number): void {
        this.availableDetailMask |= mask & RayHit.DETAIL_ALL;
    }
    public getRequiredDetailMask() {
        return this.requiredDetailMask;
    }
    public setRequiredDetailMask(value: number) {
        this.requiredDetailMask = value;
    }
    public shouldStoreRay() {
        return this.storeRay;
    }
    public setStoreRay(value: boolean) {
        this.storeRay = value;
    }
    public needsPoint() {
        return (this.requiredDetailMask & RayHit.DETAIL_POINT) !== 0;
    }
    public needsNormal() {
        return (this.requiredDetailMask & RayHit.DETAIL_NORMAL) !== 0;
    }
    public needsTextureCoordinates() {
        return (this.requiredDetailMask & RayHit.DETAIL_UV) !== 0;
    }
    public needsTangent() {
        return (this.requiredDetailMask & RayHit.DETAIL_TANGENT) !== 0;
    }
    public needsAnySurfaceData() {
        return this.requiredDetailMask !== RayHit.DETAIL_NONE;
    }
    /// BORROW (return): attribute `ray`
    public getRay() {
        return this.ray;
    }
    public setRay(value: Ray | null) {
        this.ray = value;
        if (value !== null) {
            this.hitDistance = value.getT();
            this.hitDistanceKnown = true;
        }
    }
    public hasHitDistance() {
        return this.hitDistanceKnown;
    }
    public getHitDistance() {
        if (this.hitDistanceKnown) {
            return this.hitDistance;
        }
        if (this.ray !== null) {
            return this.ray.getT();
        }
        return 0;
    }
    public setHitDistance(value: number) {
        this.hitDistance = value;
        this.hitDistanceKnown = true;
    }

    public getMeshIndex(): number {
        return this.meshIndex;
    }

    public setMeshIndex(meshIndex: number): void {
        this.meshIndex = meshIndex;
    }

    public getTriangleIndex(): number {
        return this.triangleIndex;
    }

    public setTriangleIndex(triangleIndex: number): void {
        this.triangleIndex = triangleIndex;
    }

    public getInstanceIndex(): number {
        return this.instanceIndex;
    }

    public setInstanceIndex(value: number): void {
        this.instanceIndex = value;
    }

    public getMaterialIndex(): number {
        return this.materialIndex;
    }

    public setMaterialIndex(value: number): void {
        this.materialIndex = value;
    }

    /**
    @return true if the ray arrives on the side the normal points to; it needs
    the ray and the normal
    */
    public isFrontFacing(): boolean {
        return this.ray !== null && this.ray.getDirection().dotProduct(this.normal) < 0;
    }

    public getPoint(): Vector3Dd {
        return this.point;
    }

    public setPoint(value: Vector3Dd): void {
        this.point = value;
    }

    public getNormal(): Vector3Dd {
        return this.normal;
    }

    public setNormal(value: Vector3Dd): void {
        this.normal = value;
    }

    public getTangent(): Vector3Dd {
        return this.tangent;
    }

    public setTangent(value: Vector3Dd): void {
        this.tangent = value;
    }

    public getU(): number {
        return this.u;
    }

    public setU(value: number): void {
        this.u = value;
    }

    public getV(): number {
        return this.v;
    }

    public setV(value: number): void {
        this.v = value;
    }

    public getObjectPoint(): Vector3Dd {
        return this.objectPoint;
    }

    public setObjectPoint(value: Vector3Dd): void {
        this.objectPoint = value;
    }
}
