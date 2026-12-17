import {
    ArrayList,
    DoomBspLineSegmentElevation,
    DoomMapLineFrame,
    DoomMapLinePick,
    DoomMapLinePicker,
    DoomMapLineSideFrame,
    DoomMapWallPicker,
    type DoomMapVertexColumn,
    type Camera,
    type ColorRgb,
    type DoomMap,
    type DoomMapMedia,
    type DoomMapSurfaces,
    type RendererConfiguration,
    type Vector3Dd,
} from "@vitral/base";
import { WebGLDoomBspLineSegmentElevationRenderer } from "../../../render/webgl/WebGLDoomBspLineSegmentElevationRenderer.js";
import { WebGLDoomMapLineRenderer } from "../../../render/webgl/WebGLDoomMapLineRenderer.js";
import type { WebGLDoomImageRenderer } from "../../../render/webgl/doom/WebGLDoomImageRenderer.js";
import { WebSystem } from "../../WebSystem.js";
import { DoomMapLeafViewer } from "./DoomMapLeafViewer.js";

/**
The line segments of the BSP of a map of the Doom engine (its segs) in the scene of the map that `DoomMapViewer` shows.
A line segment is the part of a side of a line that bounds a leaf of the BSP, so it is shown inside its leaf, with the
viewer of the leaves (`DoomMapLeafViewer`): the leaf with its surfaces among the wires of the rest of the map, its walls
and its openings, and its table in the upper left corner, where the row of the line segment is white. Over it the line
segment is an oriented edge (`DoomMapLineSideFrame.ofLineSegment`), drawn wide with its mark into the leaf and the
numbers of its vertices (`WebGLDoomMapLineRenderer`), and its wall is seen from the front in the upper right corner: the
wall of the whole side of its line, as the viewer of the sides shows it, with the span of the line segment framed in
white, the rest of the wall under a veil and the cuts of the BSP in cyan (`DoomBspLineSegmentElevation`, with
`WebGLDoomBspLineSegmentElevationRenderer`). With all of them selected it draws the whole map with its surfaces and every
line segment over it as an oriented edge, without the numbers of the vertices.

The plan view frames the leaf of the selected line segment, or the whole map. `pick` finds the line segment under the
pointer: in the plan view, the one of the side of the nearest line where the pointer is (`DoomMapLinePicker.pickSide`
and `DoomMap.findLineSegment`), or the one of the other side of the line when that one is selected; at the eyes of the
player, the one of the wall that is seen (`DoomMapWallPicker.pickLineSegment`).
*/
export class DoomMapLineSegmentViewer {
    private static readonly NONE = -2;
    private static readonly ALL = -1;

    private readonly leaves = new DoomMapLeafViewer();
    private readonly edgeRenderer = new WebGLDoomMapLineRenderer({
        createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
            WebSystem.calculateLabelImage(text, color, fontSize),
    });
    private readonly elevationRenderer = new WebGLDoomBspLineSegmentElevationRenderer({
        createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
            WebSystem.calculateLabelImage(text, color, fontSize),
    });
    private map: DoomMap | null = null;
    private media: DoomMapMedia | null = null;
    /** The oriented edges of the line segments, made the first time all of them are selected, or null before */
    private edges: ArrayList<DoomMapLineSideFrame> | null = null;
    private selected = DoomMapLineSegmentViewer.NONE;
    /** The edge of the selected line segment, and its wall in the HUD, or null */
    private selectedEdge: DoomMapLineSideFrame | null = null;
    private elevation: DoomBspLineSegmentElevation | null = null;
    /** The finder of lines, made the first time the user picks a line segment in the plan view */
    private picker: DoomMapLinePicker | null = null;
    /** An edge that only the 3D model has, picked last, with a note, or null */
    private noted: DoomMapLinePick | null = null;

    /**
    Takes the line segments of a map, none of them selected
    @param inImages the images of the map, as its renderer has them, which must outlive the selection
    */
    public setMap(inMap: DoomMap, inMedia: DoomMapMedia, inImages: WebGLDoomImageRenderer): void {
        this.unselectAll();
        this.map = inMap;
        this.media = inMedia;
        this.edges = null;
        this.picker = null;
        this.leaves.setMap(inMap, inMedia, inImages);
    }

    public selectAllLineSegments(): void {
        this.unselectAll();
        const map = this.map;
        if (map === null) {
            return;
        }
        if (this.edges === null) {
            this.edges = DoomMapLineSideFrame.framesOfLineSegments(map);
        }
        this.selected = DoomMapLineSegmentViewer.ALL;
        this.leaves.selectAllLeaves();
    }

    /**
    Selects only a line segment, by its index among the line segments of the map; one out of them, or that no leaf has,
    selects none
    */
    public selectLineSegment(index: number): void {
        this.unselectAll();
        const map = this.map;
        if (map === null || this.media === null || index < 0 || index >= map.getLineSegments().size()) {
            return;
        }
        const leaf = map.getLineSegmentLeaf(index);
        if (leaf < 0) {
            return;
        }
        this.selected = index;
        this.selectedEdge = DoomMapLineSideFrame.ofLineSegment(map, index);
        this.elevation = new DoomBspLineSegmentElevation(map, this.media, index);
        this.leaves.selectLeaf(leaf);
    }

    public unselectAll(): void {
        this.selected = DoomMapLineSegmentViewer.NONE;
        this.selectedEdge = null;
        this.elevation = null;
        this.noted = null;
        this.leaves.unselectAll();
    }

