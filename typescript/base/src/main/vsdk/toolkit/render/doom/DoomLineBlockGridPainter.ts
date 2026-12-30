import { ArrayList } from "../../../../java/util/ArrayList.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import type { Bounds2Di } from "../../mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Dd } from "../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Vector2Di } from "../../mathCore/linealAlgebra/Vector2Di.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Camera } from "../../environment/camera/Camera.js";
import { CameraRaySampler } from "../../environment/camera/CameraRaySampler.js";
import { DoomLineBlockGrid } from "../../environment/geometry/doom/DoomLineBlockGrid.js";
import { DoomMap } from "../../environment/geometry/doom/DoomMap.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { Gizmo3DDrawList } from "../gizmo/Gizmo3DDrawList.js";
import { DoomBspLeafPainter } from "./DoomBspLeafPainter.js";
import { DoomBspNodePainter } from "./DoomBspNodePainter.js";

/**
Port of `vsdk.toolkit.render.doom.DoomLineBlockGridPainter`.

Presents the BLOCKMAP of a map of the Doom engine (DoomLineBlockGrid) as a
figure of the XY plane at a height of the map:

- the grid: a thin gray line between its blocks, a white border, and a white
  square at its origin with `origin (x, y)` beside it;
- the selected blocks, filled with a veil of cyan and framed in cyan, with
  their numbers (`block 37`) inside their lower left corners;
- the lines of their lists (or of every list, for the whole grid): yellow the
  two sided ones and red the one sided ones, which stop every body, and white
  the line of a selected word; with their numbers beside their middles, when
  some blocks are selected.

Every part is made of triangles of the plane z = height, as wide in pixels at
any distance as its constant says (DoomBspNodePainter.addBand), added in that
order, so that a backend that draws them without the depth test, in their
order, puts each one over the ones before it.

The HUD (paintHud) writes the grid, or the selected blocks and their lists, in
the upper left corner of the view, under the name of the map, where the table
of a leaf goes (DoomBspLeafPainter).

The backends that draw the lists are the `DoomLineBlockGridRenderer`s of each
adapter (`WebGLDoomLineBlockGridRenderer`...).
*/
export class DoomLineBlockGridPainter {
    /** The thickness of the lines between the blocks and of the border of the grid, in pixels */
    public static readonly GRID_WIDTH = 1.0;
    public static readonly BORDER_WIDTH = 2.0;
    /** The thickness of the frame of a selected block, in pixels */
    public static readonly BLOCK_FRAME_WIDTH = 3.0;
    /** The opacity of the veil of a selected block */
    public static readonly BLOCK_VEIL_OPACITY = 0.25;
    /** The thickness of the lines of every list, and of the lines of the lists of the selected blocks, in pixels */
    public static readonly LINE_WIDTH = 2.0;
    public static readonly BLOCK_LINE_WIDTH = 5.0;
    /** The side of the square of the origin, in pixels */
    public static readonly ORIGIN_SIZE = 12.0;
    public static readonly FONT_SIZE = 18;
    /** The distance from a point to its words, in pixels */
    public static readonly LABEL_GAP = 6.0;
    /** The most numbers of lines in a row of the HUD */
    public static readonly NUMBERS_PER_ROW = 12;
    private static readonly GRAY = new ColorRgb(0.55, 0.55, 0.55);
    private static readonly WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static readonly CYAN = new ColorRgb(0.0, 1.0, 1.0);
    private static readonly YELLOW = new ColorRgb(1.0, 1.0, 0.0);
    private static readonly RED = new ColorRgb(1.0, 0.3, 0.25);

    private constructor() {}

    /**
    The blocks that a selection names: every block for the whole grid (both
    -1), one block for its offset, or the blocks that point to a list
    @param block the block of a selected offset, or -1
    @param list the index of a selected list (DoomLineBlockGrid.getListStarts), or -1
    */
    public static getSelectedBlocks(grid: DoomLineBlockGrid, block: number, list: number): ArrayList<number> {
        const blocks = new ArrayList<number>();
        if (list >= 0) {
            return grid.getBlocksOfList(list);
        }
        if (block >= 0) {
            if (block < grid.getBlockCount()) {
                blocks.add(block);
            }
            return blocks;
        }
        for (let i = 0; i < grid.getBlockCount(); i++) {
            blocks.add(i);
        }
        return blocks;
    }

