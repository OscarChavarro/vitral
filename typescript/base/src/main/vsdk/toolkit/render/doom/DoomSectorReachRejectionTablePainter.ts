import { ColorRgb } from "../../common/color/ColorRgb.js";
import type { DoomSectorReachRejectionTable } from "../../environment/geometry/doom/DoomSectorReachRejectionTable.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";

/**
Port of `vsdk.toolkit.render.doom.DoomSectorReachRejectionTablePainter`.

Presents the REJECT matrix of a map of the Doom engine
(DoomSectorReachRejectionTable) in a view of pixels: a square of N x N cells
for the N sectors of the map, one row for each sector where a monster is
(from) and one column for each sector of its target (to). In the drawing the
cell (from, to) is the square of one unit from (to, from) to
(to + 1, from + 1).

A set bit (the reach is rejected: the engine does not check the line of
sight) is red, a clear bit (the engine checks it) is pale green, a cell of
the diagonal (a sector and itself, which says nothing) is gray, and a cell
whose bit is not in a short lump is light gray. The cells of a row of the
same color side by side are one rectangle. Over them go thin white lines
between the cells when they are at least GRID_SIZE pixels wide, the indexes
of the rows at the left of the matrix and those of the columns over it, at a
step that leaves room between them (always those of the selected cell, in
orange), and the selected cell framed in yellow and black.

The view shows the drawing at a scale (pixels by unit of the drawing) with a
point of the drawing at its center, as DoomBspTreePainter does; what is out
of the view is left out. The backends that draw the list are those of
Gizmo2DDrawList (`WebGLGizmo2DDrawListRenderer`...).
*/
export class DoomSectorReachRejectionTablePainter {
    /** What pickCell gives for a point out of the matrix or on its diagonal */
    public static readonly NO_CELL = -1;
    /** The size of the font of the indexes, in pixels */
    public static readonly FONT_SIZE = 11;
    /** The smallest width of a cell, in pixels, with the lines between the cells */
    public static readonly GRID_SIZE = 6.0;
    /** The thickness of the frame of the selected cell, and its smallest side, in pixels */
    public static readonly SELECTION_WIDTH = 3.0;
    public static readonly SELECTION_SIZE = 10.0;
    /** The distance from the matrix to its indexes, in pixels */
    public static readonly LABEL_GAP = 4.0;
    private static readonly REJECTED_COLOR = new ColorRgb(0.78, 0.22, 0.2);
    private static readonly CHECKED_COLOR = new ColorRgb(0.82, 0.92, 0.8);
    private static readonly DIAGONAL_COLOR = new ColorRgb(0.45, 0.47, 0.5);
    private static readonly MISSING_COLOR = new ColorRgb(0.88, 0.88, 0.88);
    private static readonly GRID_COLOR = new ColorRgb(1.0, 1.0, 1.0);
    private static readonly FRAME_COLOR = new ColorRgb(0.25, 0.27, 0.3);
    private static readonly TEXT_COLOR = new ColorRgb(0.34, 0.38, 0.42);
    private static readonly SELECTED_TEXT_COLOR = new ColorRgb(0.8, 0.4, 0.0);
    private static readonly YELLOW = new ColorRgb(1.0, 1.0, 0.0);
    private static readonly BLACK = new ColorRgb(0.0, 0.0, 0.0);
    private static readonly STEPS = [1, 2, 5];

    private constructor() {}

