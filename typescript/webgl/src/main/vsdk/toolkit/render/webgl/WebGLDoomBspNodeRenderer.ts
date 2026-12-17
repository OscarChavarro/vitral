import {
    DoomBspNodePainter,
    Gizmo2DDrawList,
    Gizmo3DDrawList,
    type Camera,
    type ColorRgb,
    type DoomBspNode,
    type DoomBspPartitionLine,
    type LabelImageProvider,
} from "@vitral/base";
import { WebGLColoredPrimitiveRenderer } from "./WebGLColoredPrimitiveRenderer.js";
import { WebGLGizmo2DDrawListRenderer } from "./WebGLGizmo2DDrawListRenderer.js";
import { WebGLGizmo3DDrawListRenderer } from "./WebGLGizmo3DDrawListRenderer.js";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";

/**
The WebGL member of the family of the `DoomBspNodeRenderer`s.

Draws a node of the BSP of a map of the Doom engine in the scene of the map: the frames of the boxes of its children
(of the colors of their boxes in the drawing of the tree, `DoomBspTreeLayout`),
its clipped partition line, its arrow and its square that `DoomBspNodePainter` makes, with
`WebGLGizmo3DDrawListRenderer`, and over the whole view the number of the node and the words of the frames, with
`WebGLGizmo2DDrawListRenderer`. The figure is drawn without the depth test, in the order the painter adds its parts, so
that it is over what was drawn before and each part is over the ones before it.
*/
export class WebGLDoomBspNodeRenderer {
    private readonly labelRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly solids = new Gizmo3DDrawList();
    private readonly labels = new Gizmo2DDrawList();

    /**
    @param provider rasterizer of the number of the node and of the words of the frames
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
    Draws a node.
    @param index the index of the node among the nodes of its map
    @param root whether the node is the root of the tree of its map
    @param partition the part of its partition line to draw, or null for none
    @param height the height of the plane of the figure, in map units
    @param rightColor the color of the frame of the right child, or null for yellow
    @param leftColor the color of the frame of the left child, or null for yellow
    */
    public async draw(
        gl: WebGL2RenderingContext,
        camera: Camera,
        index: number,
        root: boolean,
        node: DoomBspNode,
        partition: DoomBspPartitionLine | null,
        height: number,
        rightColor: ColorRgb | null,
        leftColor: ColorRgb | null,
    ): Promise<void> {
        camera.updateVectors();
        this.solids.clear();
        this.labels.clear();
        DoomBspNodePainter.paintNode(this.solids, node, partition, height, camera, rightColor, leftColor);
        DoomBspNodePainter.paintLabels(this.labels, index, root, node, height, camera, rightColor, leftColor);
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