    /**
    The line of a selected word of a list: the number that it holds, or -1
    for the LIST_END, a word out of the list or no word
    @param list the index of the list (DoomLineBlockGrid.getListStarts)
    @param word the index of the word in the list, from its head, or -1
    */
    public static getSelectedLine(grid: DoomLineBlockGrid, list: number, word: number): number {
        const starts = grid.getListStarts();
        if (list < 0 || list >= starts.size() || word < 0) {
            return -1;
        }
        const words = grid.getListWords(starts.get(list));
        return word < words.size() ? words.get(word) : -1;
    }

    /**
    Whether a line stops every body: it has no sector behind it, or none in
    front of it
    */
    public static isOneSided(map: DoomMap, line: number): boolean {
        return map.getLineSector(line, 0) === DoomMap.NO_SECTOR || map.getLineSector(line, 1) === DoomMap.NO_SECTOR;
    }

    /**
    Adds the lines between the blocks, the border and the square of the origin.
    @param outRef list that receives the triangles, in map units
    @param height the height of the plane of the figure, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call
    public static paintGrid(outRef: Gizmo3DDrawList, grid: DoomLineBlockGrid, height: number, cameraRef: Camera): void {
        const self = DoomLineBlockGridPainter;
        if (grid.getBlockCount() <= 0) {
            return;
        }
        const view = new CameraRaySampler(cameraRef);
        const near = cameraRef.getNearPlaneDistance();
        const bounds = grid.getBounds();
        const left = bounds.getMinimum().x();
        const bottom = bounds.getMinimum().y();
        const right = bounds.getMaximum().x();
        const top = bounds.getMaximum().y();
        const triangles = new ArrayList<Vector3Dd>();

        for (let column = 1; column < grid.getColumns(); column++) {
            const x = left + column * DoomLineBlockGrid.BLOCK_SIZE;
            DoomBspNodePainter.addBand(
                triangles,
                new Vector2Dd(x, bottom),
                new Vector2Dd(x, top),
                height,
                self.GRID_WIDTH,
                false,
                view,
                near,
            );
        }
        for (let row = 1; row < grid.getRows(); row++) {
            const y = bottom + row * DoomLineBlockGrid.BLOCK_SIZE;
            DoomBspNodePainter.addBand(
                triangles,
                new Vector2Dd(left, y),
                new Vector2Dd(right, y),
                height,
                self.GRID_WIDTH,
                false,
                view,
                near,
            );
        }
        self.addAll(outRef, triangles, self.GRAY, 1.0);

        self.addFrame(triangles, bounds, height, self.BORDER_WIDTH, view, near);
        const origin = new Vector2Dd(left, bottom);
        const half = (self.ORIGIN_SIZE / 2.0) * DoomBspNodePainter.unitsPerPixel(origin, height, view, near);
        self.addSquare(triangles, origin, half, height);
        self.addAll(outRef, triangles, self.WHITE, 1.0);
    }

    /**
    Adds the veil and the frame of some blocks.
    @param outRef list that receives the triangles, in map units
    @param height the height of the plane of the figure, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call
    public static paintBlocks(
        outRef: Gizmo3DDrawList,
        grid: DoomLineBlockGrid,
        blocks: ArrayList<number>,
        height: number,
        cameraRef: Camera,
    ): void {
        const self = DoomLineBlockGridPainter;
        const view = new CameraRaySampler(cameraRef);
        const near = cameraRef.getNearPlaneDistance();
        const triangles = new ArrayList<Vector3Dd>();
        for (let i = 0; i < blocks.size(); i++) {
            const bounds = grid.getBlockBounds(blocks.get(i));
            const minimum = new Vector2Dd(bounds.getMinimum().x(), bounds.getMinimum().y());
            const maximum = new Vector2Dd(bounds.getMaximum().x(), bounds.getMaximum().y());
            self.addQuadrilateral(
                triangles,
                height,
                minimum,
                new Vector2Dd(maximum.x(), minimum.y()),
                maximum,
                new Vector2Dd(minimum.x(), maximum.y()),
            );
        }
        self.addAll(outRef, triangles, self.CYAN, self.BLOCK_VEIL_OPACITY);
        for (let i = 0; i < blocks.size(); i++) {
            self.addFrame(triangles, grid.getBlockBounds(blocks.get(i)), height, self.BLOCK_FRAME_WIDTH, view, near);
        }
        self.addAll(outRef, triangles, self.CYAN, 1.0);
    }

    /**
    Adds lines of a map: the two sided ones in yellow, then the one sided ones
    in red, then the selected one in white; numbers that are not lines of the
    map are left out.
    @param outRef list that receives the triangles, in map units
    @param selectedLine the line drawn in white, or -1
    @param width the thickness of the lines, in pixels: LINE_WIDTH or BLOCK_LINE_WIDTH
    @param height the height of the plane of the figure, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call
    public static paintLines(
        outRef: Gizmo3DDrawList,
        map: DoomMap,
        lines: ArrayList<number>,
        selectedLine: number,
        width: number,
        height: number,
        cameraRef: Camera,
    ): void {
        const self = DoomLineBlockGridPainter;
        const view = new CameraRaySampler(cameraRef);
        const near = cameraRef.getNearPlaneDistance();
        const triangles = new ArrayList<Vector3Dd>();
        for (let pass = 0; pass < 2; pass++) {
            for (let i = 0; i < lines.size(); i++) {
                const line = lines.get(i);
                if (
                    line < map.getLines().size() &&
                    line !== selectedLine &&
                    self.isOneSided(map, line) === (pass === 1)
                ) {
                    self.addLine(triangles, map, line, height, width, view, near);
                }
            }
            self.addAll(outRef, triangles, pass === 0 ? self.YELLOW : self.RED, 1.0);
        }
        if (selectedLine >= 0 && selectedLine < map.getLines().size()) {
            self.addLine(triangles, map, selectedLine, height, width, view, near);
            self.addAll(outRef, triangles, self.WHITE, 1.0);
        }
    }

    /**
    Adds the words of the figure, or nothing for what is out of the view: `origin (x, y)` beside the square of the
    origin, the number of each selected block inside its lower left corner, and the number of each line beside its
    middle, of the color of the line.
    @param outRef list that receives the labels, in pixels of the viewport from its upper left corner
    @param blocks the selected blocks, none for the whole grid
    @param lines the lines whose numbers are written, none for no numbers
    @param selectedLine the line written in white, or -1
    @param height the height of the plane of the figure, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call
    public static paintLabels(
        outRef: Gizmo2DDrawList,
        grid: DoomLineBlockGrid,
        map: DoomMap,
        blocks: ArrayList<number>,
        lines: ArrayList<number>,
        selectedLine: number,
        height: number,
        cameraRef: Camera,
    ): void {
        const self = DoomLineBlockGridPainter;
        if (grid.getBlockCount() <= 0) {
            return;
        }
        const origin = grid.getOrigin();
        self.addLabel(
            outRef,
            origin.x(),
            origin.y(),
            height,
            cameraRef,
            "origin (" + String(origin.x()) + ", " + String(origin.y()) + ")",
            self.WHITE,
        );
        for (let i = 0; i < blocks.size(); i++) {
            const bounds = grid.getBlockBounds(blocks.get(i));
            self.addLabel(
                outRef,
                bounds.getMinimum().x(),
                bounds.getMinimum().y(),
                height,
                cameraRef,
                "block " + String(blocks.get(i)),
                self.CYAN,
            );
        }
        for (let i = 0; i < lines.size(); i++) {
            const line = lines.get(i);
            if (line >= map.getLines().size()) {
                continue;
            }
            const l = map.getLines().get(line);
            const start = map.getVertices().get(l.getStartVertex());
            const end = map.getVertices().get(l.getEndVertex());
            const color = line === selectedLine ? self.WHITE : self.isOneSided(map, line) ? self.RED : self.YELLOW;
            self.addLabel(
                outRef,
                (start.x() + end.x()) / 2.0,
                (start.y() + end.y()) / 2.0,
                height,
                cameraRef,
                String(line),
                color,
            );
        }
    }

    /**
    Writes the rows of getHudRows in the upper left corner of the view, each
    one of the color of what it says.
    */
    /// BORROW: `outRef`: valid during the call
    public static paintHud(
        outRef: Gizmo2DDrawList,
        grid: DoomLineBlockGrid,
        map: DoomMap,
        block: number,
        list: number,
        word: number,
    ): void {
        const rows = new ArrayList<string>();
        const colors = new ArrayList<ColorRgb>();
        DoomLineBlockGridPainter.addHudRows(rows, colors, grid, map, block, list, word);
        for (let i = 0; i < rows.size(); i++) {
            outRef.addOverlayLabel(
                DoomBspLeafPainter.HUD_MARGIN,
                DoomBspLeafPainter.HUD_TOP + (i + 1) * DoomBspLeafPainter.HUD_ROW_HEIGHT,
                rows.get(i),
                colors.get(i),
                DoomBspLeafPainter.HUD_FONT_SIZE,
                Gizmo2DDrawList.Alignment.LOWER_LEFT,
            );
        }
    }

