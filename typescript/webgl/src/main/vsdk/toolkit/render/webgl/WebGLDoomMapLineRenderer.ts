import {
    ArrayList,
    DoomMapLinePainter,
    DoomMapVertexPainter,
    Gizmo2DDrawList,
    Gizmo3DDrawList,
    type Camera,
    type DoomMapLineFrame,
    type DoomMapLineSideFrame,
    type DoomMapVertexColumn,
    type LabelImageProvider,
    type Vector3Dd,
} from "@vitral/base";
import { WebGLColoredPrimitiveRenderer } from "./WebGLColoredPrimitiveRenderer.js";
import { WebGLGizmo2DDrawListRenderer } from "./WebGLGizmo2DDrawListRenderer.js";
import { WebGLGizmo3DDrawListRenderer } from "./WebGLGizmo3DDrawListRenderer.js";
import { WebGLImageRenderer } from "./WebGLImageRenderer.js";
import { WebGLLineRenderer } from "./WebGLLineRenderer.js";

/**
The WebGL member of the family of the `DoomMapLineRenderer`s.

Draws lines of a map of the Doom engine in the scene of the map: the yellow quadrilaterals that `DoomMapLinePainter`
makes for each frame and over them the vertices as red points (`DoomMapVertexPainter`), with
`WebGLGizmo3DDrawListRenderer`, and over the whole view the numbers of the vertices, with `WebGLGizmo2DDrawListRenderer`.
The oriented edges of the lines (`DoomMapLineSideFrame`) are drawn the same way, with their marks.
The lines and the points are drawn with the depth buffer as it is: whoever calls it clears it first to draw them over
what was drawn before.
*/
export class WebGLDoomMapLineRenderer {
    private readonly labelRenderer: WebGLGizmo2DDrawListRenderer;
    private readonly solids = new Gizmo3DDrawList();
    private readonly labels = new Gizmo2DDrawList();

    /**
    @param provider rasterizer of the numbers of the vertices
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
    Draws all the lines of a map, with all its vertices.
    @param frames the lines to draw
    @param columns the vertices to draw, with their numbers
    @param notePosition where a line of the 3D model with a note is, or null for none
    @param note the text of the note
    */
    public async drawAll(
        gl: WebGL2RenderingContext,
        camera: Camera,
        frames: ArrayList<DoomMapLineFrame>,
        columns: ArrayList<DoomMapVertexColumn>,
        notePosition: Vector3Dd | null,
        note: string,
    ): Promise<void> {
        camera.updateVectors();
        this.solids.clear();
        this.labels.clear();
        DoomMapLinePainter.paintFrames(this.solids, frames, camera, false);
        this.paintColumns(columns, camera);
        await this.drawLists(gl, camera, notePosition, note);
    }

    /**
    Draws a line alone, larger, with its two vertices.
    @param notePosition where a line of the 3D model with a note is, or null for none
    @param note the text of the note
    */
    public async drawOne(
        gl: WebGL2RenderingContext,
        camera: Camera,
        frame: DoomMapLineFrame,
        notePosition: Vector3Dd | null,
        note: string,
    ): Promise<void> {
        const frames = new ArrayList<DoomMapLineFrame>();
        frames.add(frame);
        camera.updateVectors();
        this.solids.clear();
        this.labels.clear();
        DoomMapLinePainter.paintFrames(this.solids, frames, camera, true);
        this.paintEnds(frame, camera);
        await this.drawLists(gl, camera, notePosition, note);
    }

    /**
    Draws all the oriented edges of a map, with all its vertices.
    @param sides the edges to draw
    @param columns the vertices to draw, with their numbers
    @param notePosition where a line of the 3D model with a note is, or null for none
    @param note the text of the note
    */
    public async drawAllSides(
        gl: WebGL2RenderingContext,
        camera: Camera,
        sides: ArrayList<DoomMapLineSideFrame>,
        columns: ArrayList<DoomMapVertexColumn>,
        notePosition: Vector3Dd | null,
        note: string,
    ): Promise<void> {
        camera.updateVectors();
        this.solids.clear();
        this.labels.clear();
        DoomMapLinePainter.paintSides(
            this.solids,
            sides,
            camera,
            DoomMapLinePainter.WIDTH,
            DoomMapLinePainter.MARK_LENGTH,
        );
        this.paintColumns(columns, camera);
        await this.drawLists(gl, camera, notePosition, note);
    }

    /**
    Draws the oriented edges of a side, thick and with their vertices, among the other edges of its sector, thin.
    @param sides the edges of the side: one, unless several lines share it
    @param sectorSides the other edges of the sector of the side
    @param notePosition where a line of the 3D model with a note is, or null for none
    @param note the text of the note
    */
    public async drawSide(
        gl: WebGL2RenderingContext,
        camera: Camera,
        sides: ArrayList<DoomMapLineSideFrame>,
        sectorSides: ArrayList<DoomMapLineSideFrame>,
        notePosition: Vector3Dd | null,
        note: string,
    ): Promise<void> {
        camera.updateVectors();
        this.solids.clear();
        this.labels.clear();
        DoomMapLinePainter.paintSides(
            this.solids,
            sectorSides,
            camera,
            DoomMapLinePainter.RING_SIDE_WIDTH,
            DoomMapLinePainter.MARK_LENGTH,
        );
        DoomMapLinePainter.paintSides(
            this.solids,
            sides,
            camera,
            DoomMapLinePainter.SELECTED_SIDE_WIDTH,
            DoomMapLinePainter.EMPHASIZED_MARK_LENGTH,
        );
        for (let i = 0; i < sides.size(); i++) {
            this.paintEnds(sides.get(i).getFrame(), camera);
        }
        await this.drawLists(gl, camera, notePosition, note);
    }

    private paintColumns(columns: ArrayList<DoomMapVertexColumn>, camera: Camera): void {
        for (let i = 0; i < columns.size(); i++) {
            DoomMapVertexPainter.paintPoints(this.solids, columns.get(i), false);
            DoomMapVertexPainter.paintLabel(this.labels, columns.get(i), camera, 0.0, false);
        }
    }

    private paintEnds(frame: DoomMapLineFrame, camera: Camera): void {
        DoomMapVertexPainter.paintPoints(this.solids, frame.getStart(), true);
        DoomMapVertexPainter.paintPoints(this.solids, frame.getEnd(), true);
        DoomMapLinePainter.paintLabels(this.labels, frame, camera, this.labelRenderer.getLabelImageCache());
    }

    private async drawLists(
        gl: WebGL2RenderingContext,
        camera: Camera,
        notePosition: Vector3Dd | null,
        note: string,
    ): Promise<void> {
        if (notePosition !== null) {
            DoomMapVertexPainter.paintNote(
                this.labels,
                notePosition,
                note,
                camera,
                this.labelRenderer.getLabelImageCache(),
            );
        }
        await WebGLGizmo3DDrawListRenderer.draw(gl, this.solids, camera.calculateProjectionMatrix());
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
