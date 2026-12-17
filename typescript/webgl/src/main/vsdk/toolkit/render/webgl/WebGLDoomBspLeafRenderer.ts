import {
    DoomBspLeafPainter,
    Gizmo2DDrawList,
    Gizmo3DDrawList,
    type Camera,
    type DoomBspLeafBoundary,
    type DoomMap,
    type LabelImageProvider,
} from "@vitral/base";
import { WebGLColoredPrimitiveRenderer } from "./WebGLColoredPrimitiveRenderer.js";
import { WebGLGizmo2DDrawListRenderer } from "./WebGLGizmo2DDrawListRenderer.js";
import { WebGLGizmo3DDrawListRenderer } from "./WebGLGizmo3DDrawListRenderer.js";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";

/**
The WebGL member of the family of the `DoomBspLeafRenderer`s.

Draws leaves of the BSP of a map of the Doom engine (sub sectors) in the scene of the map: the dashed openings and the
walls with their marks that `DoomBspLeafPainter` makes, with `WebGLGizmo3DDrawListRenderer`, and over the whole view
their names, the numbers of the line segments and the nodes of the openings of a leaf alone, and its table in the upper
left corner, with `WebGLGizmo2DDrawListRenderer`. The figures are drawn without the depth test, in the order the
painter adds their parts, so that they are over what was drawn before and the walls are over the openings.
*/
export class WebGLDoomBspLeafRenderer {
    private readonly labelRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly solids = new Gizmo3DDrawList();
    private readonly labels = new Gizmo2DDrawList();

    /**
    @param provider rasterizer of the names, the numbers and the rows of the table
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
    Draws leaves of a map.
    @param boundaries the boundaries of the leaves to draw
    @param alone whether there is one leaf alone, with wide strokes, its numbers and its table, or the leaves are drawn
    among the others, thin; each one on the floor of its sector (DoomBspLeafPainter.getFigureHeight)
    @param selectedLineSegment a line segment of a leaf alone whose row of the table is white, or -1 for none
    */
    public async draw(
        gl: WebGL2RenderingContext,
        camera: Camera,
        map: DoomMap,
        boundaries: readonly DoomBspLeafBoundary[],
        alone: boolean,
        selectedLineSegment = -1,
    ): Promise<void> {
        camera.updateVectors();
        this.solids.clear();
        this.labels.clear();
        for (const boundary of boundaries) {
            const height = DoomBspLeafPainter.getFigureHeight(map, boundary.getLeaf());
            DoomBspLeafPainter.paintLeaf(this.solids, map, boundary, height, camera, alone);
            DoomBspLeafPainter.paintLabels(this.labels, map, boundary, height, camera, alone);
        }
        if (alone && boundaries.length === 1) {
            DoomBspLeafPainter.paintHud(this.labels, map, boundaries[0]!, selectedLineSegment);
        }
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

    /** Releases the images of the labels. PRE: the context that drew them is the given one. */
    public release(gl: WebGL2RenderingContext): void {
        this.labelRenderer.disposeGlResources(gl);
    }
}
