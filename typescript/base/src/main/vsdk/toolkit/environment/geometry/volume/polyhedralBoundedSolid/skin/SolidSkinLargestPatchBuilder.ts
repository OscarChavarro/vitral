import { ArithmeticException } from "../../../../../../../java/lang/ArithmeticException.js";
import { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { SolidSkinFace } from "./SolidSkinFace.js";
import { SolidSkinPatchBuilder } from "./SolidSkinPatchBuilder.js";
import { _PlanarContours } from "./_PlanarContours.js";
import { _RegionCut } from "./_RegionCut.js";

/**
Gives few patches, as large as possible: for what has a cost for each polygon,
and does not care about their proportions.

Each corner where a region is concave is removed by one cut, which goes on with
one of its two sides. The cuts that remove two of these corners go first, and
then the shortest ones.
*/
export class SolidSkinLargestPatchBuilder extends SolidSkinPatchBuilder {
    protected override divide(faceRef: SolidSkinFace, tolerance: number): ArrayList<ArrayList<ArrayList<Vector2Dd>>> {
        const pieces = new ArrayList<ArrayList<ArrayList<Vector2Dd>>>();
        for (let i = 0; i < faceRef.getRegions().size(); i++) {
            const region = new ArrayList<ArrayList<Vector2Dd>>();
            for (let j = 0; j < faceRef.getRegions().get(i).getContours().size(); j++) {
                region.add(_PlanarContours.straightened(faceRef.getRegions().get(i).getContours().get(j), tolerance));
            }
            pieces.add(SolidSkinLargestPatchBuilder.divideRegion(region, tolerance));
        }
        return pieces;
    }

    /// OWN: `region`: its lists are used up.
    private static divideRegion(
        region: ArrayList<ArrayList<Vector2Dd>>,
        tolerance: number,
    ): ArrayList<ArrayList<Vector2Dd>> {
        const pieces = new ArrayList<ArrayList<Vector2Dd>>();
        const pending = new ArrayList<ArrayList<ArrayList<Vector2Dd>>>();
        pending.add(region);
        while (!pending.isEmpty()) {
            const part = pending.remove(pending.size() - 1);
            const cut = _RegionCut.findBest(part, tolerance);
            if (cut !== null) {
                cut.apply(part, tolerance, pending);
            } else if (part.size() === 1) {
                pieces.add(_PlanarContours.straightened(part.get(0), tolerance));
            } else {
                throw new ArithmeticException("A region with holes cannot be cut");
            }
        }
        return pieces;
    }
}