    /**
    The rows of the HUD. For the whole grid (block and list -1): its size, its
    box and what the colors of the lines say. For a block or a list: the
    blocks, the list, its head, its one sided and two sided lines, and the
    selected word.
    @param block the block of a selected offset, or -1
    @param list the index of a selected list (DoomLineBlockGrid.getListStarts), or -1
    @param word the index of a selected word of the list, from its head, or -1
    */
    public static getHudRows(
        grid: DoomLineBlockGrid,
        map: DoomMap,
        block: number,
        list: number,
        word: number,
    ): ArrayList<string> {
        const rows = new ArrayList<string>();
        DoomLineBlockGridPainter.addHudRows(rows, new ArrayList<ColorRgb>(), grid, map, block, list, word);
        return rows;
    }

    /// BORROW: `rowsRef`, `colorsRef`: valid during the call
    private static addHudRows(
        rowsRef: ArrayList<string>,
        colorsRef: ArrayList<ColorRgb>,
        grid: DoomLineBlockGrid,
        map: DoomMap,
        block: number,
        list: number,
        word: number,
    ): void {
        const self = DoomLineBlockGridPainter;
        if (!grid.hasHeader()) {
            self.addRow(rowsRef, colorsRef, "Block map: no header, the lump is too short", self.GRAY);
            return;
        }
        if (block < 0 && list < 0) {
            const bounds = grid.getBounds();
            self.addRow(
                rowsRef,
                colorsRef,
                "Block map: " +
                    String(grid.getColumns()) +
                    " x " +
                    String(grid.getRows()) +
                    " blocks of " +
                    String(DoomLineBlockGrid.BLOCK_SIZE) +
                    " x " +
                    String(DoomLineBlockGrid.BLOCK_SIZE),
                self.WHITE,
            );
            self.addRow(
                rowsRef,
                colorsRef,
                "from " +
                    self.pointName(bounds.getMinimum()) +
                    " to " +
                    self.pointName(bounds.getMaximum()) +
                    ", " +
                    String(grid.getListStarts().size()) +
                    " lists",
                self.WHITE,
            );
            self.addRow(rowsRef, colorsRef, "yellow: two sided lines", self.YELLOW);
            self.addRow(rowsRef, colorsRef, "red: one sided lines, which stop every body", self.RED);
            return;
        }

        const blocks = self.getSelectedBlocks(grid, block, list);
        const shown =
            list >= 0 ? list : block < grid.getBlockCount() ? grid.getListIndexOf(grid.getListOffsetOf(block)) : -1;
        if (list >= 0) {
            self.addRow(
                rowsRef,
                colorsRef,
                "List " +
                    String(list) +
                    ": " +
                    (blocks.isEmpty()
                        ? "no block points to it"
                        : (blocks.size() === 1 ? "block " : "blocks ") + self.numbers(blocks, 0, blocks.size())),
                self.CYAN,
            );
        }
        for (let i = 0; i < blocks.size() && i < 2; i++) {
            const b = blocks.get(i);
            const bounds = grid.getBlockBounds(b);
            self.addRow(
                rowsRef,
                colorsRef,
                "Block " +
                    String(b) +
                    ": column " +
                    String(grid.getColumnOf(b)) +
                    ", row " +
                    String(grid.getRowOf(b)) +
                    ", " +
                    self.pointName(bounds.getMinimum()) +
                    " to " +
                    self.pointName(bounds.getMaximum()) +
                    ", offset " +
                    String(grid.getListOffsetOf(b)),
                self.CYAN,
            );
        }
        if (blocks.size() > 2) {
            self.addRow(rowsRef, colorsRef, "and " + String(blocks.size() - 2) + " blocks more", self.CYAN);
        }
        if (shown < 0) {
            self.addRow(rowsRef, colorsRef, "the offset is out of the lists", self.GRAY);
            return;
        }
        if (list < 0) {
            self.addRow(rowsRef, colorsRef, "list " + String(shown), self.WHITE);
        }
        const words = grid.getListWords(grid.getListStarts().get(shown));
        if (!words.isEmpty() && words.get(0) === DoomLineBlockGrid.LIST_START) {
            self.addRow(rowsRef, colorsRef, "head 0: the engine checks the line 0 too", self.GRAY);
        }
        const lines = grid.getLinesOf(blocks);
        const oneSided = new ArrayList<number>();
        const twoSided = new ArrayList<number>();
        for (let i = 0; i < lines.size(); i++) {
            const line = lines.get(i);
            if (line < map.getLines().size() && self.isOneSided(map, line)) {
                oneSided.add(line);
            } else {
                twoSided.add(line);
            }
        }
        if (lines.isEmpty()) {
            self.addRow(rowsRef, colorsRef, "no lines", self.GRAY);
        }
        self.addNumberRows(rowsRef, colorsRef, "one sided: ", oneSided, self.RED);
        self.addNumberRows(rowsRef, colorsRef, "two sided: ", twoSided, self.YELLOW);
        if (list >= 0 && word >= 0) {
            self.addRow(rowsRef, colorsRef, self.wordName(grid, list, word), self.WHITE);
        }
    }

