import { ArrayList } from "java/util/ArrayList.js";
import { Bounds2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { DoomBspLeaf } from "vsdk/toolkit/environment/geometry/doom/DoomBspLeaf.js";
import { DoomBspLineSegment } from "vsdk/toolkit/environment/geometry/doom/DoomBspLineSegment.js";
import { DoomBspNode } from "vsdk/toolkit/environment/geometry/doom/DoomBspNode.js";
import { DoomLine } from "vsdk/toolkit/environment/geometry/doom/DoomLine.js";
import { DoomLineBlockGrid } from "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.js";
import { DoomLineSide } from "vsdk/toolkit/environment/geometry/doom/DoomLineSide.js";
import { DoomMap } from "vsdk/toolkit/environment/geometry/doom/DoomMap.js";
import { DoomSector } from "vsdk/toolkit/environment/geometry/doom/DoomSector.js";
import { DoomSectorReachRejectionTable } from "vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTable.js";
import { DoomSkyBackground } from "vsdk/toolkit/environment/geometry/doom/DoomSkyBackground.js";

/**
The map of DoomMapTest, which other tests use too. Two square rooms side by side, joined by a two-sided line at x = 64:
the left one goes from 0 to 128 and the right one from -16 to 96.

    5 ------- 4 ------- 3
    |  left   |  right  |
    | sector 0| sector 1|
    0 ------- 1 ------- 2

The middle line goes from vertex 1 up to vertex 4, so its front (right)
side faces the right room. The BSP has one node, the middle line.
*/
export function twoRooms(): DoomMap {
    const vertices = new ArrayList<Vector2Di>();
    vertices.add(new Vector2Di(0, 0));
    vertices.add(new Vector2Di(64, 0));
    vertices.add(new Vector2Di(128, 0));
    vertices.add(new Vector2Di(128, 128));
    vertices.add(new Vector2Di(64, 128));
    vertices.add(new Vector2Di(0, 128));
    const sectors = new ArrayList<DoomSector>();
    sectors.add(new DoomSector(0, 128, "FLOOR4_8", "F_SKY1", 160, 0, 0));
    sectors.add(new DoomSector(-16, 96, "NUKAGE1", "CEIL3_5", 255, 7, 3));
    const sides = new ArrayList<DoomLineSide>();
    sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "STEP1", "-", 1));
    sides.add(new DoomLineSide(new Vector2Di(8, -4), "-", "-", "-", 0));
    const lines = new ArrayList<DoomLine>();
    lines.add(new DoomLine(1, 4, 4, 0, 0, 0, 1));
    const segs = new ArrayList<DoomBspLineSegment>();
    segs.add(new DoomBspLineSegment(1, 4, 0x4000, 0, 0, 0));
    segs.add(new DoomBspLineSegment(4, 1, -0x4000, 0, 1, 0));
    const subSectors = new ArrayList<DoomBspLeaf>();
    subSectors.add(new DoomBspLeaf(1, 0));
    subSectors.add(new DoomBspLeaf(1, 1));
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
    const blockWords = new ArrayList<number>();
    const words = [0, 0, 1, 1, 5, 0, 0, -1];
    for (let i = 0; i < 8; i++) {
        blockWords.add(words[i]!);
    }
    const rejectBytes = new ArrayList<number>();
    rejectBytes.add(0x06);
    return new DoomMap(
        "E1M1",
        new DoomSkyBackground("F_SKY1", "SKY1"),
        vertices,
        sectors,
        sides,
        lines,
        segs,
        subSectors,
        nodes,
        new DoomLineBlockGrid(blockWords),
        new DoomSectorReachRejectionTable(2, rejectBytes),
    );
}
