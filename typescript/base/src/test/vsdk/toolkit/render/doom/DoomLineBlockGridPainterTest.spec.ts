// Port of java/base/src/test/vsdk/toolkit/render/doom/DoomLineBlockGridPainterTest.java
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Bounds2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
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
import { DoomViewerPlanView } from "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.js";
import { DoomLineBlockGridPainter } from "vsdk/toolkit/render/doom/DoomLineBlockGridPainter.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

// The BLOCKMAP of two rooms side by side, split by the two sided line 0 at x = 64, with the one sided line 1 along
// their floor: 2 x 1 blocks at (0, 0), the block 0 with the list at word 6 (its head, the lines 0 and 1) and the block
// 1 with the list at word 10 (its head and the line 1), seen in a plan view of 400 x 200 pixels where a map unit is a
// pixel.

function grid(): DoomLineBlockGrid {
    const words = new ArrayList<number>();
    for (const word of [0, 0, 2, 1, 6, 10, 0, 0, 1, -1, 0, 1, -1]) {
        words.add(word);
    }
    return new DoomLineBlockGrid(words);
}

function twoRooms(): DoomMap {
    const vertices = new ArrayList<Vector2Di>();
    vertices.add(new Vector2Di(0, 0));
    vertices.add(new Vector2Di(64, 0));
    vertices.add(new Vector2Di(128, 0));
    vertices.add(new Vector2Di(128, 128));
    vertices.add(new Vector2Di(64, 128));
    vertices.add(new Vector2Di(0, 128));
    const sectors = new ArrayList<DoomSector>();
    sectors.add(new DoomSector(0, 128, "FLOOR4_8", "CEIL3_5", 160, 0, 0));
    sectors.add(new DoomSector(-16, 96, "NUKAGE1", "CEIL3_5", 255, 0, 0));
    const sides = new ArrayList<DoomLineSide>();
    sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "-", "-", 1));
    sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "-", "-", 0));
    sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "-", "STARTAN3", 0));
    const lines = new ArrayList<DoomLine>();
    lines.add(new DoomLine(1, 4, 4, 0, 0, 0, 1));
    lines.add(new DoomLine(0, 1, 1, 0, 0, 2, DoomLineSideIndex.NO_SIDE.getIndex()));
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
        grid(),
        new DoomSectorReachRejectionTable(2, new ArrayList<number>()),
    );
}

function planCamera(): Camera {
    const camera = new Camera();
    camera.updateViewportResize(400, 200);
    const half = 100.0 * DoomViewerPlanView.FILL;
    DoomViewerPlanView.frame(camera, new Vector3Dd(-half, -half, 0), new Vector3Dd(half, half, 128));
    camera.updateVectors();
    return camera;
}

function integers(...values: number[]): ArrayList<number> {
    const list = new ArrayList<number>();
    for (const value of values) {
        list.add(value);
    }
    return list;
}

function expectColor(primitive: Gizmo3DDrawList.Primitive, r: number, g: number, b: number): void {
    const color = primitive.getColor(0);
    expect(color.getR()).toBeCloseTo(r, 6);
    expect(color.getG()).toBeCloseTo(g, 6);
    expect(color.getB()).toBeCloseTo(b, 6);
}

