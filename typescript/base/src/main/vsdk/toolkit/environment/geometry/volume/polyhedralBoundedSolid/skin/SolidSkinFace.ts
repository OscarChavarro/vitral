import type { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { SolidSkinPlane } from "./SolidSkinPlane.js";
import type { SolidSkinRegion } from "./SolidSkinRegion.js";

/** A face of a solid and its division into regions */
export class SolidSkinFace {
    private readonly id: number;
    /// OWN: part of this object; released with it.
    private readonly plane: SolidSkinPlane;
    /// OWN: the lists belong to this object; released with it.
    private readonly contours: ArrayList<ArrayList<Vector2Dd>>;
    /// OWN: the elements belong to this object; released with it.
    private readonly regions: ArrayList<SolidSkinRegion>;

    /**
    @param id the one that the face has in its solid
    */
    /// OWN: `plane`, `contours`, `regions`: new objects; kept in the attributes.
    public constructor(
        id: number,
        plane: SolidSkinPlane,
        contours: ArrayList<ArrayList<Vector2Dd>>,
        regions: ArrayList<SolidSkinRegion>,
    ) {
        this.id = id;
        this.plane = plane;
        this.contours = contours;
        this.regions = regions;
    }

    public getId(): number {
        return this.id;
    }

    /// BORROW (return): attribute `plane`.
    public getPlane(): SolidSkinPlane {
        return this.plane;
    }

    /// BORROW (return): attribute `contours`.
    public getContours(): ArrayList<ArrayList<Vector2Dd>> {
        return this.contours;
    }

    /// BORROW (return): attribute `regions`.
    public getRegions(): ArrayList<SolidSkinRegion> {
        return this.regions;
    }
}
