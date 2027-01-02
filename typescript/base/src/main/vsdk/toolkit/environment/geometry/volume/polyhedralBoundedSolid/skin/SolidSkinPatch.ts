import type { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import type { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";

/** A convex polygon of the skin of a solid */
export class SolidSkinPatch {
    private readonly slot: number;
    private readonly face: number;
    private readonly region: number;
    private readonly normal: Vector3Dd;
    /// OWN: the list belongs to this object; released with it.
    private readonly corners: ArrayList<Vector3Dd>;

    /**
    @param face index of its face in the skin
    @param region index of its region in the face
    @param corners counterclockwise, seen from the side of the normal
    */
    /// OWN: `corners`: new object; kept in attribute `corners`.
    public constructor(slot: number, face: number, region: number, normal: Vector3Dd, corners: ArrayList<Vector3Dd>) {
        this.slot = slot;
        this.face = face;
        this.region = region;
        this.normal = normal;
        this.corners = corners;
    }

    public getSlot(): number {
        return this.slot;
    }

    public getFace(): number {
        return this.face;
    }

    public getRegion(): number {
        return this.region;
    }

    public getNormal(): Vector3Dd {
        return this.normal;
    }

    /// BORROW (return): attribute `corners`.
    public getCorners(): ArrayList<Vector3Dd> {
        return this.corners;
    }
}
