import {
    ArrayList,
    DoomMapVertexColumn,
    DoomMapVertexPick,
    DoomMapVertexPicker,
    DoomViewerPlanView,
    Vector3Dd,
    type Camera,
    type ColorRgb,
    type DoomMap,
    type DoomMapSurfaces,
} from "@vitral/base";
import { WebGLDoomMapVertexRenderer } from "../../../render/webgl/WebGLDoomMapVertexRenderer.js";
import { WebSystem } from "../../WebSystem.js";

/**
The vertices of a map of the Doom engine in the scene of the map that `DoomMapViewer` shows: the columns of 3D vertices
of each vertex of the map (`DoomMapVertexColumn`), drawn with `WebGLDoomMapVertexRenderer`. It draws the vertices that
are selected (all of them, one of them or none), and puts a camera over them in a plan view (`DoomViewerPlanView`)
that frames the whole map or shows the selected vertex with what is around it. `pick` finds the vertex under the
pointer (`DoomMapVertexPicker`); one that only the 3D model has gets a note beside it.
*/
export class DoomMapVertexViewer {
    /** The distance from a vertex alone to the side of the box that the view frames, in map units */
    public static readonly CONTEXT_DISTANCE = 768.0;
    private static readonly NONE = -2;
    private static readonly ALL = -1;

    private readonly renderer = new WebGLDoomMapVertexRenderer({
        createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
            WebSystem.calculateLabelImage(text, color, fontSize),
    });
    private columns = new ArrayList<DoomMapVertexColumn>();
    private shown = new ArrayList<DoomMapVertexColumn>();
    private selected = DoomMapVertexViewer.NONE;
    /** The finder of vertices, made the first time the user picks one of the map */
    private picker: DoomMapVertexPicker | null = null;
    /** The vertex with a note, or null */
    private noted: DoomMapVertexPick | null = null;

    /** Takes the vertices of a map, none of them selected */
    public setMap(map: DoomMap): void {
        this.columns = DoomMapVertexColumn.columnsOf(map);
        this.picker = null;
        this.unselectAllVertices();
    }

    public selectAllVertices(): void {
        this.selected = DoomMapVertexViewer.ALL;
        this.noted = null;
        this.shown = this.columns;
    }

    /** Selects only a vertex, by its index among the vertices of the map; an index out of them selects none */
    public selectVertex(index: number): void {
        this.unselectAllVertices();
        if (index >= 0 && index < this.columns.size()) {
            this.selected = index;
            this.shown.add(this.columns.get(index));
        }
    }

    public unselectAllVertices(): void {
        this.selected = DoomMapVertexViewer.NONE;
        this.noted = null;
        this.shown = new ArrayList<DoomMapVertexColumn>();
    }

    public hasSelection(): boolean {
        return this.selected !== DoomMapVertexViewer.NONE;
    }

    /** Whether a vertex, or all of them with -1, is what is selected */
    public isSelected(vertex: number): boolean {
        return this.hasSelection() && this.selected === (vertex < 0 ? DoomMapVertexViewer.ALL : vertex);
    }

    /**
    Finds the vertex under the pointer, and shows the note of one that only the 3D model has, instead of the note
    before it.
    @param surfacesOf gives the surfaces of the map, asked for once
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the vertex among the vertices of the map, or -1 when it is not one of them
    */
    public pick(camera: Camera, surfacesOf: () => DoomMapSurfaces, x: number, y: number): number {
        if (this.picker === null) {
            const surfaces = surfacesOf();
            this.picker = new DoomMapVertexPicker(this.columns);
            for (let i = 0; i < surfaces.getSurfaceCount(); i++) {
                this.picker.addSurface(surfaces.getSurface(i));
            }
        }
        const pick = this.picker.pick(camera, x, y);
        if (pick === null || pick.getKind() === DoomMapVertexPick.MAP_VERTEX) {
            this.noted = null;
            return pick === null ? -1 : pick.getVertex();
        }
        this.noted = pick;
        return -1;
    }

    /**
    Puts a camera over the selected vertices, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public lookFromAbove(camera: Camera, minimum: Vector3Dd, maximum: Vector3Dd): void {
        if (this.selected < 0) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        const position = this.columns.get(this.selected).getPosition();
        const distance = DoomMapVertexViewer.CONTEXT_DISTANCE;
        DoomViewerPlanView.frame(
            camera,
            new Vector3Dd(position.x() - distance, position.y() - distance, minimum.z()),
            new Vector3Dd(position.x() + distance, position.y() + distance, maximum.z()),
        );
    }

    /**
    Draws the selected vertices.
    @param overTheScene whether the depth buffer is cleared first, so that what was drawn before does not hide them
    */
    public async draw(gl: WebGL2RenderingContext, camera: Camera, overTheScene: boolean): Promise<void> {
        if (this.shown.size() === 0) {
            return;
        }
        if (overTheScene) {
            gl.clear(gl.DEPTH_BUFFER_BIT);
        }
        const noted = this.noted;
        await this.renderer.draw(
            gl,
            camera,
            this.shown,
            this.selected >= 0,
            noted === null ? null : noted.getPosition(),
            noted === null ? "" : noted.getNote(),
        );
    }

    /** Releases the GPU objects. PRE: the context that drew the vertices is the given one. */
    public dispose(gl: WebGL2RenderingContext): void {
        this.renderer.release(gl);
    }
}
