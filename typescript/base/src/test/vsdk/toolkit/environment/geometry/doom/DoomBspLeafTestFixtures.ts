// Port of java/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomBspLeafTestFixtures.java
import { ArrayList } from "java/util/ArrayList.js";
import { Bounds2Di } from "vsdk/toolkit/common/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "vsdk/toolkit/common/linealAlgebra/Vector2Di.js";
import { DoomBspLeaf } from "vsdk/toolkit/environment/geometry/doom/DoomBspLeaf.js";
import { DoomBspLineSegment } from "vsdk/toolkit/environment/geometry/doom/DoomBspLineSegment.js";
import { DoomBspNode } from "vsdk/toolkit/environment/geometry/doom/DoomBspNode.js";
import { DoomLine } from "vsdk/toolkit/environment/geometry/doom/DoomLine.js";
import { DoomLineBlockGrid } from "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.js";
import { DoomLineSide } from "vsdk/toolkit/environment/geometry/doom/DoomLineSide.js";
import { DoomLineSideIndex } from "vsdk/toolkit/environment/geometry/doom/DoomLineSideIndex.js";
import { DoomMap } from "vsdk/toolkit/environment/geometry/doom/DoomMap.js";
import { DoomSector } from "vsdk/toolkit/environment/geometry/doom/DoomSector.js";
import { DoomSectorSightTable } from "vsdk/toolkit/environment/geometry/doom/DoomSectorSightTable.js";
import { DoomSkyBackground } from "vsdk/toolkit/environment/geometry/doom/DoomSkyBackground.js";

/**
A square room from (0, 0) to (128, 128), one sector with four walls, split by the only node along x = 64 without a wall
there: the leaf 0, at the right of the partition (x > 64), has the segs 0 to 2 (the top, right and bottom walls of its
half), the leaf 1 the segs 3 to 5, and the half of each leaf on x = 64 is an opening.
*/
export function splitRoom(): DoomMap {
    const vertices = new ArrayList<Vector2Di>();
    vertices.add(new Vector2Di(0, 0));
    vertices.add(new Vector2Di(64, 0));
    vertices.add(new Vector2Di(128, 0));
    vertices.add(new Vector2Di(128, 128));
    vertices.add(new Vector2Di(64, 128));
    vertices.add(new Vector2Di(0, 128));
    const sectors = new ArrayList<DoomSector>();
    sectors.add(new DoomSector(0, 128, "FLOOR4_8", "CEIL3_5", 160, 0, 0));
    const sides = new ArrayList<DoomLineSide>();
    sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "-", "-", 0));
    const walls = [
        [4, 3],
        [3, 2],
        [2, 1],
        [1, 0],
        [0, 5],
        [5, 4],
    ];
    const angles = [0, -0x4000, -0x8000, -0x8000, 0x4000, 0];
    const lines = new ArrayList<DoomLine>();
    const segs = new ArrayList<DoomBspLineSegment>();
    for (let i = 0; i < walls.length; i++) {
        const wall = walls[i]!;
        lines.add(new DoomLine(wall[0]!, wall[1]!, 1, 0, 0, 0, DoomLineSideIndex.NO_SIDE.getIndex()));
        segs.add(new DoomBspLineSegment(wall[0]!, wall[1]!, angles[i]!, i, 0, 0));
    }
    const subSectors = new ArrayList<DoomBspLeaf>();
    subSectors.add(new DoomBspLeaf(3, 0));
    subSectors.add(new DoomBspLeaf(3, 3));
    const nodes = new ArrayList<DoomBspNode>();
    nodes.add(
        new DoomBspNode(
            new Vector2Di(64, 0),
            new Vector2Di(0, 128),
            new Bounds2Di(new Vector2Di(64, 0), new Vector2Di(128, 128)),
            new Bounds2Di(new Vector2Di(0, 0), new Vector2Di(64, 128)),
            0 | DoomBspNode.LEAF_FLAG,
            1 | DoomBspNode.LEAF_FLAG,
        ),
    );
    return new DoomMap(
        "TEST",
        new DoomSkyBackground("F_SKY1", "SKY1"),
        vertices,
        sectors,
        sides,
        lines,
        segs,
        subSectors,
        nodes,
        new DoomLineBlockGrid(new ArrayList<number>()),
        new DoomSectorSightTable(1, new ArrayList<number>()),
    );
}
