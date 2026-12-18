import {
    ArrayList,
    DoomLineBlockGridPainter,
    Gizmo2DDrawList,
    Gizmo3DDrawList,
    type Camera,
    type DoomLineBlockGrid,
    type DoomMap,
    type LabelImageProvider,
} from "@vitral/base";
import { WebGLColoredPrimitiveRenderer } from "./WebGLColoredPrimitiveRenderer.js";
import { WebGLGizmo2DDrawListRenderer } from "./WebGLGizmo2DDrawListRenderer.js";
import { WebGLGizmo3DDrawListRenderer } from "./WebGLGizmo3DDrawListRenderer.js";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";

/**
The WebGL member of the family of the `DoomLineBlockGridRenderer`s.

Draws the BLOCKMAP of a map of the Doom engine in the scene of the map: the grid, the selected blocks and the lines of
their lists (or of every list) that `DoomLineBlockGridPainter` makes, with `WebGLGizmo3DDrawListRenderer`, and over the
whole view their words, with `WebGLGizmo2DDrawListRenderer`. The figure is drawn without the depth test, in the order
the painter adds its parts, so that it is over what was drawn before and each part is over the ones before it. The HUD
(drawHud) writes the rows of `DoomLineBlockGridPainter.paintHud` in the upper left corner of the view.
*/
export class WebGLDoomLineBlockGridRenderer {
    private readonly labelRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly solids = new Gizmo3DDrawList();
    private readonly labels = new Gizmo2DDrawList();

    /**
    @param provider rasterizer of the words of the figure and of the rows of the HUD
    */
    public constructor(provider: LabelImageProvider) {
        this.labelRenderer = new WebGLGizmo2DDrawListRenderer(provider);
    }

    /** Compiles the shader programs before the first frame. */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLColoredPrimitiveRenderer.prepare(gl);
        await WebGLImageRenderer.prepare(gl);
    }

    /**
    Draws the grid with some blocks and lines.
    @param blocks the selected blocks, none for the whole grid
    @param lines the lines of the lists of the selected blocks, or of every list for the whole grid
    @param selectedLine the line of a selected word, drawn in white, or -1
    @param height the height of the plane of the figure, in map units
    */
    public async draw(
        gl: WebGL2RenderingContext,
        camera: Camera,
        grid: DoomLineBlockGrid,
        map: DoomMap,
        blocks: ArrayList<number>,
        lines: ArrayList<number>,
        selectedLine: number,
        height: number,
    ): Promise<void> {
        const whole = blocks.isEmpty();
        camera.updateVectors();
        this.solids.clear();
        this.labels.clear();
        DoomLineBlockGridPainter.paintGrid(this.solids, grid, height, camera);
        DoomLineBlockGridPainter.paintBlocks(this.solids, grid, blocks, height, camera);
        DoomLineBlockGridPainter.paintLines(
            this.solids,
            map,
            lines,
            selectedLine,
            whole ? DoomLineBlockGridPainter.LINE_WIDTH : DoomLineBlockGridPainter.BLOCK_LINE_WIDTH,
            height,
            camera,
        );
        DoomLineBlockGridPainter.paintLabels(
            this.labels,
            grid,
            map,
            blocks,
            whole ? new ArrayList<number>() : lines,
            selectedLine,
            height,
            camera,
        );
        const depthTest = gl.isEnabled(gl.DEPTH_TEST);
        gl.disable(gl.DEPTH_TEST);
        await WebGLGizmo3DDrawListRenderer.draw(gl, this.solids, camera.calculateProjectionMatrix());
        if (depthTest) {
            gl.enable(gl.DEPTH_TEST);
        }
        await this.labelRenderer.draw(
            gl,
            this.labels,
            0,
            0,
            camera.getViewportXSize(),
            camera.getViewportYSize(),
            0,
            0,
        );
    }

    /**
    Writes the grid, or the selected blocks and their list, in the upper left corner of the view.
    @param block the block of a selected offset, or -1
    @param list the index of a selected list, or -1
    @param word the index of a selected word of the list, or -1
    */
    public async drawHud(
        gl: WebGL2RenderingContext,
        grid: DoomLineBlockGrid,
        map: DoomMap,
        block: number,
        list: number,
        word: number,
        viewportWidth: number,
        viewportHeight: number,
    ): Promise<void> {
        this.labels.clear();
        DoomLineBlockGridPainter.paintHud(this.labels, grid, map, block, list, word);
        await this.labelRenderer.draw(gl, this.labels, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    /** Releases the images of the labels. PRE: the context that drew them is the given one. */
    public release(gl: WebGL2RenderingContext): void {
        this.labelRenderer.disposeGlResources(gl);
    }
}