describe("DoomLineBlockGridPainterTest", () => {
    it("given_selections_when_blocksAsked_then_theyAreEveryBlockOneBlockOrThoseOfTheList", () => {
        // Arrange
        const blockMap = grid();

        // Assert
        expect(DoomLineBlockGridPainter.getSelectedBlocks(blockMap, -1, -1).toArray()).toEqual([0, 1]);
        expect(DoomLineBlockGridPainter.getSelectedBlocks(blockMap, 1, -1).toArray()).toEqual([1]);
        expect(DoomLineBlockGridPainter.getSelectedBlocks(blockMap, 5, -1).toArray()).toEqual([]);
        expect(DoomLineBlockGridPainter.getSelectedBlocks(blockMap, -1, 0).toArray()).toEqual([0]);
    });

    it("given_wordsOfAList_when_lineAsked_then_itIsTheWordOrNoneForTheEnd", () => {
        // Arrange
        const blockMap = grid();

        // Assert
        expect(DoomLineBlockGridPainter.getSelectedLine(blockMap, 0, 0)).toBe(0);
        expect(DoomLineBlockGridPainter.getSelectedLine(blockMap, 0, 2)).toBe(1);
        expect(DoomLineBlockGridPainter.getSelectedLine(blockMap, 0, 3)).toBe(-1);
        expect(DoomLineBlockGridPainter.getSelectedLine(blockMap, 0, -1)).toBe(-1);
        expect(DoomLineBlockGridPainter.isOneSided(twoRooms(), 0)).toBe(false);
        expect(DoomLineBlockGridPainter.isOneSided(twoRooms(), 1)).toBe(true);
    });

    it("given_wholeGrid_when_hudRowsMade_then_theySayItsSizeItsBoxAndTheColors", () => {
        // Action
        const rows = DoomLineBlockGridPainter.getHudRows(grid(), twoRooms(), -1, -1, -1);

        // Assert
        expect(rows.toArray()).toEqual([
            "Block map: 2 x 1 blocks of 128 x 128",
            "from (0, 0) to (256, 128), 2 lists",
            "yellow: two sided lines",
            "red: one sided lines, which stop every body",
        ]);
    });

    it("given_offsetOfABlock_when_hudRowsMade_then_theySayTheBlockItsListAndItsLines", () => {
        // Action
        const rows = DoomLineBlockGridPainter.getHudRows(grid(), twoRooms(), 1, -1, -1);

        // Assert
        expect(rows.toArray()).toEqual([
            "Block 1: column 1, row 0, (128, 0) to (256, 128), offset 10",
            "list 1",
            "head 0: the engine checks the line 0 too",
            "one sided: 1",
        ]);
    });

    it("given_wordsOfAList_when_hudRowsMade_then_theLastRowSaysWhatTheWordIs", () => {
        // Action
        const head = DoomLineBlockGridPainter.getHudRows(grid(), twoRooms(), -1, 0, 0);
        const line = DoomLineBlockGridPainter.getHudRows(grid(), twoRooms(), -1, 0, 1);
        const end = DoomLineBlockGridPainter.getHudRows(grid(), twoRooms(), -1, 0, 3);

        // Assert
        expect(head.toArray()).toEqual([
            "List 0: block 0",
            "Block 0: column 0, row 0, (0, 0) to (128, 128), offset 6",
            "head 0: the engine checks the line 0 too",
            "one sided: 1",
            "two sided: 0",
            "word 0: 0, the head of the list, read as the line 0",
        ]);
        expect(line.get(line.size() - 1)).toBe("word 1: line 0");
        expect(end.get(end.size() - 1)).toBe("word 3: -1, the end of the list");
    });

    it("given_grid_when_painted_then_grayLinesBetweenBlocksAndAWhiteBorderWithTheOrigin", () => {
        // Arrange
        const list = new Gizmo3DDrawList();

        // Action
        DoomLineBlockGridPainter.paintGrid(list, grid(), 128.0, planCamera());

        // Assert: one line between the two columns; four sides and the square of the origin
        expect(list.getPrimitives()).toHaveLength(2);
        expect(list.getPrimitives()[0]!.getNumberOfVertices()).toBe(6);
        expect(list.getPrimitives()[1]!.getNumberOfVertices()).toBe(4 * 6 + 6);
        expectColor(list.getPrimitives()[0]!, 0.55, 0.55, 0.55);
        expectColor(list.getPrimitives()[1]!, 1.0, 1.0, 1.0);
        expect(Math.abs(list.getPrimitives()[0]!.getVertex(0).x() - 128.0)).toBeLessThanOrEqual(
            DoomLineBlockGridPainter.GRID_WIDTH,
        );
    });

    it("given_block_when_painted_then_aVeilAndAFrameOfCyan", () => {
        // Arrange
        const list = new Gizmo3DDrawList();

        // Action
        DoomLineBlockGridPainter.paintBlocks(list, grid(), integers(1), 128.0, planCamera());

        // Assert
        expect(list.getPrimitives()).toHaveLength(2);
        expect(list.getPrimitives()[0]!.getNumberOfVertices()).toBe(6);
        expect(list.getPrimitives()[0]!.getOpacity()).toBeCloseTo(DoomLineBlockGridPainter.BLOCK_VEIL_OPACITY, 6);
        expect(list.getPrimitives()[1]!.getNumberOfVertices()).toBe(4 * 6);
        expectColor(list.getPrimitives()[1]!, 0.0, 1.0, 1.0);
    });

    it("given_lines_when_painted_then_yellowTwoSidedRedOneSidedAndWhiteTheSelected", () => {
        // Arrange
        const all = new Gizmo3DDrawList();
        const selected = new Gizmo3DDrawList();

        // Action
        DoomLineBlockGridPainter.paintLines(
            all,
            twoRooms(),
            integers(0, 1, 7),
            -1,
            DoomLineBlockGridPainter.LINE_WIDTH,
            128.0,
            planCamera(),
        );
        DoomLineBlockGridPainter.paintLines(
            selected,
            twoRooms(),
            integers(0, 1),
            1,
            DoomLineBlockGridPainter.BLOCK_LINE_WIDTH,
            128.0,
            planCamera(),
        );

        // Assert: the line 7 is not a line of the map
        expect(all.getPrimitives()).toHaveLength(2);
        expectColor(all.getPrimitives()[0]!, 1.0, 1.0, 0.0);
        expectColor(all.getPrimitives()[1]!, 1.0, 0.3, 0.25);
        expect(selected.getPrimitives()).toHaveLength(2);
        expectColor(selected.getPrimitives()[0]!, 1.0, 1.0, 0.0);
        expectColor(selected.getPrimitives()[1]!, 1.0, 1.0, 1.0);
    });
});
