import {
    ArrayList,
    DoomMapLineFrame,
    DoomMapLinePick,
    DoomMapLinePicker,
    DoomMapLineSideFrame,
    DoomMapVertexColumn,
    DoomViewerPlanView,
    Vector2Di,
    Vector3Dd,
    type Camera,
    type ColorRgb,
    type DoomLine,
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
is around it. `pickLine` finds the line under the pointer (`DoomMapLinePicker`); one that only the 3D model has gets a note
beside it.

It also draws the oriented edges of the lines, which are their sides (`DoomMapLineSideFrame`): all of them, or one among
the other edges of its sector, which the plan view frames. Then `pickLineSide` finds the side of the line where the
pointer is. Either lines or sides are selected, never both.
*/
export class DoomMapLineViewer {
    /** The distance from a line alone to the side of the box that the view frames, in map units */
    public static readonly CONTEXT_DISTANCE = 512.0;
    /** The distance from a sector to the side of the box that the view frames, in map units */
    public static readonly SECTOR_MARGIN = 256.0;
    private static readonly NONE = -2;
    private static readonly ALL = -1;

    private readonly renderer = new WebGLDoomMapLineRenderer({
        createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
            WebSystem.calculateLabelImage(text, color, fontSize),
    });
    private frames = new ArrayList<DoomMapLineFrame>();
    private columns = new ArrayList<DoomMapVertexColumn>();
    private lines = new ArrayList<DoomLine>();
    private sides = new ArrayList<DoomMapLineSideFrame>();
    /** The edges of the selected side, and the other ones of its sector */
    private selectedSides = new ArrayList<DoomMapLineSideFrame>();
    private sectorSides = new ArrayList<DoomMapLineSideFrame>();
    private selected = DoomMapLineViewer.NONE;
    /** Whether what is selected are sides of the lines, instead of lines */
    private withSides = false;
    /** The finder of lines, made the first time the user picks one of the map */
    private picker: DoomMapLinePicker | null = null;
    /** The line with a note, or null */
    private noted: DoomMapLinePick | null = null;

    /** Takes the lines of a map, none of them selected */
    public setMap(map: DoomMap): void {
        this.frames = DoomMapLineFrame.framesOf(map);
        this.columns = DoomMapVertexColumn.columnsOf(map);
        this.lines = map.getLines();
        this.sides = DoomMapLineSideFrame.framesOf(map);
        this.picker = null;
        this.unselectAll();
    }

    public selectAllLines(): void {
        this.unselectAll();
        this.selected = DoomMapLineViewer.ALL;
    }

    /** Selects only a line, by its index among the lines of the map; an index out of them selects none */
    public selectLine(index: number): void {
        this.unselectAll();
        if (index >= 0 && index < this.frames.size()) {
            this.selected = index;
        }
    }

    public selectAllLineSides(): void {
        this.unselectAll();
        this.selected = DoomMapLineViewer.ALL;
        this.withSides = true;
    }

    /** Selects only a side, by its index among the sides of the map; a side that no line has selects none */
    public selectLineSide(index: number): void {
        this.unselectAll();
        for (let i = 0; i < this.sides.size(); i++) {
            if (this.sides.get(i).getLineSide() === index) {
                this.selectedSides.add(this.sides.get(i));
            }
        }
        if (this.selectedSides.size() === 0) {
            return;
        }
        this.selected = index;
        this.withSides = true;
        for (let i = 0; i < this.sides.size(); i++) {
            const side = this.sides.get(i);
            if (side.getSector() === this.selectedSides.get(0).getSector() && side.getLineSide() !== index) {
                this.sectorSides.add(side);
            }
        }
    }

    /** Removes the selection, of lines or of sides */
    public unselectAll(): void {
        this.selected = DoomMapLineViewer.NONE;
        this.withSides = false;
        this.selectedSides = new ArrayList<DoomMapLineSideFrame>();
        this.sectorSides = new ArrayList<DoomMapLineSideFrame>();
        this.noted = null;
    }

    public hasSelection(): boolean {
        return this.selected !== DoomMapLineViewer.NONE;
    }

    public hasLineSelection(): boolean {
        return this.hasSelection() && !this.withSides;
    }

    public hasLineSideSelection(): boolean {
        return this.hasSelection() && this.withSides;
    }

    /** Whether a line, or all of them with -1, is what is selected */
    public isLineSelected(line: number): boolean {
        return this.hasLineSelection() && this.selected === (line < 0 ? DoomMapLineViewer.ALL : line);
    }

    /** Whether a side, or all of them with -1, is what is selected */
    public isLineSideSelected(lineSide: number): boolean {
        return this.hasLineSideSelection() && this.selected === (lineSide < 0 ? DoomMapLineViewer.ALL : lineSide);
    }

    /**
    Finds the line under the pointer, and shows the note of one that only the 3D model has, instead of the note before
    it.
    @param surfacesOf gives the surfaces of the map, asked for once
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the line among the lines of the map, or -1 when it is not one of them
    */
    public pickLine(camera: Camera, surfacesOf: () => DoomMapSurfaces, x: number, y: number): number {
        const pick = this.pick(camera, surfacesOf, x, y);
        return pick === null ? -1 : pick.getLine();
    }

    /**
    Finds the side of the nearest line where the pointer is, or its only side, with the same notes as pickLine. When that
    side is the selected one it gives the other side of the line, so that picking the same place again goes from one to
    the other: both edges are over each other where the line is.
    @return the index of the side among the sides of the map, or -1 when there is none
    */
    public pickLineSide(camera: Camera, surfacesOf: () => DoomMapSurfaces, x: number, y: number): number {
        const pick = this.pick(camera, surfacesOf, x, y);
        if (pick === null) {
            return -1;
        }
        const line = this.lines.get(pick.getLine());
        const side = line.hasSide(pick.getSide()) ? pick.getSide() : 1 - pick.getSide();
        const isSelected = this.isLineSideSelected(line.getSide(side));
        return line.getSide(isSelected && line.hasSide(1 - side) ? 1 - side : side);
    }

    /** The line of the map near the pointer, or null */
    private pick(camera: Camera, surfacesOf: () => DoomMapSurfaces, x: number, y: number): DoomMapLinePick | null {
        if (this.picker === null) {
            const surfaces = surfacesOf();
            this.picker = new DoomMapLinePicker(this.frames);
            for (let i = 0; i < surfaces.getSurfaceCount(); i++) {
                this.picker.addSurface(surfaces.getSurface(i));
            }
        }
        const pick = this.withSides ? this.picker.pickSide(camera, x, y) : this.picker.pick(camera, x, y);
        if (pick === null || pick.getKind() === DoomMapLinePick.MAP_LINE) {
            this.noted = null;
            return pick;
        }
        this.noted = pick;
        return null;
    }

    /**
    Puts a camera over the selected lines or sides, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public lookFromAbove(camera: Camera, minimum: Vector3Dd, maximum: Vector3Dd): void {
        if (this.selected < 0) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        const framed = new ArrayList<DoomMapLineFrame>();
        if (this.withSides) {
            for (let i = 0; i < this.selectedSides.size(); i++) {
                framed.add(this.selectedSides.get(i).getFrame());
            }
            for (let i = 0; i < this.sectorSides.size(); i++) {
                framed.add(this.sectorSides.get(i).getFrame());
            }
        } else {
            framed.add(this.frames.get(this.selected));
        }
        let low = framed.get(0).getStart().getPosition();
        let high = low;
        for (let i = 0; i < framed.size(); i++) {
            const start = framed.get(i).getStart().getPosition();
            const end = framed.get(i).getEnd().getPosition();
            low = new Vector2Di(Math.min(low.x(), start.x(), end.x()), Math.min(low.y(), start.y(), end.y()));
            high = new Vector2Di(Math.max(high.x(), start.x(), end.x()), Math.max(high.y(), start.y(), end.y()));
        }
        const distance = this.withSides ? DoomMapLineViewer.SECTOR_MARGIN : DoomMapLineViewer.CONTEXT_DISTANCE;
        DoomViewerPlanView.frame(
            camera,
            new Vector3Dd(low.x() - distance, low.y() - distance, minimum.z()),
            new Vector3Dd(high.x() + distance, high.y() + distance, maximum.z()),
        );
    }

    /**
    Draws the selected lines or sides.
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
        const note = this.noted === null ? "" : this.noted.getNote(this.withSides ? "sideDefs" : "lineDefs");
        if (this.withSides && this.selected >= 0) {
            await this.renderer.drawSide(gl, camera, this.selectedSides, this.sectorSides, position, note);
        } else if (this.withSides) {
            await this.renderer.drawAllSides(gl, camera, this.sides, this.columns, position, note);
        } else if (this.selected >= 0) {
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
