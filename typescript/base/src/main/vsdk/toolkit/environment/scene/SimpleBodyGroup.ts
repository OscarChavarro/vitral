import { Double } from "../../../../java/lang/Double.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";
import { Entity } from "../../common/Entity.js";
import { VSDK } from "../../common/VSDK.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { Matrix4x4d } from "../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Ray } from "../geometry/element/Ray.js";
import { RayHit } from "../geometry/element/RayHit.js";
import type { SimpleBody } from "./SimpleBody.js";

export class SimpleBodyGroup extends Entity {
    //=======================================================================
    //- Model (1/6): set of bodies ------------------------------------
    /// BORROW: bodies of whoever fills the list, who owns them; they must outlive this group
    private bodies: ArrayList<SimpleBody>;

    //- Model (2/6): body geometric transformations -------------------
    private position: Vector3Dd;
    private scale: Vector3Dd;
    /** Warning: The translation value in this matrix must be &lt;0, 0, 0&gt; */
    private rotation: Matrix4x4d;
    /** Warning: The translation value in this matrix must be &lt;0, 0, 0&gt; */
    private rotationInverse: Matrix4x4d;

    //- Model (3/6): body visual data ---------------------------------

    //- Model (4/6): body physical data -------------------------------

    //- Model (5/6): body structural relationships --------------------

    //- Model (6/6): body semantic data -------------------------------
    /**
     * This string should be used for specific application defined
     * functionality. Can be null.
     */
    private name: string | null = null;
    //=======================================================================

    public constructor() {
        super();
        this.bodies = new ArrayList<SimpleBody>();
        this.rotation = new Matrix4x4d();
        this.rotationInverse = new Matrix4x4d();
        this.position = new Vector3Dd(0, 0, 0);
        this.scale = new Vector3Dd(1, 1, 1);
    }

    public getBodies(): ArrayList<SimpleBody> {
        return this.bodies;
    }

    public getName(): string | null {
        return this.name;
    }

    public setName(n: string | null): void {
        this.name = n;
    }

    public getRotation(): Matrix4x4d {
        return this.rotation;
    }

    public setRotation(rotation: Matrix4x4d): void {
        // This is an homogeneous matrix, but it should contain only rotation.
        this.rotation = rotation.withoutTranslation();
    }

    public getRotationInverse(): Matrix4x4d {
        return this.rotationInverse;
    }

    public setRotationInverse(value: Matrix4x4d): void {
        this.rotationInverse = value;
    }

    public getPosition(): Vector3Dd {
        return this.position;
    }

    public setPosition(p: Vector3Dd): void {
        this.position = p;
    }

    public getScale(): Vector3Dd {
        return this.scale;
    }

    public setScale(s: Vector3Dd): void {
        this.scale = s;
    }

    public getTransformationMatrix(): Matrix4x4d {
        let S = new Matrix4x4d();
        let T = new Matrix4x4d();
        let M: Matrix4x4d;
        S = S.scale(this.scale);
        T = T.translation(this.position);
        M = T.multiply(this.rotation.multiply(S));
        return M;
    }

    /**
    Given a Ray in world coordinates, this method calculates its nearest
    intersection with the bodies of the group. Each body is placed inside the
    group by its own transformation, and the group by its position, rotation
    and scale (see `getTransformationMatrix`).
    @param inOutRay ray to be tested for intersection
    @returns the given ray (with unit direction) with the distance to the
    nearest intersection, or null if it intersects no body or the scale of the
    group is not invertible
    */
    /// OWN (return): new object; the caller owns it
    public doIntersectionFirstHit(inOutRay: Ray): Ray | null {
        let i: number;

        if (
            Math.abs(this.scale.x()) <= VSDK.EPSILON ||
            Math.abs(this.scale.y()) <= VSDK.EPSILON ||
            Math.abs(this.scale.z()) <= VSDK.EPSILON
        ) {
            return null;
        }

        inOutRay = inOutRay.withT(Double.MAX_VALUE);

        const origin = this.rotationInverse.multiply(inOutRay.getOrigin().subtract(this.position));
        let direction = this.rotationInverse.multiply(inOutRay.getDirection());
        direction = new Vector3Dd(
            direction.x() / this.scale.x(),
            direction.y() / this.scale.y(),
            direction.z() / this.scale.z(),
        );
        // Length in the group of a unit of distance in the world
        const groupLength = direction.length();
        const myRay = new Ray(
            new Vector3Dd(origin.x() / this.scale.x(), origin.y() / this.scale.y(), origin.z() / this.scale.z()),
            direction,
            inOutRay.getT(),
        );

        let nearestHit: Ray | null = null;

        for (i = 0; i < this.bodies.size(); i++) {
            const hit = new RayHit();
            if (this.bodies.get(i).doIntersectionFirstHit(myRay, hit) && hit.getRay() !== null) {
                const t = (hit.getRay() as Ray).getT() / groupLength;
                if (t < inOutRay.getT()) {
                    inOutRay = inOutRay.withT(t);
                    nearestHit = inOutRay;
                }
            }
        }
        return nearestHit;
    }

