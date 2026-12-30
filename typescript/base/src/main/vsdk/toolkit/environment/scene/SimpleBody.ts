import { NormalMapTexture } from "../../media/image/NormalMapTexture.js";
import { Double } from "../../../../java/lang/Double.js";
import { IllegalStateException } from "../../../../java/lang/IllegalStateException.js";
import { Math as JavaMath } from "../../../../java/lang/Math.js";
import { VSDK } from "../../common/VSDK.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { Matrix4x4d } from "../../mathCore/linealAlgebra/Matrix4x4d.js";
import type { Quaterniond } from "../../mathCore/linealAlgebra/Quaterniond.js";
import { Ray } from "../geometry/element/Ray.js";
import type { Image } from "../../media/image/Image.js";
import type { RGBImageUncompressed } from "../../media/image/RGBImageUncompressed.js";
import type { NormalMap } from "../../media/image/NormalMap.js";
import { SimpleMaterial } from "../material/SimpleMaterial.js";
import { RayCrossingQuery } from "../geometry/element/RayCrossingQuery.js";
import type { RayQueryWorkspace } from "../geometry/RayQueryWorkspace.js";
import { RayHit } from "../geometry/element/RayHit.js";
import { SurfaceRayIntersection } from "../geometry/geometricProcessing/SurfaceRayIntersection.js";
import { Sphere } from "../geometry/volume/Sphere.js";
import { AffinePlacement } from "./AffinePlacement.js";
import { AffinePlacementStatus } from "./AffinePlacementStatus.js";
import { SceneSolid } from "./SceneSolid.js";
import { SurfaceAppearance } from "./SurfaceAppearance.js";

enum QueryPlacementStatus {
    Valid,
    Invalid,
    Indeterminate,
}

/**
The VITRAL scene body: a `SceneSolid` whose placement is edited either as
position, rotation and scale or as an arbitrary affine map, with VITRAL
appearance (material, texture, normal map) and first hit fast paths for
identity and translation-only placements.
*/
export class SimpleBody extends SceneSolid {
    private affinePlacement: AffinePlacement;
    private explicitAffinePlacement: boolean;
    private position: Vector3Dd;
    private scale: Vector3Dd;
    private rotation: Matrix4x4d;
    private rotationInverse: Matrix4x4d;
    private rotationQuaternion: Quaterniond;
    private rotationInverseQuaternion: Quaterniond;
    private inverseScale: Vector3Dd;
    private hasInvertibleScale: boolean;
    private hasIdentityRotation: boolean;
    private hasUnitScale: boolean;
    private hasZeroTranslation: boolean;
    private hasTranslationOnlyTransform: boolean;
    private hasIdentityTransform: boolean;

    /// BORROW: material in use, or null. This body holds the one given to `setMaterial`, until it is replaced or released with this object; the one given to `setMaterialReference` is of the caller
    private materialRef: SimpleMaterial | null;
    /// BORROW: texture in use, or null. This body holds the one given to `setTexture`, until it is replaced or released with this object; the one given to `setTextureReference` is of the caller
    private textureRef: Image | null;
    /// BORROW: normal map in use, or null. This body holds the one given to `setNormalMap`, until it is replaced or released with this object; the one given to `setNormalMapReference` is of the caller
    private normalMapRef: NormalMap | null;
    /// OWN: part of this object until `SimpleBody.setNormalMap` or `SimpleBody.setNormalMapReference`
    private normalMapRgb: RGBImageUncompressed | null;

    public constructor() {
        super();
        this.affinePlacement = new AffinePlacement();
        this.explicitAffinePlacement = false;
        this.position = new Vector3Dd(0, 0, 0);
        this.scale = new Vector3Dd(1, 1, 1);
        this.rotation = new Matrix4x4d();
        this.rotationInverse = new Matrix4x4d();
        this.rotationQuaternion = this.rotation.exportToQuaternion();
        this.rotationInverseQuaternion = this.rotationInverse.exportToQuaternion();
        this.inverseScale = new Vector3Dd(1, 1, 1);
        this.hasInvertibleScale = true;
        this.hasIdentityRotation = true;
        this.hasUnitScale = true;
        this.hasZeroTranslation = true;
        this.hasTranslationOnlyTransform = true;
        this.hasIdentityTransform = true;
        // The TypeScript port keeps its historical default material; C++ starts with none.
        this.materialRef = new SimpleMaterial();
        this.textureRef = null;
        this.normalMapRef = null;
        this.normalMapRgb = null;
    }

    public supportsDecomposedPlacement(): boolean {
        return !this.explicitAffinePlacement;
    }

    /// Only plain SimpleBody instances; subclasses opt in themselves
    protected override denotesPlacedGeometry(): boolean {
        return this.constructor === SimpleBody;
    }