    /**
    @param outRef list that receives the drawing, in pixels of the view from its upper left corner
    @param selectedFrom the row of the selected cell, or -1 for none
    @param selectedTo the column of the selected cell, or -1 for none
    @param centerX the point of the drawing at the center of the view
    @param scale pixels by unit of the drawing
    */
    /// BORROW: `outRef`: valid during the call
    public static paintTable(
        outRef: Gizmo2DDrawList,
        table: DoomSectorReachRejectionTable,
        selectedFrom: number,
        selectedTo: number,
        centerX: number,
        centerY: number,
        scale: number,
        viewWidth: number,
        viewHeight: number,
    ): void {
        const self = DoomSectorReachRejectionTablePainter;
        const count = table.getSectorCount();
        if (count <= 0) {
            return;
        }
        const left = self.toView(0.0, centerX, scale, viewWidth);
        const top = self.toView(0.0, centerY, scale, viewHeight);
        const firstColumn = Math.max(0, Math.floor(-left / scale));
        const lastColumn = Math.min(count - 1, Math.floor((viewWidth - left) / scale));
        const firstRow = Math.max(0, Math.floor(-top / scale));
        const lastRow = Math.min(count - 1, Math.floor((viewHeight - top) / scale));
        const side = count * scale;

        outRef.addOverlayRectangle(left - 1.0, top - 1.0, side + 2.0, side + 2.0, self.FRAME_COLOR);
        for (let row = firstRow; row <= lastRow; row++) {
            let start = firstColumn;
            while (start <= lastColumn) {
                const color = self.getCellColor(table, row, start);
                let end = start + 1;
                while (end <= lastColumn && self.getCellColor(table, row, end) === color) {
                    end++;
                }
                outRef.addOverlayRectangle(
                    left + start * scale,
                    top + row * scale,
                    (end - start) * scale,
                    scale,
                    color,
                );
                start = end;
            }
        }
        if (scale >= self.GRID_SIZE) {
            for (let column = firstColumn + 1; column <= lastColumn; column++) {
                const x = left + column * scale;
                outRef.addOverlayLine(x, top + firstRow * scale, x, top + (lastRow + 1) * scale, self.GRID_COLOR, 1.0);
            }
            for (let row = firstRow + 1; row <= lastRow; row++) {
                const y = top + row * scale;
                outRef.addOverlayLine(
                    left + firstColumn * scale,
                    y,
                    left + (lastColumn + 1) * scale,
                    y,
                    self.GRID_COLOR,
                    1.0,
                );
            }
        }
        self.paintIndexes(outRef, count, selectedFrom, selectedTo, left, top, scale, viewWidth, viewHeight);
        if (selectedFrom >= 0 && selectedTo >= 0 && selectedFrom < count && selectedTo < count) {
            const size = Math.max(scale, self.SELECTION_SIZE);
            const x = left + (selectedTo + 0.5) * scale - size / 2.0;
            const y = top + (selectedFrom + 0.5) * scale - size / 2.0;
            self.paintFrame(outRef, x, y, size, self.BLACK, self.SELECTION_WIDTH + 2.0);
            self.paintFrame(outRef, x, y, size, self.YELLOW, self.SELECTION_WIDTH);
        }
    }

    /**
    The color of a cell: REJECTED_COLOR, CHECKED_COLOR, DIAGONAL_COLOR or MISSING_COLOR
    @param from the row of the cell
    @param to the column of the cell
    */
    public static getCellColor(table: DoomSectorReachRejectionTable, from: number, to: number): ColorRgb {
        const self = DoomSectorReachRejectionTablePainter;
        if (from === to) {
            return self.DIAGONAL_COLOR;
        }
        if (!table.covers(from, to)) {
            return self.MISSING_COLOR;
        }
        return table.isRejected(from, to) ? self.REJECTED_COLOR : self.CHECKED_COLOR;
    }

    /**
    The cell of the matrix under a point of the drawing
    @return from * N + to for the N sectors of the table, or NO_CELL out of the matrix and on its diagonal
    */
    public static pickCell(table: DoomSectorReachRejectionTable, x: number, y: number): number {
        const count = table.getSectorCount();
        if (x < 0.0 || y < 0.0 || x >= count || y >= count) {
            return DoomSectorReachRejectionTablePainter.NO_CELL;
        }
        const to = Math.floor(x);
        const from = Math.floor(y);
        return from === to ? DoomSectorReachRejectionTablePainter.NO_CELL : from * count + to;
    }

    /**
    The point of the drawing under a pixel of the view: [x, y]
    */
    public static toDrawing(
        pixelX: number,
        pixelY: number,
        centerX: number,
        centerY: number,
        scale: number,
        viewWidth: number,
        viewHeight: number,
    ): number[] {
        return [centerX + (pixelX - viewWidth / 2.0) / scale, centerY + (pixelY - viewHeight / 2.0) / scale];
    }

