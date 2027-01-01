import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Polygon2D } from "../../../../../environment/geometry/surface/polygon/Polygon2D.js";
import { PlanarPolygonClipper } from "../../../../../environment/geometry/geometricProcessing/polygonClippers/planarPolygonClipper/PlanarPolygonClipper.js";

/**
The umbra and the penumbra of one source polygon on one patch, in the frame
of the patch and clipped to it. Outside both, the whole source is visible. An
unclassified pair (a Weiler-Atherton clip was abandoned) has no regions: its
elements are always partially visible. Owns its polygons. Immutable once
built.
*/
export class ShadowRegions {
    private readonly classified: boolean;
    /// OWN: part of this object; released with it
    private readonly umbra: Polygon2D | null; // Null when unclassified
    /// OWN: part of this object; released with it
    private readonly penumbra: Polygon2D | null; // Null when unclassified

    /** Without arguments: unclassified regions. Otherwise takes the polygons */
    /// OWN: `inUmbra`, `inPenumbra`: ownership passes to this object; released with it
    public constructor(inUmbra: Polygon2D | null = null, inPenumbra: Polygon2D | null = null) {
        this.classified = inUmbra !== null;
        this.umbra = inUmbra;
        this.penumbra = inPenumbra;
    }

    public isClassified(): boolean {
        return this.classified;
    }

    /// BORROW (return): attribute `umbra`
    public getUmbra(): Polygon2D | null {
        return this.umbra;
    }

    /// BORROW (return): attribute `penumbra`
    public getPenumbra(): Polygon2D | null {
        return this.penumbra;
    }

    /** The visibility at a point of the frame of the patch: PARTIAL also on a region boundary */
    public classify(point: Vector2Dd, tolerance: number): ShadowRegions.Visibility {
        if (!this.classified) {
            return ShadowRegions.Visibility.PARTIAL;
        }
        const inUmbra = PlanarPolygonClipper.classifyPoint(this.umbra!, point, tolerance);
        if (inUmbra > 0) {
            return ShadowRegions.Visibility.OCCLUDED;
        }
        if (inUmbra === 0) {
            return ShadowRegions.Visibility.PARTIAL;
        }
        return PlanarPolygonClipper.classifyPoint(this.penumbra!, point, tolerance) < 0
            ? ShadowRegions.Visibility.VISIBLE
            : ShadowRegions.Visibility.PARTIAL;
    }
}

export namespace ShadowRegions {
    /** The visibility of the source from a point or a region of the patch */
    export enum Visibility {
        VISIBLE = 0,
        PARTIAL = 1,
        OCCLUDED = 2,
    }
}