    private static isIdentityRotation(matrix: Matrix4x4d): boolean {
        return (
            Math.abs(matrix.get(0, 0) - 1.0) <= VSDK.EPSILON &&
            Math.abs(matrix.get(0, 1)) <= VSDK.EPSILON &&
            Math.abs(matrix.get(0, 2)) <= VSDK.EPSILON &&
            Math.abs(matrix.get(1, 0)) <= VSDK.EPSILON &&
            Math.abs(matrix.get(1, 1) - 1.0) <= VSDK.EPSILON &&
            Math.abs(matrix.get(1, 2)) <= VSDK.EPSILON &&
            Math.abs(matrix.get(2, 0)) <= VSDK.EPSILON &&
            Math.abs(matrix.get(2, 1)) <= VSDK.EPSILON &&
            Math.abs(matrix.get(2, 2) - 1.0) <= VSDK.EPSILON
        );
    }

    private updateTransformFlags(): void {
        this.hasIdentityRotation = SimpleBody.isIdentityRotation(this.rotation);
        this.hasUnitScale =
            Math.abs(this.scale.x() - 1.0) <= VSDK.EPSILON &&
            Math.abs(this.scale.y() - 1.0) <= VSDK.EPSILON &&
            Math.abs(this.scale.z() - 1.0) <= VSDK.EPSILON;
        this.hasZeroTranslation =
            Math.abs(this.position.x()) <= VSDK.EPSILON &&
            Math.abs(this.position.y()) <= VSDK.EPSILON &&
            Math.abs(this.position.z()) <= VSDK.EPSILON;
        this.hasTranslationOnlyTransform = this.hasIdentityRotation && this.hasUnitScale;
        this.hasIdentityTransform = this.hasTranslationOnlyTransform && this.hasZeroTranslation;
    }

    private updateDecomposedPlacement(): void {
        const forward = new Matrix4x4d()
            .translation(this.position)
            .multiply(this.rotation.multiply(new Matrix4x4d().scale(this.scale)));
        const inverse = new Matrix4x4d()
            .scale(this.inverseScale)
            .multiply(this.rotationInverse)
            .multiply(new Matrix4x4d().translation(this.position.multiply(-1)));
        this.affinePlacement.assign(forward, inverse);
    }

    public getRotation(): Matrix4x4d {
        if (this.explicitAffinePlacement)
            throw new IllegalStateException("Rotation is not defined for an arbitrary affine placement");
        return this.rotation;
    }

    public setRotation(r: Matrix4x4d): void {
        if (this.explicitAffinePlacement)
            throw new IllegalStateException("Cannot decompose an arbitrary affine placement");
        const sanitized = r.withoutTranslation();
        this.rotationQuaternion = sanitized.exportToQuaternion().normalized();
        this.rotation = sanitized;
        this.rotationInverseQuaternion = this.rotationQuaternion.conjugated();
        this.rotationInverse = new Matrix4x4d().importFromQuaternion(this.rotationInverseQuaternion);
        this.updateTransformFlags();
        this.updateDecomposedPlacement();
        this.markModified();
    }

    public getRotationInverse(): Matrix4x4d {
        if (this.explicitAffinePlacement)
            throw new IllegalStateException("Rotation is not defined for an arbitrary affine placement");
        return this.rotationInverse;
    }

    public setRotationInverse(ri: Matrix4x4d): void {
        if (this.explicitAffinePlacement)
            throw new IllegalStateException("Cannot decompose an arbitrary affine placement");
        const sanitized = ri.withoutTranslation();
        this.rotationInverseQuaternion = sanitized.exportToQuaternion().normalized();
        this.rotationInverse = sanitized;
        this.rotationQuaternion = this.rotationInverseQuaternion.conjugated();
        this.rotation = new Matrix4x4d().importFromQuaternion(this.rotationQuaternion);
        this.updateTransformFlags();
        this.updateDecomposedPlacement();
        this.markModified();
    }

    /// BORROW (return): attribute `materialRef`
    public getMaterial(): SimpleMaterial | null {
        return this.materialRef;
    }

    /// BORROW (return): attribute `materialRef`
    public override getSurfaceMaterial(): SimpleMaterial | null {
        return this.materialRef;
    }

    /**
    The appearances of the surfaces of this body, numbered from 0: the
    material index of its hits (`RayHit.getMaterialIndex`) is one of these
    numbers. A plain body has one; a body made of parts, its own (0) and
    those of its parts.
    */
    public getNumberOfAppearances(): number {
        return 1;
    }

    public getAppearance(_index: number): SurfaceAppearance {
        return new SurfaceAppearance(this.materialRef, this.textureRef, this.normalMapRef);
    }

    /**
    Sets the material, taking its ownership (it is held until this body ends or
    it is replaced).
    @param m new material, or null
    */
    /// OWN: `m`: ownership passes to this body; held until it is replaced or released with it
    public setMaterial(m: SimpleMaterial | null): void {
        this.materialRef = m;
        this.markModified();
    }

