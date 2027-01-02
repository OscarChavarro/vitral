import type { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { _PlanarContours } from "./_PlanarContours.js";

/** A connected part of a face of a solid, which belongs to one slot */
export class SolidSkinRegion {
    private readonly slot: number;
    /// The outline, counterclockwise, and then its holes, clockwise. A corner
    /// can be in the middle of a straight side, where another region has one
    /// OWN: the lists belong to this object; released with it.
    private readonly contours: ArrayList<ArrayList<Vector2Dd>>;

    /// OWN: `contours`: new object; kept in attribute `contours`.
    public constructor(slot: number, contours: ArrayList<ArrayList<Vector2Dd>>) {
        this.slot = slot;
        this.contours = contours;
    }

    /**
    @return the slot, or `SolidSkin.UNCLAIMED`
    */
    public getSlot(): number {
        return this.slot;
    }

    /**
    @return in the coordinates of the plane of the face
    */
    /// BORROW (return): attribute `contours`.
    public getContours(): ArrayList<ArrayList<Vector2Dd>> {
        return this.contours;
    }

    public getArea(): number {
        return _PlanarContours.areaOf(this.contours);
    }
}
