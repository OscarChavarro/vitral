// Port of java/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomBspLeafTestFixtures.java
import { ArrayList } from "java/util/ArrayList.js";
import { Bounds2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { DoomBspLeaf } from "vsdk/toolkit/environment/geometry/doom/DoomBspLeaf.js";
import { DoomBspLineSegment } from "vsdk/toolkit/environment/geometry/doom/DoomBspLineSegment.js";
import { DoomBspNode } from "vsdk/toolkit/environment/geometry/doom/DoomBspNode.js";
import { DoomLine } from "vsdk/toolkit/environment/geometry/doom/DoomLine.js";
import { DoomLineBlockGrid } from "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.js";
import { DoomLineSide } from "vsdk/toolkit/environment/geometry/doom/DoomLineSide.js";
import { DoomLineSideIndex } from "vsdk/toolkit/environment/geometry/doom/DoomLineSideIndex.js";
import { DoomMap } from "vsdk/toolkit/environment/geometry/doom/DoomMap.js";
import { DoomSector } from "vsdk/toolkit/environment/geometry/doom/DoomSector.js";
import { DoomSectorReachRejectionTable } from "vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTable.js";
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
        new DoomSectorReachRejectionTable(1, new ArrayList<number>()),
    );
}

/**
The room of splitRoom with four lines, one per wall, so that the node cuts the top line (0, from (0, 128) to (128, 128))
and the bottom line (2, from (128, 0) to (0, 0)) in two line segments each: the leaf 0 (x > 64) has the segs 0 (the
right half of the line 0, offset 64), 1 (the line 1) and 2 (the first half of the line 2), and the leaf 1 the segs 3
(the second half of the line 2, offset 64), 4 (the line 3) and 5 (the left half of the line 0).
*/
export function splitLines(): DoomMap {
    const room = splitRoom();
    const none = DoomLineSideIndex.NO_SIDE.getIndex();
    const lines = new ArrayList<DoomLine>();
    lines.add(new DoomLine(5, 3, 1, 0, 0, 0, none));
    lines.add(new DoomLine(3, 2, 1, 0, 0, 0, none));
    lines.add(new DoomLine(2, 0, 1, 0, 0, 0, none));
    lines.add(new DoomLine(0, 5, 1, 0, 0, 0, none));
    const segs = new ArrayList<DoomBspLineSegment>();
    segs.add(new DoomBspLineSegment(4, 3, 0, 0, 0, 64));
    segs.add(new DoomBspLineSegment(3, 2, -0x4000, 1, 0, 0));
    segs.add(new DoomBspLineSegment(2, 1, -0x8000, 2, 0, 0));
    segs.add(new DoomBspLineSegment(1, 0, -0x8000, 2, 0, 64));
    segs.add(new DoomBspLineSegment(0, 5, 0x4000, 3, 0, 0));
    segs.add(new DoomBspLineSegment(5, 4, 0, 0, 0, 0));
    return new DoomMap(
        "TEST",
        new DoomSkyBackground("F_SKY1", "SKY1"),
        room.getVertices(),
        room.getSectors(),
        room.getLineSides(),
        lines,
        segs,
        room.getLeaves(),
        room.getNodes(),
        new DoomLineBlockGrid(new ArrayList<number>()),
        new DoomSectorReachRejectionTable(1, new ArrayList<number>()),
    );
}