    /**
    Sets a material shared with other owners: this body does not own it.
    @param mRef shared material, or null
    */
    /// BORROW: `mRef`: material of another owner; must outlive this body or be replaced before
    public setMaterialReference(mRef: SimpleMaterial | null): void {
        this.materialRef = mRef;
        this.markModified();
    }

    /// BORROW (return): attribute `textureRef`
    public getTexture(): Image | null {
        return this.textureRef;
    }

    /**
    Sets the texture, taking its ownership (it is held until this body ends or
    it is replaced).
    @param inTexture new texture, or null
    */
    /// OWN: `inTexture`: ownership passes to this body; held until it is replaced or released with it
    public setTexture(inTexture: Image | null): void {
        this.textureRef = inTexture;
        this.markModified();
    }

    /**
    Sets a texture shared with other owners, such as a scene resource
    (`SimpleScene.addImage`): this body does not own it.
    @param inTextureRef shared texture, or null
    */
    /// BORROW: `inTextureRef`: image of another owner, as `SimpleScene.addImage`; must outlive this body
    public setTextureReference(inTextureRef: Image | null): void {
        this.textureRef = inTextureRef;
        this.markModified();
    }

    /// BORROW (return): attribute `normalMapRef`
    public getNormalMap(): NormalMap | null {
        return this.normalMapRef;
    }

    /// BORROW (return): attribute `normalMapRgb`
    public getNormalMapRgb(): RGBImageUncompressed | null {
        return this.normalMapRgb;
    }

    /**
    Sets the normal map, taking its ownership.
    @param inNormalMap new normal map, or null
    */
    /// OWN: `inNormalMap`: ownership passes to this body; held until it is replaced or released with it
    public setNormalMap(inNormalMap: NormalMap | null): void {
        this.normalMapRef = inNormalMap;
        this.normalMapRgb = inNormalMap ? new NormalMapTexture(inNormalMap) : null;
        this.markModified();
    }

    /**
    Sets a normal map shared with other owners, such as a scene resource
    (`SimpleScene.addNormalMap`): this body does not own it. The body
    keeps its own RGB encoding of the map.
    @param inNormalMapRef shared normal map, or null
    */
    /// BORROW: `inNormalMapRef`: normal map of another owner, as `SimpleScene.addNormalMap`; must outlive this body
    public setNormalMapReference(inNormalMapRef: NormalMap | null): void {
        this.normalMapRef = inNormalMapRef;
        this.normalMapRgb = inNormalMapRef ? new NormalMapTexture(inNormalMapRef) : null;
        this.markModified();
    }

    public getPosition(): Vector3Dd {
        return this.explicitAffinePlacement ? this.affinePlacement.getForward().extractTranslation() : this.position;
    }

    public setPosition(p: Vector3Dd): void {
        if (this.explicitAffinePlacement) {
            const forward = this.affinePlacement.getForward().withTranslation(p);
            const inverseTranslation = this.affinePlacement.getInverse().withoutTranslation().multiply(p).multiply(-1);
            const inverse = this.affinePlacement.getInverse().withTranslation(inverseTranslation);
            const candidate = new AffinePlacement();
            if (candidate.assign(forward, inverse) !== AffinePlacementStatus.Valid)
                throw new IllegalStateException("Invalid affine translation");
            this.affinePlacement = candidate;
            this.markModified();
            return;
        }
        this.position = p;
        this.updateTransformFlags();
        this.updateDecomposedPlacement();
        this.markModified();
    }

    public getScale(): Vector3Dd {
        if (this.explicitAffinePlacement)
            throw new IllegalStateException("Scale is not defined for an arbitrary affine placement");
        return this.scale;
    }

    public getTransformationMatrix(): Matrix4x4d {
        return this.affinePlacement.getForward();
    }

    public override getAffinePlacement(): Matrix4x4d {
        return this.affinePlacement.getForward();
    }

    public override setAffinePlacement(forward: Matrix4x4d, inverse: Matrix4x4d): AffinePlacementStatus {
        const candidate = new AffinePlacement();
        const status = candidate.assign(forward, inverse);
        if (status !== AffinePlacementStatus.Valid) return status;
        this.affinePlacement = candidate;
        this.explicitAffinePlacement = true;
        this.markModified();
        return status;
    }

    // Reset to identity and re-enable decomposed editing.
    public override resetAffinePlacement(): void {
        this.explicitAffinePlacement = false;
        this.position = new Vector3Dd();
        this.scale = new Vector3Dd(1, 1, 1);
        this.inverseScale = new Vector3Dd(1, 1, 1);
        this.rotation = Matrix4x4d.identityMatrix();
        this.rotationInverse = this.rotation;
        this.rotationQuaternion = this.rotation.exportToQuaternion();
        this.rotationInverseQuaternion = this.rotationQuaternion;
        this.hasInvertibleScale = true;
        this.updateTransformFlags();
        this.updateDecomposedPlacement();
        this.markModified();
    }

