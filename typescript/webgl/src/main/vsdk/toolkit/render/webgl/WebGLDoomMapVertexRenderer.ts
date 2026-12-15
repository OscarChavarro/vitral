import {
    ArrayList,
    DoomMapVertexPainter,
    Gizmo2DDrawList,
    Gizmo3DDrawList,
    type Camera,
    type DoomMapVertexColumn,
    type LabelImageProvider,
    type Vector3Dd,
} from "@vitral/base";
import { WebGLColoredPrimitiveRenderer } from "./WebGLColoredPrimitiveRenderer.js";
import { WebGLGizmo2DDrawListRenderer } from "./WebGLGizmo2DDrawListRenderer.js";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";
import { WebGLLineRenderer } from "./WebGLLineRenderer.js";

/**
The WebGL member of the family of the `DoomMapVertexRenderer`s.

Draws vertices of a map of the Doom engine in the scene of the map: the white boxes and the red points that
`DoomMapVertexPainter` makes for each column, with `WebGLLineRenderer`, and over the whole view their indexes, with
`WebGLGizmo2DDrawListRenderer`. The boxes and the points are drawn with the depth buffer as it is: whoever calls it
clears it first to draw them over what was drawn before.
*/
export class WebGLDoomMapVertexRenderer {
    private readonly labelRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly solids = new Gizmo3DDrawList();
    private readonly labels = new Gizmo2DDrawList();

    /**
    @param provider rasterizer of the indexes of the vertices
    */
    public constructor(provider: LabelImageProvider) {
        this.labelRenderer = new WebGLGizmo2DDrawListRenderer(provider);
    }

    /** Compiles the shader programs before the first frame. */
    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLColoredPrimitiveRenderer.prepare(gl);
        await WebGLLineRenderer.prepare(gl);
        await WebGLImageRenderer.prepare(gl);
    }

    /**
    Draws some columns over the whole viewport of a camera.
    @param columns the vertices to draw
    @param emphasized whether they are drawn larger, as a vertex alone is
    @param notePosition where a vertex of the 3D model with a note is, or null for none
    @param note the text of the note
    */
    public async draw(
        gl: WebGL2RenderingContext,
        camera: Camera,
        columns: ArrayList<DoomMapVertexColumn>,
        emphasized: boolean,
        notePosition: Vector3Dd | null,
        note: string,
    ): Promise<void> {
        if (columns.size() === 0 && notePosition === null) {
            return;
        }
        const boxSize = DoomMapVertexPainter.getBoxSize(camera);
        camera.updateVectors();
        this.solids.clear();
        this.labels.clear();
        for (let i = 0; i < columns.size(); i++) {
            DoomMapVertexPainter.paintBox(this.solids, columns.get(i), boxSize, emphasized);
        }
        for (let i = 0; i < columns.size(); i++) {
            DoomMapVertexPainter.paintPoints(this.solids, columns.get(i), emphasized);
            DoomMapVertexPainter.paintLabel(this.labels, columns.get(i), camera, boxSize, emphasized);
        }
        if (notePosition !== null) {
            DoomMapVertexPainter.paintNote(
                this.labels,
                notePosition,
                note,
                camera,
                this.labelRenderer.getLabelImageCache(),
            );
        }
        await WebGLLineRenderer.drawLineList(gl, camera.calculateProjectionMatrix(), this.solids);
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

    /** Releases the images of the indexes. PRE: the context that drew them is the given one. */
    public release(gl: WebGL2RenderingContext): void {
        this.labelRenderer.disposeGlResources(gl);
    }
}