    /**
    The distance between two indexes of the rows or of the columns that leaves room between them: 1, 2, 5, 10, 20...
    @param scale pixels by unit of the drawing
    @param room the pixels that an index needs
    */
    public static getIndexStep(scale: number, room: number): number {
        const steps = DoomSectorReachRejectionTablePainter.STEPS;
        let power = 1;
        while (power < Math.trunc(2147483647 / 10)) {
            for (const step of steps) {
                if (step * power * scale >= room) {
                    return step * power;
                }
            }
            power *= 10;
        }
        return power;
    }

    /// BORROW: `outRef`: valid during the call
    private static paintIndexes(
        outRef: Gizmo2DDrawList,
        count: number,
        selectedFrom: number,
        selectedTo: number,
        left: number,
        top: number,
        scale: number,
        viewWidth: number,
        viewHeight: number,
    ): void {
        const self = DoomSectorReachRejectionTablePainter;
        const digits = String(count - 1).length;
        const textWidth = 0.62 * self.FONT_SIZE * digits;
        const rowStep = self.getIndexStep(scale, 1.4 * self.FONT_SIZE);
        const columnStep = self.getIndexStep(scale, textWidth + 2.0 * self.LABEL_GAP);
        const rowX = left - self.LABEL_GAP - textWidth / 2.0;
        const columnY = top - self.LABEL_GAP - self.FONT_SIZE / 2.0;
        for (let row = 0; row < count; row += rowStep) {
            if (row !== selectedFrom) {
                self.paintIndex(outRef, row, rowX, top + (row + 0.5) * scale, self.TEXT_COLOR, viewWidth, viewHeight);
            }
        }
        for (let column = 0; column < count; column += columnStep) {
            if (column !== selectedTo) {
                self.paintIndex(
                    outRef,
                    column,
                    left + (column + 0.5) * scale,
                    columnY,
                    self.TEXT_COLOR,
                    viewWidth,
                    viewHeight,
                );
            }
        }
        if (selectedFrom >= 0 && selectedFrom < count) {
            self.paintIndex(
                outRef,
                selectedFrom,
                rowX,
                top + (selectedFrom + 0.5) * scale,
                self.SELECTED_TEXT_COLOR,
                viewWidth,
                viewHeight,
            );
        }
        if (selectedTo >= 0 && selectedTo < count) {
            self.paintIndex(
                outRef,
                selectedTo,
                left + (selectedTo + 0.5) * scale,
                columnY,
                self.SELECTED_TEXT_COLOR,
                viewWidth,
                viewHeight,
            );
        }
    }

    /// BORROW: `outRef`: valid during the call
    private static paintIndex(
        outRef: Gizmo2DDrawList,
        index: number,
        x: number,
        y: number,
        color: ColorRgb,
        viewWidth: number,
        viewHeight: number,
    ): void {
        const size = DoomSectorReachRejectionTablePainter.FONT_SIZE;
        if (x < -size * 4 || y < -size || x > viewWidth + size * 4 || y > viewHeight + size) {
            return;
        }
        outRef.addOverlayLabel(x, y, String(index), color, size, Gizmo2DDrawList.Alignment.CENTER);
    }

    /// BORROW: `outRef`: valid during the call
    private static paintFrame(
        outRef: Gizmo2DDrawList,
        x: number,
        y: number,
        size: number,
        color: ColorRgb,
        width: number,
    ): void {
        outRef.addOverlayLine(x, y, x + size, y, color, width);
        outRef.addOverlayLine(x + size, y, x + size, y + size, color, width);
        outRef.addOverlayLine(x + size, y + size, x, y + size, color, width);
        outRef.addOverlayLine(x, y + size, x, y, color, width);
    }

    private static toView(drawing: number, center: number, scale: number, viewSize: number): number {
        return (drawing - center) * scale + viewSize / 2.0;
    }
}