    public setScale(s: Vector3Dd): void {
        if (this.explicitAffinePlacement)
            throw new IllegalStateException("Cannot decompose an arbitrary affine placement");
        this.scale = s;
        this.hasInvertibleScale =
            Math.abs(this.scale.x()) > VSDK.EPSILON &&
            Math.abs(this.scale.y()) > VSDK.EPSILON &&
            Math.abs(this.scale.z()) > VSDK.EPSILON;

        if (this.hasInvertibleScale) {
            this.inverseScale = new Vector3Dd(1.0 / this.scale.x(), 1.0 / this.scale.y(), 1.0 / this.scale.z());
        } else {
            this.inverseScale = new Vector3Dd();
        }
        this.updateTransformFlags();
        this.updateDecomposedPlacement();
        this.markModified();
    }

    /**
    Java-only helper (kept from the previous Java port, used by the hidden
    line renderer): object-space normal to unit world-space normal.
    */
    public transformNormalToWorld(normal: Vector3Dd): Vector3Dd {
        if (this.explicitAffinePlacement) {
            const inverse: Matrix4x4d = this.affinePlacement.getInverse();
            return SimpleBody.normalizeIfPossible(
                new Vector3Dd(
                    inverse.get(0, 0) * normal.x() + inverse.get(1, 0) * normal.y() + inverse.get(2, 0) * normal.z(),
                    inverse.get(0, 1) * normal.x() + inverse.get(1, 1) * normal.y() + inverse.get(2, 1) * normal.z(),
                    inverse.get(0, 2) * normal.x() + inverse.get(1, 2) * normal.y() + inverse.get(2, 2) * normal.z(),
                ),
            );
        }
        const scaledNormal: Vector3Dd = SimpleBody.scaleComponents(normal, this.inverseScale);
        return SimpleBody.normalizeIfPossible(this.rotationQuaternion.rotate(scaledNormal));
    }

    /**
    Java-only helper (kept from the previous Java port): object-space point
    to world space.
    */
    public transformPointToWorld(point: Vector3Dd): Vector3Dd {
        if (this.explicitAffinePlacement) return this.affinePlacement.getForward().multiply(point);
        const scaledPoint: Vector3Dd = SimpleBody.scaleComponents(point, this.scale);
        return this.rotationQuaternion.rotate(scaledPoint).add(this.position);
    }