    /**
    @returns minimum and maximum coordinates of the bodies of the group, in the
    coordinates of the group (without the transformation of the group itself).
    Bodies without geometry are skipped. For a group without geometry the
    minimums are greater than the maximums
    */
    /// OWN (return): new array of 6 values; the caller owns it
    public getMinMax(): number[] {
        //-----------------------------------------------------------------
        let i: number;
        /// BORROW: element of `bodies`; valid in this function
        let biRef: SimpleBody;
        let T = new Matrix4x4d();
        let R: Matrix4x4d;
        let S = new Matrix4x4d();
        let M: Matrix4x4d;
        let p2: Vector3Dd;
        const points = new ArrayList<Vector3Dd>();
        /// OWN: released at the end of this function
        let minmaxSub: Float64Array | number[];

        for (i = 0; i < this.bodies.size(); i++) {
            biRef = this.bodies.get(i);
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this function
            const geometryRef = biRef.getGeometry();
            if (geometryRef === null) {
                continue;
            }
            minmaxSub = geometryRef.getMinMax();
            if (biRef.supportsDecomposedPlacement()) {
                R = biRef.getRotation();
                T = T.translation(biRef.getPosition());
                S = S.scale(biRef.getScale());
                M = T.multiply(R).multiply(S);
            } else {
                M = biRef.getTransformationMatrix();
            }

            p2 = M.multiply(new Vector3Dd(minmaxSub[0] as number, minmaxSub[1] as number, minmaxSub[2] as number));
            points.add(p2);

            p2 = M.multiply(new Vector3Dd(minmaxSub[3] as number, minmaxSub[1] as number, minmaxSub[2] as number));
            points.add(p2);

            p2 = M.multiply(new Vector3Dd(minmaxSub[0] as number, minmaxSub[4] as number, minmaxSub[2] as number));
            points.add(p2);

            p2 = M.multiply(new Vector3Dd(minmaxSub[3] as number, minmaxSub[4] as number, minmaxSub[2] as number));
            points.add(p2);

            p2 = M.multiply(new Vector3Dd(minmaxSub[0] as number, minmaxSub[1] as number, minmaxSub[5] as number));
            points.add(p2);

            p2 = M.multiply(new Vector3Dd(minmaxSub[3] as number, minmaxSub[1] as number, minmaxSub[5] as number));
            points.add(p2);

            p2 = M.multiply(new Vector3Dd(minmaxSub[0] as number, minmaxSub[4] as number, minmaxSub[5] as number));
            points.add(p2);

            p2 = M.multiply(new Vector3Dd(minmaxSub[3] as number, minmaxSub[4] as number, minmaxSub[5] as number));
            points.add(p2);
        }

        //-----------------------------------------------------------------
        const MinMax = new Array<number>(6).fill(0);
        let minX = Double.MAX_VALUE;
        let minY = Double.MAX_VALUE;
        let minZ = Double.MAX_VALUE;
        let maxX = -Double.MAX_VALUE;
        let maxY = -Double.MAX_VALUE;
        let maxZ = -Double.MAX_VALUE;

        for (i = 0; i < points.size(); i++) {
            const p = points.get(i);
            if (p.x() < minX) minX = p.x();
            if (p.y() < minY) minY = p.y();
            if (p.z() < minZ) minZ = p.z();
            if (p.x() > maxX) maxX = p.x();
            if (p.y() > maxY) maxY = p.y();
            if (p.z() > maxZ) maxZ = p.z();
        }
        MinMax[0] = minX;
        MinMax[1] = minY;
        MinMax[2] = minZ;
        MinMax[3] = maxX;
        MinMax[4] = maxY;
        MinMax[5] = maxZ;

        return MinMax;
    }
}
