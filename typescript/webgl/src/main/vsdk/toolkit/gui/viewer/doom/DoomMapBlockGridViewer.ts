import {
    ArrayList,
    DoomLineBlockGridPainter,
    DoomViewerPlanView,
    Vector3Dd,
    type Camera,
    type ColorRgb,
    type DoomMap,
} from "@vitral/base";
import { WebGLDoomLineBlockGridRenderer } from "../../../render/webgl/WebGLDoomLineBlockGridRenderer.js";
import { WebSystem } from "../../WebSystem.js";

/**
The BLOCKMAP of a map of the Doom engine (`DoomLineBlockGrid`) in the scene of the map that `DoomMapViewer` shows, over
the map as the configuration of the viewer draws it (in its plan view, its wires).

The whole grid (the lump, its header, its offsets or its lists) is the grid with its origin, and the lines of every
list: yellow the two sided ones and red the one sided ones, which stop every body. The offset of a block is that block,
veiled and framed in cyan, with the lines of its list, thick and numbered; a list is the blocks that point to it, with
its lines, and a word of a list is the same with the line of the word in white (the head of a list is read as the line
0). The HUD says the size of the grid, or the blocks, their list and its lines (`WebGLDoomLineBlockGridRenderer`).

The plan view (`DoomViewerPlanView`) frames the whole grid, or the selected blocks with what is around them.
*/
export class DoomMapBlockGridViewer {
    /** The distance from the selected blocks to the side of the box that the view frames, in map units */
    public static readonly BLOCK_MARGIN = 384.0;

    private readonly renderer = new WebGLDoomLineBlockGridRenderer({
        createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
            WebSystem.calculateLabelImage(text, color, fontSize),
    });
    private map: DoomMap | null = null;
    /** The height of the plane of the figure: the highest ceiling of the map */
    private height = 0.0;
    private selected = false;
    private block = -1;
    private list = -1;
    private word = -1;
    /** The selected blocks, none for the whole grid */
    private blocks = new ArrayList<number>();
    /** The lines of their lists, or of every list */
    private lines = new ArrayList<number>();
    private selectedLine = -1;

    /** Takes the BLOCKMAP of a map, not selected */
    public setMap(inMap: DoomMap): void {
        this.unselectAll();
        this.map = inMap;
        let height = 0.0;
        for (let i = 0; i < inMap.getSectors().size(); i++) {
            const ceiling = inMap.getSectors().get(i).getCeilingHeight();
            height = i === 0 ? ceiling : Math.max(height, ceiling);
        }
        this.height = height;
    }

    /**
    Selects the whole grid (block and list -1), the block of an offset or a list, with one of its words
    @param block the block of a selected offset, or -1
    @param list the index of a selected list, in the order of the lump, or -1
    @param word the index of a selected word of the list, from its head, or -1
    */
    public select(block: number, list: number, word: number): void {
        this.unselectAll();
        const map = this.map;
        if (map === null) {
            return;
        }
        const grid = map.getLineBlockGrid();
        this.selected = true;
        this.block = block;
        this.list = list;
        this.word = word;
        const named = DoomLineBlockGridPainter.getSelectedBlocks(grid, block, list);
        this.blocks = block < 0 && list < 0 ? new ArrayList<number>() : named;
        this.lines = grid.getLinesOf(named);
        this.selectedLine = DoomLineBlockGridPainter.getSelectedLine(grid, list, word);
    }

    public unselectAll(): void {
        this.selected = false;
        this.block = -1;
        this.list = -1;
        this.word = -1;
        this.blocks = new ArrayList<number>();
        this.lines = new ArrayList<number>();
        this.selectedLine = -1;
    }

    public hasSelection(): boolean {
        return this.selected;
    }

    /** Whether the grid is selected with that block, list and word */
    public isSelected(block: number, list: number, word: number): boolean {
        return this.selected && this.block === block && this.list === list && this.word === word;
    }

    /**
    Puts a camera over the selected blocks, or over the whole grid and the map, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public lookFromAbove(camera: Camera, minimum: Vector3Dd, maximum: Vector3Dd): void {
        const map = this.map;
        if (map === null || !map.getLineBlockGrid().hasHeader()) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        const grid = map.getLineBlockGrid();
        if (this.blocks.isEmpty()) {
            const bounds = grid.getBounds();
            DoomViewerPlanView.frame(
                camera,
                new Vector3Dd(
                    Math.min(minimum.x(), bounds.getMinimum().x()),
                    Math.min(minimum.y(), bounds.getMinimum().y()),
                    minimum.z(),
                ),
                new Vector3Dd(
                    Math.max(maximum.x(), bounds.getMaximum().x()),
                    Math.max(maximum.y(), bounds.getMaximum().y()),
                    maximum.z(),
                ),
            );
            return;
        }
        let lowX = Number.POSITIVE_INFINITY;
        let lowY = Number.POSITIVE_INFINITY;
        let highX = Number.NEGATIVE_INFINITY;
        let highY = Number.NEGATIVE_INFINITY;
        for (let i = 0; i < this.blocks.size(); i++) {
            const bounds = grid.getBlockBounds(this.blocks.get(i));
            lowX = Math.min(lowX, bounds.getMinimum().x());
            lowY = Math.min(lowY, bounds.getMinimum().y());
            highX = Math.max(highX, bounds.getMaximum().x());
            highY = Math.max(highY, bounds.getMaximum().y());
        }
        const margin = DoomMapBlockGridViewer.BLOCK_MARGIN;
        DoomViewerPlanView.frame(
            camera,
            new Vector3Dd(lowX - margin, lowY - margin, minimum.z()),
            new Vector3Dd(highX + margin, highY + margin, maximum.z()),
        );
    }

    /** Draws the grid, the selected blocks and their lines over everything that was drawn before */
    public async draw(gl: WebGL2RenderingContext, camera: Camera): Promise<void> {
        const map = this.map;
        if (!this.selected || map === null) {
            return;
        }
        await this.renderer.draw(
            gl,
            camera,
            map.getLineBlockGrid(),
            map,
            this.blocks,
            this.lines,
            this.selectedLine,
            this.height,
        );
    }

    /** Draws the rows of the selection in the upper left corner of the view */
    public async drawHud(gl: WebGL2RenderingContext, viewportWidth: number, viewportHeight: number): Promise<void> {
        const map = this.map;
        if (!this.selected || map === null) {
            return;
        }
        await this.renderer.drawHud(
            gl,
            map.getLineBlockGrid(),
            map,
            this.block,
            this.list,
            this.word,
            viewportWidth,
            viewportHeight,
        );
    }

    /** Releases the GPU objects. PRE: the context that drew the grid is the given one. */
    public dispose(gl: WebGL2RenderingContext): void {
        this.unselectAll();
        this.renderer.release(gl);
    }
}