    /// OWN (return): new object; the caller owns it
    public doIntersectionFirstHit(inRay: Ray): Ray | null;
    /** Java overloads `doIntersectionFirstHit(Ray, RayHit)` and the same with
    the scratch of the calling thread (see `Geometry.doIntersectionFirstHit`)
    @param workspaceRef scratch of the calling thread, or null (or omitted) */
    /// BORROW: `outHitRef`: valid during the call
    /// BORROW: `workspaceRef`: workspace of the calling thread, may be null; valid during this call
    public doIntersectionFirstHit(
        inOutRay: Ray,
        outHitRef: RayHit | null,
        workspaceRef?: RayQueryWorkspace | null,
    ): boolean;
    public doIntersectionFirstHit(
        inOutRay: Ray,
        outHitArgument?: RayHit | null,
        workspaceArgument?: RayQueryWorkspace | null,
    ): boolean | Ray | null {
        if (arguments.length === 1) {
            /// OWN: released at the end of this function
            const firstHit = new RayHit();
            if (!this.doIntersectionFirstHit(inOutRay, firstHit) || firstHit.getRay() === null) {
                return null;
            }
            return new Ray(firstHit.getRay()!);
        }
        /// BORROW: parameter `outHitArgument`; valid in this function
        const outHitRef: RayHit | null = outHitArgument ?? null;
        /// BORROW: parameter `workspaceArgument`; valid in this function
        const workspaceRef: RayQueryWorkspace | null = workspaceArgument ?? null;
        if (this.geometry === null || (!this.explicitAffinePlacement && !this.hasInvertibleScale)) {
            return false;
        }
        if (this.explicitAffinePlacement)
            return this.doIntersectionWithAffinePlacement(inOutRay, outHitRef, workspaceRef);

        const requestedDetailMask = outHitRef !== null ? outHitRef.getRequiredDetailMask() : RayHit.DETAIL_NONE;

        if (
            this.hasTranslationOnlyTransform &&
            requestedDetailMask === RayHit.DETAIL_NONE &&
            this.hasSphereGeometry()
        ) {
            return this.doIntersectionWithTranslationOnlySphereFastPath(inOutRay, outHitRef);
        }

        if (this.hasIdentityTransform) {
            if (
                !SurfaceRayIntersection.doIntersectionFirstHit(
                    this.geometry,
                    this.hasBoundsTestedGeometry(),
                    inOutRay,
                    outHitRef as RayHit,
                    workspaceRef,
                )
            ) {
                return false;
            }
            if (requestedDetailMask !== RayHit.DETAIL_NONE) {
                outHitRef!.setObjectPoint(outHitRef!.getPoint());
                outHitRef!.setMaterialIndex(0);
            }
            return true;
        }

        if (this.hasTranslationOnlyTransform) {
            return this.doIntersectionWithTranslationOnly(inOutRay, outHitRef, requestedDetailMask, workspaceRef);
        }

        const translatedOrigin = inOutRay.getOrigin().subtract(this.position);
        const rotatedOrigin = this.rotationInverseQuaternion.rotate(translatedOrigin);
        const localOrigin = new Vector3Dd(
            rotatedOrigin.x() * this.inverseScale.x(),
            rotatedOrigin.y() * this.inverseScale.y(),
            rotatedOrigin.z() * this.inverseScale.z(),
        );

        const rotatedDirection = this.rotationInverseQuaternion.rotate(inOutRay.getDirection());
        let localDirection = new Vector3Dd(
            rotatedDirection.x() * this.inverseScale.x(),
            rotatedDirection.y() * this.inverseScale.y(),
            rotatedDirection.z() * this.inverseScale.z(),
        );
        const localDirectionLength = localDirection.length();
        if (localDirectionLength <= VSDK.EPSILON) {
            return false;
        }
        localDirection = localDirection.multiply(1.0 / localDirectionLength);

        let localRayT = inOutRay.getT();
        if (localRayT >= Double.MAX_VALUE / localDirectionLength) {
            localRayT = Double.MAX_VALUE;
        } else {
            localRayT *= localDirectionLength;
        }

        const localRay = new Ray(localOrigin, localDirection, localRayT);
        const requestedStoreRay = outHitRef !== null ? outHitRef.shouldStoreRay() : false;

        if (outHitRef !== null) {
            outHitRef.setStoreRay(false);
            outHitRef.resetForDistanceOnly();
            if (
                !SurfaceRayIntersection.doIntersectionFirstHit(
                    this.geometry,
                    this.hasBoundsTestedGeometry(),
                    localRay,
                    outHitRef,
                    workspaceRef,
                )
            ) {
                outHitRef.setStoreRay(requestedStoreRay);
                outHitRef.setRequiredDetailMask(requestedDetailMask);
                return false;
            }
        } else {
            const localHitStorage = new RayHit();
            localHitStorage.setStoreRay(false);
            localHitStorage.resetForDistanceOnly();
            if (
                !SurfaceRayIntersection.doIntersectionFirstHit(
                    this.geometry,
                    this.hasBoundsTestedGeometry(),
                    localRay,
                    localHitStorage,
                    workspaceRef,
                )
            ) {
                return false;
            }
        }

        if (outHitRef !== null) {
            let localHitT: number;
            if (outHitRef.getRay() !== null) {
                localHitT = outHitRef.getRay()!.getT();
            } else if (outHitRef.hasHitDistance()) {
                localHitT = outHitRef.getHitDistance();
            } else {
                return false;
            }

            const worldT = localHitT / localDirectionLength;

            outHitRef.setStoreRay(requestedStoreRay);
            outHitRef.setRequiredDetailMask(requestedDetailMask);
            if (requestedStoreRay || requestedDetailMask !== RayHit.DETAIL_NONE) {
                const worldRay = inOutRay.withT(worldT);
                outHitRef.setRay(worldRay);
                if (requestedDetailMask !== RayHit.DETAIL_NONE) {
                    this.doExtraInformation(worldRay, worldT, outHitRef);
                }
            } else {
                outHitRef.setHitDistance(worldT);
            }
        }
        return true;
    }

    /**
    Whether the first-hit query of this body, without surface detail, is the
    one of a sphere in world coordinates.
    @param centerAndRadiusRef receives the four values when it is
    */
    /// BORROW: `centerAndRadiusRef`: valid during the call
    public queryTranslatedSphere(centerAndRadiusRef: number[]): boolean {
        // A subclass may answer the ray queries in another way
        if (
            this.constructor !== SimpleBody ||
            this.geometry === null ||
            this.explicitAffinePlacement ||
            !this.hasInvertibleScale ||
            !this.hasTranslationOnlyTransform ||
            !this.hasSphereGeometry()
        ) {
            return false;
        }
        centerAndRadiusRef[0] = this.position.x();
        centerAndRadiusRef[1] = this.position.y();
        centerAndRadiusRef[2] = this.position.z();
        centerAndRadiusRef[3] = (this.geometry as Sphere).getRadius();
        return true;
    }