    /**
    What a word of a list is: a line, the head of the list or its end
    */
    private static wordName(grid: DoomLineBlockGrid, list: number, word: number): string {
        const words = grid.getListWords(grid.getListStarts().get(list));
        if (word >= words.size()) {
            return "word " + String(word) + ": " + String(DoomLineBlockGrid.LIST_END) + ", the end of the list";
        }
        if (word === 0 && words.get(0) === DoomLineBlockGrid.LIST_START) {
            return "word 0: 0, the head of the list, read as the line 0";
        }
        return "word " + String(word) + ": line " + String(words.get(word));
    }

    /// BORROW: `rowsRef`, `colorsRef`: valid during the call
    private static addNumberRows(
        rowsRef: ArrayList<string>,
        colorsRef: ArrayList<ColorRgb>,
        title: string,
        numbers: ArrayList<number>,
        color: ColorRgb,
    ): void {
        const self = DoomLineBlockGridPainter;
        for (let first = 0; first < numbers.size(); first += self.NUMBERS_PER_ROW) {
            const last = Math.min(numbers.size(), first + self.NUMBERS_PER_ROW);
            self.addRow(rowsRef, colorsRef, (first === 0 ? title : "") + self.numbers(numbers, first, last), color);
        }
    }

    private static numbers(numbers: ArrayList<number>, first: number, last: number): string {
        let text = "";
        for (let i = first; i < last; i++) {
            text += (i === first ? "" : ", ") + String(numbers.get(i));
        }
        return text;
    }