    public hasSelection(): boolean {
        return this.selected !== DoomMapLineSegmentViewer.NONE;
    }

    /** Whether a line segment, or all of them with -1, is what is selected */
    public isSelected(lineSegment: number): boolean {
        return this.hasSelection() && this.selected === (lineSegment < 0 ? DoomMapLineSegmentViewer.ALL : lineSegment);
    }

    /** Whether the leaves of the line segments are drawn, so that this viewer draws the map */
    public drawsTheMap(): boolean {
        return this.leaves.drawsTheMap();
    }

    /** The wall of the selected line segment in the HUD, or null */
    public getElevation(): DoomBspLineSegmentElevation | null {
        return this.elevation;
    }

    /** Whether a wall of the selected leaves scrolls */
    public hasScrollingSurfaces(): boolean {
        return this.leaves.hasScrollingSurfaces();
    }

    /** Whether an image of the selected leaves is animated */
    public hasAnimatedImages(): boolean {
        return this.leaves.hasAnimatedImages();
    }

    /**
    The line segment under a pixel; in the plan view an edge that only the 3D model has gets a note beside it instead,
    until the next call
    @param surfacesOf gives the surfaces of the map, asked for once
    @param atTheEyes whether the camera is at the eyes of the player
    @return the index of the line segment among the line segments of the map, or -1 for none
    */
    public pick(camera: Camera, surfacesOf: () => DoomMapSurfaces, x: number, y: number, atTheEyes: boolean): number {
        const map = this.map;
        if (map === null || this.media === null) {
            return -1;
        }
        this.noted = null;
        if (atTheEyes) {
            return new DoomMapWallPicker(map, this.media).pickLineSegment(camera, x, y);
        }
        if (this.picker === null) {
            const surfaces = surfacesOf();
            this.picker = new DoomMapLinePicker(DoomMapLineFrame.framesOf(map));
            for (let i = 0; i < surfaces.getSurfaceCount(); i++) {
                this.picker.addSurface(surfaces.getSurface(i));
            }
        }
        const pick = this.picker.pickSide(camera, x, y);
        if (pick === null) {
            return -1;
        }
        if (pick.getKind() !== DoomMapLinePick.MAP_LINE) {
            this.noted = pick;
            return -1;
        }
        const line = map.getLines().get(pick.getLine());
        const side = line.hasSide(pick.getSide()) ? pick.getSide() : 1 - pick.getSide();
        const position = pick.getPosition();
        const found = map.findLineSegment(pick.getLine(), side, position.x(), position.y());
        if (found >= 0 && this.isSelected(found) && line.hasSide(1 - side)) {
            const other = map.findLineSegment(pick.getLine(), 1 - side, position.x(), position.y());
            return other >= 0 ? other : found;
        }
        return found;
    }

    /**
    Puts a camera over the leaf of the selected line segment, or over the whole map, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public lookFromAbove(camera: Camera, minimum: Vector3Dd, maximum: Vector3Dd): void {
        this.leaves.lookFromAbove(camera, minimum, maximum);
    }

    /**
    Draws the map with the leaves of the selected line segments, as the viewer of the leaves does
    @param quality the configuration of the rest of the map
    @param tic the tic of the animations of the images, from 0
    */
    public async drawMap(
        gl: WebGL2RenderingContext,
        camera: Camera,
        quality: RendererConfiguration,
        tic: number,
    ): Promise<void> {
        await this.leaves.drawMap(gl, camera, quality, tic);
    }

    /**
    Draws the selected line segments over what was drawn before: one inside the figure of its leaf, or all of them
    @param overTheScene whether the depth buffer is cleared first, so that what was drawn before does not hide them
    */
    public async draw(gl: WebGL2RenderingContext, camera: Camera, overTheScene: boolean): Promise<void> {
        if (!this.hasSelection()) {
            return;
        }
        const position = this.noted === null ? null : this.noted.getPosition();
        const note = this.noted === null ? "" : this.noted.getNote("segs");
        if (this.selectedEdge !== null) {
            await this.leaves.draw(gl, camera, this.selected);
        }
        if (overTheScene) {
            gl.clear(gl.DEPTH_BUFFER_BIT);
        }
        if (this.selectedEdge !== null) {
            const selected = new ArrayList<DoomMapLineSideFrame>();
            selected.add(this.selectedEdge);
            await this.edgeRenderer.drawSide(
                gl,
                camera,
                selected,
                new ArrayList<DoomMapLineSideFrame>(),
                position,
                note,
            );
        } else if (this.edges !== null) {
            await this.edgeRenderer.drawAllSides(
                gl,
                camera,
                this.edges,
                new ArrayList<DoomMapVertexColumn>(),
                position,
                note,
            );
        }
    }

    /**
    Draws the wall of the selected line segment in the upper right corner of the viewport, or nothing
    @param images the images of the map
    @param tic the tic of the animations of the images, from 0
    */
    public async drawHud(
        gl: WebGL2RenderingContext,
        images: WebGLDoomImageRenderer,
        tic: number,
        viewportWidth: number,
        viewportHeight: number,
    ): Promise<void> {
        if (this.elevation !== null) {
            await this.elevationRenderer.draw(gl, this.elevation, images, tic, viewportWidth, viewportHeight);
        }
    }

    /** Releases the GPU objects. PRE: the context that drew the line segments is the given one. */
    public dispose(gl: WebGL2RenderingContext): void {
        this.unselectAll();
        this.leaves.dispose(gl);
        this.edgeRenderer.release(gl);
        this.elevationRenderer.release(gl);
    }
}