    /// BORROW: `outHitRef`: valid during the call
    private doIntersectionWithTranslationOnlySphereFastPath(inOutRay: Ray, outHitRef: RayHit | null): boolean {
        /// BORROW: attribute `geometry`; valid in this function
        const sphereRef = this.geometry as Sphere;
        const t = [0],
            farT = [0];
        if (
            Sphere.intersectionRoots(
                inOutRay.getOrigin().subtract(this.position),
                inOutRay.getDirection(),
                sphereRef.getRadius(),
                new RayCrossingQuery(0, Double.POSITIVE_INFINITY),
                t,
                farT,
            ) === 0
        ) {
            return false;
        }

        if (outHitRef !== null) {
            if (outHitRef.shouldStoreRay()) {
                outHitRef.setRay(inOutRay.withT(t[0]!));
            } else {
                outHitRef.setHitDistance(t[0]!);
            }
        }
        return true;
    }

    /// BORROW: `outHitRef`, `workspaceRef`: valid during the call
    private doIntersectionWithAffinePlacement(
        ray: Ray,
        outHitRef: RayHit | null,
        workspaceRef: RayQueryWorkspace | null,
    ): boolean {
        const inverse = this.affinePlacement.getInverse();
        const origin = inverse.multiply(ray.getOrigin());
        const direction = inverse.withoutTranslation().multiply(ray.getDirection());
        const length = direction.length();
        if (!Double.isFinite(length) || length <= VSDK.EPSILON) return false;
        let localT = ray.getT();
        if (localT >= Double.MAX_VALUE / length) localT = Double.MAX_VALUE;
        else localT *= length;
        const localRay = new Ray(origin, direction, localT);
        const localHit = new RayHit(RayHit.DETAIL_NONE, false);
        if (
            !SurfaceRayIntersection.doIntersectionFirstHit(
                this.geometry,
                this.hasBoundsTestedGeometry(),
                localRay,
                localHit,
                workspaceRef,
            )
        )
            return false;
        const distance = localHit.getRay() ? localHit.getRay()!.getT() : localHit.getHitDistance();
        if (!localHit.getRay() && !localHit.hasHitDistance()) return false;
        const worldT = distance / length;
        if (!Double.isFinite(worldT)) return false;
        if (outHitRef) {
            outHitRef.setMeshIndex(localHit.getMeshIndex());
            outHitRef.setTriangleIndex(localHit.getTriangleIndex());
            if (outHitRef.shouldStoreRay() || outHitRef.needsAnySurfaceData()) {
                const worldRay = ray.withT(worldT);
                outHitRef.setRay(worldRay);
                if (outHitRef.needsAnySurfaceData())
                    this.doExtraInformationWithAffinePlacement(worldRay, worldT, outHitRef);
            } else outHitRef.setHitDistance(worldT);
        }
        return true;
    }

    /// BORROW: `hitRef`: valid during the call
    private doExtraInformationWithAffinePlacement(ray: Ray, t: number, hitRef: RayHit): void {
        const forward = this.affinePlacement.getForward();
        const inverse = this.affinePlacement.getInverse();
        const origin = inverse.multiply(ray.getOrigin());
        const rawDirection = inverse.withoutTranslation().multiply(ray.getDirection());
        const length = rawDirection.length();
        if (!Double.isFinite(length) || length <= VSDK.EPSILON) return;
        const localRay = new Ray(origin, rawDirection, t * length);
        this.geometry!.doExtraInformation(localRay, t * length, hitRef);
        if (hitRef.needsPoint()) {
            hitRef.setObjectPoint(hitRef.getPoint());
            hitRef.setPoint(forward.multiply(hitRef.getPoint()));
        }
        if (hitRef.needsNormal()) {
            const n = hitRef.getNormal();
            hitRef.setNormal(
                new Vector3Dd(
                    inverse.get(0, 0) * n.x() + inverse.get(1, 0) * n.y() + inverse.get(2, 0) * n.z(),
                    inverse.get(0, 1) * n.x() + inverse.get(1, 1) * n.y() + inverse.get(2, 1) * n.z(),
                    inverse.get(0, 2) * n.x() + inverse.get(1, 2) * n.y() + inverse.get(2, 2) * n.z(),
                ).normalized(),
            );
        }
        if (hitRef.needsTangent())
            hitRef.setTangent(forward.withoutTranslation().multiply(hitRef.getTangent()).normalized());
        hitRef.setMaterialIndex(0);
        hitRef.setRay(ray.withT(t));
    }