    private static pointName(point: Vector2Di): string {
        return "(" + String(point.x()) + ", " + String(point.y()) + ")";
    }

    /// BORROW: `rowsRef`, `colorsRef`: valid during the call
    private static addRow(
        rowsRef: ArrayList<string>,
        colorsRef: ArrayList<ColorRgb>,
        row: string,
        color: ColorRgb,
    ): void {
        rowsRef.add(row);
        colorsRef.add(color);
    }

    /// BORROW: `outRef`, `cameraRef`: valid during the call
    private static addLabel(
        outRef: Gizmo2DDrawList,
        x: number,
        y: number,
        height: number,
        cameraRef: Camera,
        text: string,
        color: ColorRgb,
    ): void {
        const self = DoomLineBlockGridPainter;
        const point = cameraRef.projectPoint(new Vector3Dd(x, y, height));
        if (point !== null) {
            outRef.addOverlayLabel(
                point.x() + self.LABEL_GAP,
                point.y() - self.LABEL_GAP,
                text,
                color,
                self.FONT_SIZE,
                Gizmo2DDrawList.Alignment.LOWER_LEFT,
            );
        }
    }

    /// BORROW: `outRef`, `trianglesRef`: valid during the call
    private static addAll(
        outRef: Gizmo3DDrawList,
        trianglesRef: ArrayList<Vector3Dd>,
        color: ColorRgb,
        opacity: number,
    ): void {
        if (!trianglesRef.isEmpty()) {
            outRef.addTriangles(trianglesRef.toArray(), color, opacity);
        }
        trianglesRef.clear();
    }

