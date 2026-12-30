// Translation of cpp/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomMapTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectTrue } from "../../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Bounds2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { DoomBspLeaf } from "vsdk/toolkit/environment/geometry/doom/DoomBspLeaf.js";
import { DoomBspLineSegment } from "vsdk/toolkit/environment/geometry/doom/DoomBspLineSegment.js";
import { DoomBspNode } from "vsdk/toolkit/environment/geometry/doom/DoomBspNode.js";
import { DoomLine } from "vsdk/toolkit/environment/geometry/doom/DoomLine.js";
import { DoomLineSideIndex } from "vsdk/toolkit/environment/geometry/doom/DoomLineSideIndex.js";
import { DoomLineBlockGrid } from "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.js";
import { DoomLineSide } from "vsdk/toolkit/environment/geometry/doom/DoomLineSide.js";
import { DoomMap } from "vsdk/toolkit/environment/geometry/doom/DoomMap.js";
import { DoomSector } from "vsdk/toolkit/environment/geometry/doom/DoomSector.js";
import { DoomSectorReachRejectionTable } from "vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTable.js";
import { DoomSkyBackground } from "vsdk/toolkit/environment/geometry/doom/DoomSkyBackground.js";
import { splitLines } from "./DoomBspLeafTestFixtures.js";
import { twoRooms } from "./DoomMapTestRooms.js";

/**
The tests of DoomMap, with the rooms of DoomMapTestRooms. The C++ `operator==` of Vector2Di is its `equals`.
*/
describe("DoomMapTest", () => {
    it("TheLeafOfALineSegmentIsTheOneWhoseRangeHasIt", () => {
        // Arrange
        const map = splitLines();

        // Action and assert
        expectEq(0, map.getLineSegmentLeaf(0));
        expectEq(0, map.getLineSegmentLeaf(2));
        expectEq(1, map.getLineSegmentLeaf(3));
        expectEq(1, map.getLineSegmentLeaf(5));
        expectEq(-1, map.getLineSegmentLeaf(6));
    });

    it("TheLineSegmentOfASideAtAPointIsTheOneThatHoldsItsProjection", () => {
        // Arrange
        const split = splitLines();
        const rooms = twoRooms();

        // Action and assert: the halves of the line 0, a point beyond its end, the two sides of a line, and no seg
        expectEq(5, split.findLineSegment(0, 0, 20.0, 120.0));
        expectEq(0, split.findLineSegment(0, 0, 100.0, 120.0));
        expectEq(0, split.findLineSegment(0, 0, 140.0, 128.0));
        expectEq(3, split.findLineSegment(2, 0, 10.0, 4.0));
        expectEq(0, rooms.findLineSegment(0, 0, 70.0, 64.0));
        expectEq(1, rooms.findLineSegment(0, 1, 60.0, 64.0));
        expectEq(-1, split.findLineSegment(0, 1, 20.0, 120.0));
    });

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
        expectEq(map.getSectorReachRejectionTable().getSectorCount(), 2);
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
        lines.add(new DoomLine(0, 1, 1, 0, 0, 0, DoomLineSideIndex.NO_SIDE.getIndex()));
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
            new DoomSectorReachRejectionTable(),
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
            new DoomSectorReachRejectionTable(),
        );

        // Assert
        expectEq(map.leafAt(new Vector2Di(1000, -1000)), 0);
    });

    it("VertexBoundsHoldAllTheVertices", () => {
        // Action
        const bounds = twoRooms().calculateVertexBounds();

        // Assert
        expectTrue(bounds.equals(new Bounds2Di(new Vector2Di(0, 0), new Vector2Di(128, 128))));
    });

    it("VertexBoundsWithoutVertices", () => {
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
            new DoomSectorReachRejectionTable(),
        );

        // Assert
        expectTrue(map.calculateVertexBounds().equals(new Bounds2Di()));
    });
});