    /// BORROW: `outHitRef`: valid during the call
    /// BORROW: `workspaceRef`: workspace of the calling thread, may be null; valid during this call
    private doIntersectionWithTranslationOnly(
        inOutRay: Ray,
        outHitRef: RayHit | null,
        requiredDetailMask: number,
        workspaceRef: RayQueryWorkspace | null,
    ): boolean {
        const localRay = inOutRay.withOrigin(inOutRay.getOrigin().subtract(this.position));

        const localHitStorage = outHitRef !== null ? null : new RayHit();
        /// BORROW: parameter `outHitRef`; valid in this function
        const hitRef = outHitRef !== null ? outHitRef : localHitStorage!;

        if (requiredDetailMask === RayHit.DETAIL_NONE) {
            hitRef.resetForDistanceOnly();
        } else {
            hitRef.reset(requiredDetailMask);
        }

        if (
            !SurfaceRayIntersection.doIntersectionFirstHit(
                this.geometry,
                this.hasBoundsTestedGeometry(),
                localRay,
                hitRef,
                workspaceRef,
            )
        ) {
            return false;
        }

        let localHitT: number;
        if (hitRef.getRay() !== null) {
            localHitT = hitRef.getRay()!.getT();
        } else if (hitRef.hasHitDistance()) {
            localHitT = hitRef.getHitDistance();
        } else {
            return false;
        }

        if (outHitRef !== null) {
            if (outHitRef.shouldStoreRay() || outHitRef.needsAnySurfaceData()) {
                outHitRef.setRay(inOutRay.withT(localHitT));
            } else {
                outHitRef.setHitDistance(localHitT);
            }
            if (outHitRef.needsPoint()) {
                outHitRef.setObjectPoint(hitRef.getPoint());
                outHitRef.setPoint(hitRef.getPoint().add(this.position));
            }
            if (outHitRef.needsNormal()) {
                outHitRef.setNormal(hitRef.getNormal());
            }
            if (outHitRef.needsTextureCoordinates()) {
                outHitRef.setU(hitRef.getU());
                outHitRef.setV(hitRef.getV());
            }
            if (outHitRef.needsTangent()) {
                outHitRef.setTangent(hitRef.getTangent());
            }
            outHitRef.setMaterialIndex(0);
        }

        return true;
    }

    public computeQuantitativeInvisibility(origin: Vector3Dd, p: Vector3Dd): number {
        if (this.geometry === null || (!this.explicitAffinePlacement && !this.hasInvertibleScale)) {
            return 0;
        }
        if (this.explicitAffinePlacement)
            return this.geometry.computeQuantitativeInvisibility(
                this.affinePlacement.getInverse().multiply(origin),
                this.affinePlacement.getInverse().multiply(p),
            );

        const translatedOrigin = origin.subtract(this.position);
        const rotatedOrigin = this.rotationInverseQuaternion.rotate(translatedOrigin);
        const myOrigin = new Vector3Dd(
            rotatedOrigin.x() * this.inverseScale.x(),
            rotatedOrigin.y() * this.inverseScale.y(),
            rotatedOrigin.z() * this.inverseScale.z(),
        );

        const translatedPoint = p.subtract(this.position);
        const rotatedPoint = this.rotationInverseQuaternion.rotate(translatedPoint);
        const myPoint = new Vector3Dd(
            rotatedPoint.x() * this.inverseScale.x(),
            rotatedPoint.y() * this.inverseScale.y(),
            rotatedPoint.z() * this.inverseScale.z(),
        );

        return this.geometry.computeQuantitativeInvisibility(myOrigin, myPoint);
    }