    /// BORROW: `trianglesRef`: valid during the call
    private static addLine(
        trianglesRef: ArrayList<Vector3Dd>,
        map: DoomMap,
        line: number,
        height: number,
        width: number,
        view: CameraRaySampler,
        near: number,
    ): void {
        const l = map.getLines().get(line);
        const start = map.getVertices().get(l.getStartVertex());
        const end = map.getVertices().get(l.getEndVertex());
        DoomBspNodePainter.addBand(
            trianglesRef,
            new Vector2Dd(start.x(), start.y()),
            new Vector2Dd(end.x(), end.y()),
            height,
            width,
            true,
            view,
            near,
        );
    }

    /**
    The four sides of a box, each one longer by half its width at both ends, so that the corners are closed
    */
    /// BORROW: `trianglesRef`: valid during the call
    private static addFrame(
        trianglesRef: ArrayList<Vector3Dd>,
        bounds: Bounds2Di,
        height: number,
        width: number,
        view: CameraRaySampler,
        near: number,
    ): void {
        const corners = [
            new Vector2Dd(bounds.getMinimum().x(), bounds.getMinimum().y()),
            new Vector2Dd(bounds.getMaximum().x(), bounds.getMinimum().y()),
            new Vector2Dd(bounds.getMaximum().x(), bounds.getMaximum().y()),
            new Vector2Dd(bounds.getMinimum().x(), bounds.getMaximum().y()),
        ];
        for (let i = 0; i < 4; i++) {
            DoomBspNodePainter.addBand(
                trianglesRef,
                corners[i]!,
                corners[(i + 1) % 4]!,
                height,
                width,
                true,
                view,
                near,
            );
        }
    }

    /// BORROW: `trianglesRef`: valid during the call
    private static addSquare(
        trianglesRef: ArrayList<Vector3Dd>,
        center: Vector2Dd,
        half: number,
        height: number,
    ): void {
        DoomLineBlockGridPainter.addQuadrilateral(
            trianglesRef,
            height,
            new Vector2Dd(center.x() - half, center.y() - half),
            new Vector2Dd(center.x() + half, center.y() - half),
            new Vector2Dd(center.x() + half, center.y() + half),
            new Vector2Dd(center.x() - half, center.y() + half),
        );
    }

    /// BORROW: `trianglesRef`: valid during the call
    private static addQuadrilateral(
        trianglesRef: ArrayList<Vector3Dd>,
        height: number,
        a: Vector2Dd,
        b: Vector2Dd,
        c: Vector2Dd,
        d: Vector2Dd,
    ): void {
        trianglesRef.add(new Vector3Dd(a.x(), a.y(), height));
        trianglesRef.add(new Vector3Dd(b.x(), b.y(), height));
        trianglesRef.add(new Vector3Dd(c.x(), c.y(), height));
        trianglesRef.add(new Vector3Dd(a.x(), a.y(), height));
        trianglesRef.add(new Vector3Dd(c.x(), c.y(), height));
        trianglesRef.add(new Vector3Dd(d.x(), d.y(), height));
    }
}
