// Port of java/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumnTest.java
import { describe, expect, it } from "vitest";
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
import { DoomMapVertexColumn } from "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.js";

describe("DoomMapVertexColumnTest", () => {
    // The two rooms of DoomMapTest: the left one goes from 0 to 128 and the right one from -16 to 96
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

    it("given_vertexBetweenTwoSectors_when_columnsMade_then_heightsOfBothInOrder", () => {
        // Arrange
        const map = twoRooms();

        // Action
        const columns = DoomMapVertexColumn.columnsOf(map);

        // Assert
        const column = columns.get(4);
        expect(columns.size()).toBe(6);
        expect(column.getIndex()).toBe(4);
        expect(column.getPosition().equals(new Vector2Di(64, 128))).toBe(true);
        expect(column.getHeightCount()).toBe(4);
        expect(column.getLowest()).toBe(-16);
        expect(column.getHeight(1)).toBe(0);
        expect(column.getHeight(2)).toBe(96);
        expect(column.getHighest()).toBe(128);
    });

    it("given_vertexWithoutSegments_when_columnsMade_then_heightsOfItsSector", () => {
        // Arrange
        const map = twoRooms();

        // Action
        const column = DoomMapVertexColumn.columnsOf(map).get(3);

        // Assert
        expect(column.getHeightCount()).toBe(2);
        expect(column.getLowest()).toBe(-16);
        expect(column.getHighest()).toBe(96);
    });

    it("given_repeatedHeights_when_made_then_eachHeightOnce", () => {
        // Arrange
        const heights = new ArrayList<number>();
        heights.add(72);
        heights.add(-8);
        heights.add(72);

        // Action
        const column = new DoomMapVertexColumn(0, new Vector2Di(1, 2), heights);

        // Assert
        expect(column.getHeightCount()).toBe(2);
        expect(column.getLowest()).toBe(-8);
        expect(column.getHighest()).toBe(72);
    });
});
