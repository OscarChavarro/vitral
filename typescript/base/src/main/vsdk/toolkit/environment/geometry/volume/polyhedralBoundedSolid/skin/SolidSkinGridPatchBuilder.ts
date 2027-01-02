import { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { SolidSkinFace } from "./SolidSkinFace.js";
import { SolidSkinPatchBuilder } from "./SolidSkinPatchBuilder.js";
import { _RegionGrid } from "./_RegionGrid.js";

/**
Gives patches of good proportions, with three or four corners: for what
computes light over them, or draws them.

A region with only right angles is divided in rectangles, by lines through all
its corners. The others are divided in triangles. A line that arrives to the
border of a region goes on in the next one of the same face, so a corner of a
region is a corner of its neighbors too. The lines that are only for the size
and the proportions do not leave their region.

References:
[BAUM1991] Baum, D. R. et al. "Making Radiosity Usable: Automatic Preprocessing
    and Meshing Techniques for the Generation of Accurate Radiosity Solutions".
    Computer Graphics 25(4), 1991, pp. 51-60.
*/
export class SolidSkinGridPatchBuilder extends SolidSkinPatchBuilder {
    private readonly largestSize: number;
    private readonly largestProportion: number;
    private readonly smallestSize: number;

    /**
    @param largestSize length of the longest side; 0 for any
    @param largestProportion times that a rectangle can be longer than its
    width; 0 for any
    @param smallestSize a side is not divided in parts shorter than this one to
    keep the proportion: two lines that are very near would fill the region
    */
    public constructor(largestSize: number, largestProportion: number, smallestSize: number) {
        super();
        this.largestSize = largestSize;
        this.largestProportion = largestProportion;
        this.smallestSize = smallestSize;
    }

    protected override divide(faceRef: SolidSkinFace, tolerance: number): ArrayList<ArrayList<ArrayList<Vector2Dd>>> {
        const grids = new ArrayList<_RegionGrid>();
        const points = new ArrayList<Vector2Dd>();
        const sources = new ArrayList<number>();
        for (let i = 0; i < faceRef.getRegions().size(); i++) {
            const ends = new ArrayList<Vector2Dd>();
            grids.add(new _RegionGrid(faceRef.getRegions().get(i).getContours(), tolerance, ends));
            SolidSkinGridPatchBuilder.addPoints(ends, i, points, sources);
        }

        // Each point of a border is given to the other regions that have it
        for (let i = 0; i < points.size(); i++) {
            for (let j = 0; j < grids.size(); j++) {
                if (j !== sources.get(i)) {
                    const ends = new ArrayList<Vector2Dd>();
                    grids.get(j).addBorderPoint(points.get(i), ends);
                    SolidSkinGridPatchBuilder.addPoints(ends, j, points, sources);
                }
            }
        }

        const pieces = new ArrayList<ArrayList<ArrayList<Vector2Dd>>>();
        for (let i = 0; i < grids.size(); i++) {
            pieces.add(grids.get(i).divide(this.largestSize, this.largestProportion, this.smallestSize));
        }
        return pieces;
    }

    /// BORROW: `ends`, `points`, `sources`: valid during the call.
    private static addPoints(
        ends: ArrayList<Vector2Dd>,
        source: number,
        points: ArrayList<Vector2Dd>,
        sources: ArrayList<number>,
    ): void {
        for (let i = 0; i < ends.size(); i++) {
            points.add(ends.get(i));
            sources.add(source);
        }
    }
}
