import {
    ArrayList,
    DoomMapLineFrame,
    DoomMapLinePick,
    DoomMapLinePicker,
    DoomMapVertexColumn,
    DoomViewerPlanView,
    Vector3Dd,
    type Camera,
    type ColorRgb,
    type DoomMap,
    type DoomMapSurfaces,
} from "@vitral/base";
import { WebGLDoomMapLineRenderer } from "../../../render/webgl/WebGLDoomMapLineRenderer.js";
import { WebSystem } from "../../WebSystem.js";

/**
The lines of a map of the Doom engine in the scene of the map that `DoomMapViewer` shows: the upright frame of each line
of the map (`DoomMapLineFrame`), drawn in yellow with `WebGLDoomMapLineRenderer`. It draws the lines that are selected
(all of them, with the numbers of all the vertices; one of them, with the numbers of its two vertices; or none), and
puts a camera over them in a plan view (`DoomViewerPlanView`) that frames the whole map or the selected line with what
is around it. `pick` finds the line under the pointer (`DoomMapLinePicker`); one that only the 3D model has gets a note
beside it.
*/
export class DoomMapLineViewer {
    /** The distance from a line alone to the side of the box that the view frames, in map units */
    public static readonly CONTEXT_DISTANCE = 512.0;
    private static readonly NONE = -2;
    private static readonly ALL = -1;

    private readonly renderer = new WebGLDoomMapLineRenderer({
        createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
            WebSystem.calculateLabelImage(text, color, fontSize),
    });
    private frames = new ArrayList<DoomMapLineFrame>();
    private columns = new ArrayList<DoomMapVertexColumn>();
    private selected = DoomMapLineViewer.NONE;
    /** The finder of lines, made the first time the user picks one of the map */
    private picker: DoomMapLinePicker | null = null;
    /** The line with a note, or null */
    private noted: DoomMapLinePick | null = null;

    /** Takes the lines of a map, none of them selected */
    public setMap(map: DoomMap): void {
        this.frames = DoomMapLineFrame.framesOf(map);
        this.columns = DoomMapVertexColumn.columnsOf(map);
        this.picker = null;
        this.unselectAllLines();
    }

    public selectAllLines(): void {
        this.selected = DoomMapLineViewer.ALL;
        this.noted = null;
    }

    /** Selects only a line, by its index among the lines of the map; an index out of them selects none */
    public selectLine(index: number): void {
        this.unselectAllLines();
        if (index >= 0 && index < this.frames.size()) {
            this.selected = index;
        }
    }

    public unselectAllLines(): void {
        this.selected = DoomMapLineViewer.NONE;
        this.noted = null;
    }

    public hasSelection(): boolean {
        return this.selected !== DoomMapLineViewer.NONE;
    }

    /** Whether a line, or all of them with -1, is what is selected */
    public isSelected(line: number): boolean {
        return this.hasSelection() && this.selected === (line < 0 ? DoomMapLineViewer.ALL : line);
    }

    /**
    Finds the line under the pointer, and shows the note of one that only the 3D model has, instead of the note before
    it.
    @param surfacesOf gives the surfaces of the map, asked for once
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the line among the lines of the map, or -1 when it is not one of them
    */
    public pick(camera: Camera, surfacesOf: () => DoomMapSurfaces, x: number, y: number): number {
        if (this.picker === null) {
            const surfaces = surfacesOf();
            this.picker = new DoomMapLinePicker(this.frames);
            for (let i = 0; i < surfaces.getSurfaceCount(); i++) {
                this.picker.addSurface(surfaces.getSurface(i));
            }
        }
        const pick = this.picker.pick(camera, x, y);
        if (pick === null || pick.getKind() === DoomMapLinePick.MAP_LINE) {
            this.noted = null;
            return pick === null ? -1 : pick.getLine();
        }
        this.noted = pick;
        return -1;
    }

    /**
    Puts a camera over the selected lines, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public lookFromAbove(camera: Camera, minimum: Vector3Dd, maximum: Vector3Dd): void {
        if (this.selected < 0) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        const start = this.frames.get(this.selected).getStart().getPosition();
        const end = this.frames.get(this.selected).getEnd().getPosition();
        const distance = DoomMapLineViewer.CONTEXT_DISTANCE;
        DoomViewerPlanView.frame(
            camera,
            new Vector3Dd(
                Math.min(start.x(), end.x()) - distance,
                Math.min(start.y(), end.y()) - distance,
                minimum.z(),
            ),
            new Vector3Dd(
                Math.max(start.x(), end.x()) + distance,
                Math.max(start.y(), end.y()) + distance,
                maximum.z(),
            ),
        );
    }

    /**
    Draws the selected lines.
    @param overTheScene whether the depth buffer is cleared first, so that what was drawn before does not hide them
    */
    public async draw(gl: WebGL2RenderingContext, camera: Camera, overTheScene: boolean): Promise<void> {
        if (!this.hasSelection()) {
            return;
        }
        if (overTheScene) {
            gl.clear(gl.DEPTH_BUFFER_BIT);
        }
        const position = this.noted === null ? null : this.noted.getPosition();
        const note = this.noted === null ? "" : this.noted.getNote();
        if (this.selected >= 0) {
            await this.renderer.drawOne(gl, camera, this.frames.get(this.selected), position, note);
        } else {
            await this.renderer.drawAll(gl, camera, this.frames, this.columns, position, note);
        }
    }

    /** Releases the GPU objects. PRE: the context that drew the lines is the given one. */
    public dispose(gl: WebGL2RenderingContext): void {
        this.renderer.release(gl);
    }
}
