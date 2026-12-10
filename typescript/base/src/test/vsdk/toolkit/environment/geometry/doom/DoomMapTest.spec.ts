// Translation of cpp/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomMapTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectTrue } from "../../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Bounds2Di } from "vsdk/toolkit/common/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "vsdk/toolkit/common/linealAlgebra/Vector2Di.js";
import { DoomBspLeaf } from "vsdk/toolkit/environment/geometry/doom/DoomBspLeaf.js";
import { DoomBspLineSegment } from "vsdk/toolkit/environment/geometry/doom/DoomBspLineSegment.js";
import { DoomBspNode } from "vsdk/toolkit/environment/geometry/doom/DoomBspNode.js";
import { DoomLine } from "vsdk/toolkit/environment/geometry/doom/DoomLine.js";
import { DoomLineBlockGrid } from "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.js";
import { DoomLineSide } from "vsdk/toolkit/environment/geometry/doom/DoomLineSide.js";
import { DoomMap } from "vsdk/toolkit/environment/geometry/doom/DoomMap.js";
import { DoomSector } from "vsdk/toolkit/environment/geometry/doom/DoomSector.js";
import { DoomSectorSightTable } from "vsdk/toolkit/environment/geometry/doom/DoomSectorSightTable.js";
import { DoomSkyBackground } from "vsdk/toolkit/environment/geometry/doom/DoomSkyBackground.js";

/**
The tests of DoomMap, with their helpers. The C++ `operator==` of Vector2Di is its `equals`.
*/
describe("DoomMapTest", () => {
    /**
    Two square rooms side by side, joined by a two-sided line at x = 64:
    5 ------- 4 ------- 3
    |  left   |  right  |
    | sector 0| sector 1|
    0 ------- 1 ------- 2
    The middle line goes from vertex 1 up to vertex 4, so its front (right)
    side faces the right room. The BSP has one node, the middle line.
    */
    const twoRooms = (): DoomMap => {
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
            new DoomSectorSightTable(2, rejectBytes),
        );
    };

    it("KeepsTheLists", () => {
        // Action
        const map = twoRooms();

        // Assert
        expectEq(map.getName(), "E1M1");
        expectEq(map.getSkyBackground().getTexture(), "SKY1");
        expectEq(map.getVertices().size(), 6);
        expectTrue(map.getVertices().get(3).equals(new Vector2Di(128, 128)));
        expectEq(map.getSectors().get(1).getFloorHeight(), -16);
        expectEq(map.getSectors().get(1).getFloorFlat(), "NUKAGE1");
        expectEq(map.getSectors().get(1).getTag(), 3);
        expectTrue(map.getLineSides().get(1).getTextureOffset().equals(new Vector2Di(8, -4)));
        expectEq(map.getLineSides().get(0).getLowerTexture(), "STEP1");
        expectEq(map.getLines().get(0).getBackSide(), 1);
        expectEq(map.getLineSegments().get(1).getAngle(), -0x4000);
        expectEq(map.getLeaves().get(1).getFirstLineSegment(), 1);
        expectEq(map.getNodes().size(), 1);
        expectEq(map.getLineBlockGrid().getColumns(), 1);
        expectEq(map.getSectorSightTable().getSectorCount(), 2);
    });

    it("SectorsOfSegsAndSubSectors", () => {
        // Arrange
        const map = twoRooms();

        // Assert: seg 0 runs along the front side, seg 1 along the back side
        expectEq(map.getLineSegmentFrontSector(0), 1);
        expectEq(map.getLineSegmentBackSector(0), 0);
        expectEq(map.getLineSegmentFrontSector(1), 0);
        expectEq(map.getLineSegmentBackSector(1), 1);
        expectEq(map.getLeafSector(0), 1);
        expectEq(map.getLeafSector(1), 0);
    });

    it("OneSidedLineHasNoBackSector", () => {
        // Arrange
        const sides = new ArrayList<DoomLineSide>();
        sides.add(new DoomLineSide(new Vector2Di(), "-", "-", "STARTAN3", 0));
        const lines = new ArrayList<DoomLine>();
        lines.add(new DoomLine(0, 1, 1, 0, 0, 0, DoomLine.NO_SIDE));
        const segs = new ArrayList<DoomBspLineSegment>();
        segs.add(new DoomBspLineSegment(0, 1, 0, 0, 0, 0));
        const map = new DoomMap(
            "MAP01",
            new DoomSkyBackground(),
            new ArrayList<Vector2Di>(),
            new ArrayList<DoomSector>(),
            sides,
            lines,
            segs,
            new ArrayList<DoomBspLeaf>(),
            new ArrayList<DoomBspNode>(),
            new DoomLineBlockGrid(),
            new DoomSectorSightTable(),
        );

        // Assert
        expectEq(map.getLineSegmentFrontSector(0), 0);
        expectEq(map.getLineSegmentBackSector(0), DoomMap.NO_SECTOR);
    });

    it("SubSectorAtWalksTheBsp", () => {
        // Arrange
        const map = twoRooms();

        // Assert
        expectEq(map.leafAt(new Vector2Di(100, 50)), 0);
        expectEq(map.leafAt(new Vector2Di(10, 50)), 1);
        expectEq(map.leafAt(new Vector2Di(64, 50)), 1);
    });

    it("SubSectorAtWithoutNodes", () => {
        // Arrange
        const map = new DoomMap(
            "MAP01",
            new DoomSkyBackground(),
            new ArrayList<Vector2Di>(),
            new ArrayList<DoomSector>(),
            new ArrayList<DoomLineSide>(),
            new ArrayList<DoomLine>(),
            new ArrayList<DoomBspLineSegment>(),
            new ArrayList<DoomBspLeaf>(),
            new ArrayList<DoomBspNode>(),
            new DoomLineBlockGrid(),
            new DoomSectorSightTable(),
        );

        // Assert
        expectEq(map.leafAt(new Vector2Di(1000, -1000)), 0);
    });
});