    /// BORROW: `outDataRef`: valid during the call
    public override doExtraInformation(_inRay: Ray, _inT: number, outDataRef: RayHit | null): void {
        if (
            outDataRef === null ||
            this.geometry === null ||
            (!this.explicitAffinePlacement && !this.hasInvertibleScale)
        )
            return;
        if (this.explicitAffinePlacement) {
            if (outDataRef.getRay())
                this.doExtraInformationWithAffinePlacement(
                    outDataRef.getRay()!,
                    outDataRef.getRay()!.getT(),
                    outDataRef,
                );
            return;
        }

        /// BORROW: result of `RayHit.getRay`; valid in this function
        const worldRayPtrRef = outDataRef.getRay();
        if (worldRayPtrRef === null) {
            outDataRef.setMaterialIndex(0);
            return;
        }

        const worldRay = worldRayPtrRef;
        const worldT = worldRay.getT();

        const translatedOrigin = worldRay.getOrigin().subtract(this.position);
        const rotatedOrigin = this.rotationInverseQuaternion.rotate(translatedOrigin);
        const localOrigin = new Vector3Dd(
            rotatedOrigin.x() * this.inverseScale.x(),
            rotatedOrigin.y() * this.inverseScale.y(),
            rotatedOrigin.z() * this.inverseScale.z(),
        );

        const rotatedDirection = this.rotationInverseQuaternion.rotate(worldRay.getDirection());
        let localDirection = new Vector3Dd(
            rotatedDirection.x() * this.inverseScale.x(),
            rotatedDirection.y() * this.inverseScale.y(),
            rotatedDirection.z() * this.inverseScale.z(),
        );
        const localDirLength = localDirection.length();
        if (localDirLength <= VSDK.EPSILON) {
            outDataRef.setMaterialIndex(0);
            return;
        }
        localDirection = localDirection.multiply(1.0 / localDirLength);
        const localT = worldT * localDirLength;
        const localRay = new Ray(localOrigin, localDirection, localT);

        this.geometry.doExtraInformation(localRay, localT, outDataRef);

        if (outDataRef.needsPoint()) {
            outDataRef.setObjectPoint(outDataRef.getPoint());
            const worldPoint = this.rotation
                .multiply(
                    new Vector3Dd(
                        outDataRef.getPoint().x() * this.scale.x(),
                        outDataRef.getPoint().y() * this.scale.y(),
                        outDataRef.getPoint().z() * this.scale.z(),
                    ),
                )
                .add(this.position);
            outDataRef.setPoint(worldPoint);
        }

        if (outDataRef.needsNormal()) {
            const worldNormal = this.rotation
                .multiply(
                    new Vector3Dd(
                        outDataRef.getNormal().x() * this.inverseScale.x(),
                        outDataRef.getNormal().y() * this.inverseScale.y(),
                        outDataRef.getNormal().z() * this.inverseScale.z(),
                    ),
                )
                .normalized();
            outDataRef.setNormal(worldNormal);
        }

        if (outDataRef.needsTangent()) {
            const worldTangent = this.rotation
                .multiply(
                    new Vector3Dd(
                        outDataRef.getTangent().x() * this.scale.x(),
                        outDataRef.getTangent().y() * this.scale.y(),
                        outDataRef.getTangent().z() * this.scale.z(),
                    ),
                )
                .normalized();
            outDataRef.setTangent(worldTangent);
        }

        outDataRef.setMaterialIndex(0);
        outDataRef.setRay(worldRay.withT(worldT));
    }

    private queryPlacementStatus(): QueryPlacementStatus {
        const position = this.position,
            scale = this.scale;
        if (
            !Double.isFinite(position.x()) ||
            !Double.isFinite(position.y()) ||
            !Double.isFinite(position.z()) ||
            !Double.isFinite(scale.x()) ||
            !Double.isFinite(scale.y()) ||
            !Double.isFinite(scale.z()) ||
            scale.x() === 0 ||
            scale.y() === 0 ||
            scale.z() === 0
        )
            return QueryPlacementStatus.Invalid;
        if (!this.hasInvertibleScale) return QueryPlacementStatus.Indeterminate;
        // This scene type promises a decomposed rotation, not a general affine matrix.
        // Reject non-orthogonal or inconsistent matrices rather than silently using
        // the quaternion-derived inverse as if it were the inverse of a shear.
        for (let row = 0; row < 3; row++) {
            for (let column = 0; column < 3; column++) {
                let product = 0,
                    orthogonal = 0;
                for (let k = 0; k < 3; k++) {
                    const a = this.rotation.get(row, k),
                        inv = this.rotationInverse.get(k, column);
                    const x = this.rotation.get(k, row),
                        y = this.rotation.get(k, column);
                    if (!Double.isFinite(a) || !Double.isFinite(inv) || !Double.isFinite(x) || !Double.isFinite(y))
                        return QueryPlacementStatus.Invalid;
                    product += a * inv;
                    orthogonal += x * y;
                }
                const expected = row === column ? 1.0 : 0.0;
                if (
                    !Double.isFinite(product) ||
                    !Double.isFinite(orthogonal) ||
                    JavaMath.abs(product - expected) > 1e-8 ||
                    JavaMath.abs(orthogonal - expected) > 1e-8
                )
                    return QueryPlacementStatus.Indeterminate;
            }
        }
        return QueryPlacementStatus.Valid;
    }

    public override queryAffinePlacement(forward: Matrix4x4d[], inverse: Matrix4x4d[]): AffinePlacementStatus {
        if (this.explicitAffinePlacement) {
            forward[0] = this.affinePlacement.getForward();
            inverse[0] = this.affinePlacement.getInverse();
            return this.affinePlacement.getStatus();
        }
        const status = this.queryPlacementStatus();
        if (status === QueryPlacementStatus.Invalid) return AffinePlacementStatus.Invalid;
        if (status === QueryPlacementStatus.Indeterminate) return AffinePlacementStatus.Indeterminate;
        forward[0] = this.affinePlacement.getForward();
        inverse[0] = this.affinePlacement.getInverse();
        return this.affinePlacement.getStatus();
    }

    private static scaleComponents(value: Vector3Dd, factors: Vector3Dd): Vector3Dd {
        return new Vector3Dd(value.x() * factors.x(), value.y() * factors.y(), value.z() * factors.z());
    }

    private static normalizeIfPossible(vector: Vector3Dd): Vector3Dd {
        if (vector.length() <= VSDK.EPSILON) {
            return vector;
        }
        return vector.normalized();
    }
}
