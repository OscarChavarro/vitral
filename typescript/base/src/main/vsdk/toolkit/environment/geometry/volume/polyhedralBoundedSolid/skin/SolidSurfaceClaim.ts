import { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import type { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { SolidSkinPlane } from "./SolidSkinPlane.js";

/**
Says that the surface of a solid, where it is in a polygon and looks to the
side of its normal, belongs to a slot. It can be larger than the surface:
only the solid says what exists.
*/
export class SolidSurfaceClaim {
    /// Each contour is a closed polygon of the same plane: the first one is the
    /// outline, and the others are its holes
    /// OWN: the lists belong to this object; released with it.
    private readonly contours: ArrayList<ArrayList<Vector3Dd>>;
    private readonly normal: Vector3Dd;
    private readonly slot: number;
    private readonly order: number;

    /**
    @param outline counterclockwise, seen from the side where the surface looks
    @param slot number of the surface for the caller, from 0
    @param order among the claims over the same place, the lowest one wins
    */
    /// BORROW: `outline`: valid during the call; its elements are copied.
    public constructor(outline: ArrayList<Vector3Dd>, slot: number, order: number) {
        this.contours = new ArrayList<ArrayList<Vector3Dd>>();
        this.contours.add(new ArrayList<Vector3Dd>(outline));
        this.normal = SolidSkinPlane.normalOf(outline);
        this.slot = slot;
        this.order = order;
    }

    /**
    @param hole in any sense, in the plane of the outline
    */
    /// BORROW: `hole`: valid during the call; its elements are copied.
    public addHole(hole: ArrayList<Vector3Dd>): void {
        this.contours.add(new ArrayList<Vector3Dd>(hole));
    }

    /// BORROW (return): attribute `contours`.
    public getContours(): ArrayList<ArrayList<Vector3Dd>> {
        return this.contours;
    }

    public getNormal(): Vector3Dd {
        return this.normal;
    }

    public getSlot(): number {
        return this.slot;
    }

    public getOrder(): number {
        return this.order;
    }
}
