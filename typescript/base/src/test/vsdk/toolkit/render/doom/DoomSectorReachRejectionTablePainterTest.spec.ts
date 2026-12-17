// Port of java/base/src/test/vsdk/toolkit/render/doom/DoomSectorReachRejectionTablePainterTest.java
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { DoomSectorReachRejectionTable } from "vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTable.js";
import { DoomSectorReachRejectionTablePainter } from "vsdk/toolkit/render/doom/DoomSectorReachRejectionTablePainter.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";

// The matrices of 3 sectors, seen at the scale 10 in a view of 30 x 30 pixels centered on the matrix, which fills it.

/** 3 sectors, 9 bits: the pairs (0, 1) and (2, 0) rejected */
function table(): DoomSectorReachRejectionTable {
    const bytes = new ArrayList<number>();
    bytes.add(0x42);
    bytes.add(0x00);
    return new DoomSectorReachRejectionTable(3, bytes);
}

function paint(reject: DoomSectorReachRejectionTable, from: number, to: number): Gizmo2DDrawList.Primitive[] {
    const list = new Gizmo2DDrawList();
    DoomSectorReachRejectionTablePainter.paintTable(list, reject, from, to, 1.5, 1.5, 10.0, 30, 30);
    return list.getPrimitivesInDrawingOrder();
}

function ofKind(primitives: Gizmo2DDrawList.Primitive[], kind: Gizmo2DDrawList.Kind): Gizmo2DDrawList.Primitive[] {
    return primitives.filter((primitive) => primitive.getKind() === kind);
}

describe("DoomSectorReachRejectionTablePainterTest", () => {
    it("given_table_when_cellsColored_then_eachKindOfCellHasItsColor", () => {
        // Arrange
        const reject = table();

        // Action
        const rejected = DoomSectorReachRejectionTablePainter.getCellColor(reject, 0, 1);
        const checked = DoomSectorReachRejectionTablePainter.getCellColor(reject, 1, 0);
        const diagonal = DoomSectorReachRejectionTablePainter.getCellColor(reject, 2, 2);

        // Assert
        expect(DoomSectorReachRejectionTablePainter.getCellColor(reject, 2, 0)).toBe(rejected);
        expect(DoomSectorReachRejectionTablePainter.getCellColor(reject, 0, 2)).toBe(checked);
        expect(DoomSectorReachRejectionTablePainter.getCellColor(reject, 0, 0)).toBe(diagonal);
        expect(rejected).not.toBe(checked);
        expect(diagonal).not.toBe(checked);
    });

    it("given_shortLump_when_cellColored_then_aMissingBitHasItsOwnColor", () => {
        // Arrange: 3 sectors need 2 bytes; the lump has 1, so the pair (2, 2) and beyond are missing
        const bytes = new ArrayList<number>();
        bytes.add(0x00);
        const reject = new DoomSectorReachRejectionTable(3, bytes);

        // Action
        const missing = DoomSectorReachRejectionTablePainter.getCellColor(reject, 2, 1);

        // Assert: (2, 1) is the bit 7, in the lump; (2, 2) is on the diagonal
        expect(missing).toBe(DoomSectorReachRejectionTablePainter.getCellColor(reject, 0, 1));
        bytes.clear();
        const empty = new DoomSectorReachRejectionTable(3, bytes);
        const color = DoomSectorReachRejectionTablePainter.getCellColor(empty, 2, 1);
        expect(color).not.toBe(DoomSectorReachRejectionTablePainter.getCellColor(reject, 0, 1));
        expect(color).not.toBe(DoomSectorReachRejectionTablePainter.getCellColor(reject, 0, 0));
    });

    it("given_table_when_painted_then_cellsOfTheSameColorSideBySideAreOneRectangle", () => {
        // Action
        const polygons = ofKind(paint(table(), -1, -1), Gizmo2DDrawList.Kind.POLYGON);

        // Assert: the frame, then row 0 (diagonal, rejected, checked), row 1 (checked, diagonal, checked) and row 2
        // (rejected, checked, diagonal): no two neighbors share a color
        expect(polygons).toHaveLength(1 + 9);
        expect(polygons[0]!.getX(0)).toBeCloseTo(-1.0, 9);

        // Action: a matrix without bits set
        const bytes = new ArrayList<number>();
        bytes.add(0x00);
        bytes.add(0x00);
        const plain = ofKind(paint(new DoomSectorReachRejectionTable(3, bytes), -1, -1), Gizmo2DDrawList.Kind.POLYGON);

        // Assert: row 0 is the diagonal and two checked cells as one, row 1 three cells, row 2 two checked as one
        expect(plain).toHaveLength(1 + 2 + 3 + 2);
    });

    it("given_selectedCell_when_painted_then_itIsFramedInYellowOverBlack", () => {
        // Action
        const lines = ofKind(paint(table(), 0, 2), Gizmo2DDrawList.Kind.LINE);

        // Assert: the grid (2 columns and 2 rows) and the two frames, the yellow one last
        expect(lines).toHaveLength(4 + 8);
        const top = lines[lines.length - 4]!;
        expect(top.getColor().getR()).toBeCloseTo(1.0, 9);
        expect(top.getColor().getG()).toBeCloseTo(1.0, 9);
        expect(top.getColor().getB()).toBeCloseTo(0.0, 9);
        expect(top.getX(0)).toBeCloseTo(20.0, 9);
        expect(top.getY(0)).toBeCloseTo(0.0, 9);
        expect(top.getX(1)).toBeCloseTo(30.0, 9);
    });

    it("given_points_when_picked_then_onlyCellsOutOfTheDiagonalAreFound", () => {
        // Arrange
        const reject = table();
        const none = DoomSectorReachRejectionTablePainter.NO_CELL;

        // Action and assert: the cell (from, to) is at the column to and the row from
        expect(DoomSectorReachRejectionTablePainter.pickCell(reject, 1.5, 0.5)).toBe(1);
        expect(DoomSectorReachRejectionTablePainter.pickCell(reject, 0.2, 2.9)).toBe(6);
        expect(DoomSectorReachRejectionTablePainter.pickCell(reject, 1.5, 1.5)).toBe(none);
        expect(DoomSectorReachRejectionTablePainter.pickCell(reject, -0.1, 0.5)).toBe(none);
        expect(DoomSectorReachRejectionTablePainter.pickCell(reject, 3.0, 0.5)).toBe(none);
    });

    it("given_pixel_when_toDrawing_then_itIsThePointOfTheMatrixUnderIt", () => {
        // Action
        const point = DoomSectorReachRejectionTablePainter.toDrawing(25.0, 5.0, 1.5, 1.5, 10.0, 30, 30);

        // Assert
        expect(point[0]).toBeCloseTo(2.5, 9);
        expect(point[1]).toBeCloseTo(0.5, 9);
    });

    it("given_scales_when_indexStepFound_then_itIsTheSmallestRoundStepThatLeavesRoom", () => {
        // Action and assert
        expect(DoomSectorReachRejectionTablePainter.getIndexStep(20.0, 15.0)).toBe(1);
        expect(DoomSectorReachRejectionTablePainter.getIndexStep(10.0, 15.0)).toBe(2);
        expect(DoomSectorReachRejectionTablePainter.getIndexStep(1.0, 15.0)).toBe(20);
        expect(DoomSectorReachRejectionTablePainter.getIndexStep(0.3, 14.0)).toBe(50);
    });
});
