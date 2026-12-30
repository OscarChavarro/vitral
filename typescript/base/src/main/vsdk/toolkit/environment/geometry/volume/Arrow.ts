import { PolyhedralBoundedSolidEulerConstructions } from "./polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.js";
import { VSDK } from "../../../common/VSDK.js";
import type { GeometryBounds } from "../element/GeometryBounds.js";
import { Ray } from "../element/Ray.js";
import { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { RayHit } from "../element/RayHit.js";
import type { PolyhedralBoundedSolid } from "./polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { Cone } from "./Cone.js";
import { Solid } from "./Solid.js";
import { Tube } from "./Tube.js";
import { Math as JavaMath } from "../../../../../java/lang/Math.js";

export class Arrow extends Solid {
    private static readonly NO_HIT = Number.POSITIVE_INFINITY;

    private baseLength: number;
    private headLength: number;
    private baseRadius: number;
    private headRadius: number;

    /// OWN: part of this object; released with it
    private baseCylinder: Cone;
    /// OWN: part of this object; released with it
    private headCone: Cone;

    private static readonly DEFAULT_CIRCUMFERENCE_DIVISIONS = Math.trunc(36 / 4);
    private static readonly DEFAULT_HEIGHT_DIVISIONS = 1;
    private static readonly MIN_CIRCUMFERENCE_DIVISIONS = 3;
    private static readonly MIN_HEIGHT_DIVISIONS = 1;

    public constructor(baseLength: number, headLength: number, baseRadius: number, headRadius: number) {
        super();
        this.baseLength = baseLength;
        this.headLength = headLength;
        this.baseRadius = baseRadius;
        this.headRadius = headRadius;
        this.baseCylinder = new Cone(baseRadius, baseRadius, baseLength);
        this.headCone = new Cone(headRadius, 0, headLength);
        this.getControlSpecifications().push("double;baseLength;(0, INFINITE)");
        this.getControlSpecifications().push("double;headLength;(0, INFINITE)");
        this.getControlSpecifications().push("double;baseRadius;(0, INFINITE)");
        this.getControlSpecifications().push("double;headRadius;(0, INFINITE)");
    }

    public getBaseLength(): number {
        return this.baseLength;
    }

    public setBaseLength(val: number): void {
        this.baseLength = val;
        this.baseCylinder.setHeight(val);
    }

    public getHeadLength(): number {
        return this.headLength;
    }

    public setHeadLength(val: number): void {
        this.headLength = val;
        this.headCone.setHeight(val);
    }

    public getBaseRadius(): number {
        return this.baseRadius;
    }

    public setBaseRadius(val: number): void {
        this.baseRadius = val;
        this.baseCylinder.setBottomRadius(val);
        this.baseCylinder.setTopRadius(val);
    }

    public getHeadRadius(): number {
        return this.headRadius;
    }

    public setHeadRadius(val: number): void {
        this.headRadius = val;
        this.headCone.setBottomRadius(val);
    }

    /// BORROW: `outHitRef`: valid during the call
    private doIntersectionDistanceOnly(inRay: Ray, outHitRef: RayHit | null): boolean {
        const shiftedHeadOrigin = new Vector3Dd(
            inRay.getOrigin().x(),
            inRay.getOrigin().y(),
            inRay.getOrigin().z() - this.baseLength,
        );
        const shiftedHeadRay = new Ray(shiftedHeadOrigin, inRay.getDirection(), inRay.getT());

        /// BORROW: parameter `outHitRef`; valid in this function
        let candidateHitRef: RayHit;
        let shouldStoreRay = false;
        if (outHitRef !== null) {
            candidateHitRef = outHitRef;
            shouldStoreRay = outHitRef.shouldStoreRay();
        } else {
            candidateHitRef = new RayHit(RayHit.DETAIL_NONE, false);
        }
        candidateHitRef.setStoreRay(false);

        let baseT = Arrow.NO_HIT;
        candidateHitRef.resetForDistanceOnly();
        if (this.baseCylinder.doIntersectionFirstHit(inRay, candidateHitRef)) {
            baseT = candidateHitRef.getHitDistance();
        }

        let headT = Arrow.NO_HIT;
        candidateHitRef.resetForDistanceOnly();
        if (this.headCone.doIntersectionFirstHit(shiftedHeadRay, candidateHitRef)) {
            headT = candidateHitRef.getHitDistance();
        }

        const winnerT = baseT < headT ? baseT : headT;
        if (winnerT === Arrow.NO_HIT) {
            return false;
        }

        if (outHitRef !== null) {
            if (shouldStoreRay) {
                outHitRef.setRay(inRay.withT(winnerT));
            } else {
                outHitRef.setHitDistance(winnerT);
            }
            outHitRef.setStoreRay(shouldStoreRay);
        }
        return true;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doIntersectionFirstHit.

    Java overload `doIntersectionFirstHit(Ray inOutRay)`.
    @param inOutRay
    @return true if given ray intersects current Arrow
    */
    /// OWN (return): new object; the caller owns it
    public doIntersectionFirstHit(inOutRay: Ray): Ray | null;
    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit): boolean;
    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit | null): boolean;
    public override doIntersectionFirstHit(inRay: Ray, outHitRef?: RayHit | null): Ray | null | boolean {
        if (outHitRef === undefined) {
            const inOutRay = inRay;
            const tr = new Vector3Dd(0, 0, -this.baseLength);

            const headRay = new Ray(inOutRay.getOrigin().add(tr), inOutRay.getDirection());
            const baseRay = new Ray(inOutRay);

            /// OWN: released at the end of this function
            const baseHit = this.baseCylinder.doIntersectionFirstHit(baseRay);
            /// OWN: released at the end of this function
            const headHit = this.headCone.doIntersectionFirstHit(headRay);

            // On a tie the head wins, as in the other methods
            if (baseHit !== null && (headHit === null || baseHit.getT() < headHit.getT())) {
                return inOutRay.withT(baseHit.getT());
            } else if (headHit !== null) {
                return inOutRay.withT(headHit.getT());
            }

            return null;
        }

        if (outHitRef === null || !outHitRef.needsAnySurfaceData()) {
            return this.doIntersectionDistanceOnly(inRay, outHitRef);
        }

        const tr = new Vector3Dd(0, 0, -this.baseLength);
        const shiftedHeadRay = new Ray(inRay.getOrigin().add(tr), inRay.getDirection(), inRay.getT());

        const baseHit = new RayHit(outHitRef.getRequiredDetailMask());
        const headHit = new RayHit(outHitRef.getRequiredDetailMask());
        const hasBase = this.baseCylinder.doIntersectionFirstHit(inRay, baseHit);
        const hasHead = this.headCone.doIntersectionFirstHit(shiftedHeadRay, headHit);

        if (!hasBase && !hasHead) {
            return false;
        }

        const baseT = hasBase
            ? baseHit.getRay() !== null
                ? baseHit.getRay()!.getT()
                : baseHit.getHitDistance()
            : Arrow.NO_HIT;
        const headT = hasHead
            ? headHit.getRay() !== null
                ? headHit.getRay()!.getT()
                : headHit.getHitDistance()
            : Arrow.NO_HIT;

        if (hasBase && (!hasHead || baseT < headT)) {
            outHitRef.clone(baseHit);
            outHitRef.setRay(inRay.withT(baseT));
        } else {
            outHitRef.clone(headHit);
            outHitRef.setRay(inRay.withT(headT));
            if (outHitRef.getPoint() !== null) {
                outHitRef.setPoint(
                    new Vector3Dd(
                        outHitRef.getPoint().x(),
                        outHitRef.getPoint().y(),
                        outHitRef.getPoint().z() + this.baseLength,
                    ),
                );
            }
        }
        return true;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doExtraInformation.
    @param inRay
    @param inT
    @param outDataRef
    */
    /// BORROW: `outDataRef`: valid during the call
    public override doExtraInformation(inRay: Ray, inT: number, outDataRef: RayHit): void {
        if (outDataRef === null) {
            return;
        }
        // The distance may be that of any surface that the ray crosses: the
        // part is the one that has the point. On a tie the head wins, as in
        // the hits
        const tr = new Vector3Dd(0, 0, -this.baseLength);
        const p = inRay.getOrigin().add(inRay.getDirection().multiply(inT));
        if (this.baseCylinder.distanceToSurface(p) < this.headCone.distanceToSurface(p.add(tr))) {
            this.baseCylinder.doExtraInformation(inRay, inT, outDataRef);
            return;
        }
        this.headCone.doExtraInformation(new Ray(inRay.getOrigin().add(tr), inRay.getDirection()), inT, outDataRef);
        outDataRef.setRay(inRay.withT(inT));
        const point = outDataRef.getPoint();
        if (outDataRef.needsPoint() && point !== null) {
            outDataRef.setPoint(new Vector3Dd(point.x(), point.y(), point.z() + this.baseLength));
        }
    }

    public override getBounds(result: GeometryBounds): void {
        const r = JavaMath.max(this.baseRadius, this.headRadius);
        result.setFinite(new Vector3Dd(-r, -r, 0), new Vector3Dd(r, r, this.baseLength + this.headLength));
    }

    /**
    @return a new 6 valued double array containing the coordinates of a min-max
    bounding box for current geometry.
    */
    /// OWN (return): new object; the caller owns it
    public override getMinMax(): Float64Array {
        const minmax = new Float64Array(6);
        const r = Math.max(this.baseRadius, this.headRadius);

        minmax[0] = -r;
        minmax[1] = -r;
        minmax[2] = 0;
        minmax[3] = r;
        minmax[4] = r;
        minmax[5] = this.baseLength + this.headLength;

        return minmax;
    }

    /**
    Java overloads `exportToPolyhedralBoundedSolid()` and
    `exportToPolyhedralBoundedSolid(int circumferenceDivisions, int heightDivisions)`.
    */
    /// OWN (return): new solid or null; the caller owns it, except a `PolyhedralBoundedSolid`, which returns itself
    public override exportToPolyhedralBoundedSolid(): PolyhedralBoundedSolid;
    /// OWN (return): new solid; the caller owns it
    public override exportToPolyhedralBoundedSolid(
        circumferenceDivisions: number,
        heightDivisions: number,
    ): PolyhedralBoundedSolid;
    public override exportToPolyhedralBoundedSolid(
        circumferenceDivisions?: number,
        heightDivisions?: number,
    ): PolyhedralBoundedSolid {
        if (circumferenceDivisions === undefined || heightDivisions === undefined) {
            return this.buildPolyhedralBoundedSolid(
                Arrow.DEFAULT_CIRCUMFERENCE_DIVISIONS,
                Arrow.DEFAULT_HEIGHT_DIVISIONS,
            );
        }
        const normalizedCircumferenceDivisions = Math.max(Arrow.MIN_CIRCUMFERENCE_DIVISIONS, circumferenceDivisions);
        const normalizedHeightDivisions = Math.max(Arrow.MIN_HEIGHT_DIVISIONS, heightDivisions);

        if (
            normalizedCircumferenceDivisions === Arrow.DEFAULT_CIRCUMFERENCE_DIVISIONS &&
            normalizedHeightDivisions === Arrow.DEFAULT_HEIGHT_DIVISIONS
        ) {
            return this.exportToPolyhedralBoundedSolid();
        }

        return this.buildPolyhedralBoundedSolid(normalizedCircumferenceDivisions, normalizedHeightDivisions);
    }

    /**
    Current implementation of the cylinder follows the idea suggested on
    section [MANT1988].12.3.1 and program [MANT1988].12.4, where the
    cylinder is built upon a circular lamina base and an extrusion
    (translational sweep) operation. The cone case is done manually,
    */
    /// OWN (return): new solid; the caller owns it
    private buildPolyhedralBoundedSolid(nsides: number, heightDivisions: number): PolyhedralBoundedSolid {
        let T: Matrix4x4d;
        let S: Matrix4x4d;
        let M: Matrix4x4d;

        /// OWN: new solid; returned to the caller
        const solid = PolyhedralBoundedSolidEulerConstructions.createCircularLamina(
            0.0,
            0.0,
            this.baseRadius,
            0.0,
            nsides,
        );

        // Cylinder case
        const cylinderZStep = this.baseLength / heightDivisions;
        let i: number;
        for (i = 0; i < heightDivisions; i++) {
            T = new Matrix4x4d();
            T = T.translation(0.0, 0.0, cylinderZStep);
            PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(solid, solid.findFace(1), T);
        }

        if (Math.abs(this.headRadius - this.baseRadius) > VSDK.EPSILON) {
            // Ring between the cylinder and the base of the head
            const f = this.headRadius / this.baseRadius;
            S = new Matrix4x4d();
            S = S.scale(f, f, 1);
            PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(solid, solid.findFace(1), S);
        }

        // Cone case
        let prevRadius = this.headRadius;
        const coneZStep = this.headLength / heightDivisions;
        for (i = 1; i < heightDivisions; i++) {
            const nextRadius = this.headRadius * (1.0 - i / heightDivisions);
            const coneScale = prevRadius > VSDK.EPSILON ? nextRadius / prevRadius : 0.0;
            T = new Matrix4x4d();
            T = T.translation(0.0, 0.0, coneZStep);
            S = new Matrix4x4d();
            S = S.scale(coneScale, coneScale, 1.0);
            M = T.multiply(S);
            PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(solid, solid.findFace(1), M);
            prevRadius = nextRadius;
        }

        Tube.splitFaceIntoFan(solid, 1, new Vector3Dd(0.0, 0.0, this.baseLength + this.headLength));

        return solid;
    }
}
