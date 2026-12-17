import {
    ArrayList,
    DoomMapSurfaces,
    DoomSectorReachPair,
    DoomViewerPlanView,
    Vector3Dd,
    type Camera,
    type ColorRgb,
    type DoomMap,
    type DoomMapMedia,
    type RendererConfiguration,
} from "@vitral/base";
import { WebGLDoomMapLineRenderer } from "../../../render/webgl/WebGLDoomMapLineRenderer.js";
import { WebGLDoomSectorReachPairRenderer } from "../../../render/webgl/WebGLDoomSectorReachPairRenderer.js";
import type { WebGLDoomImageRenderer } from "../../../render/webgl/doom/WebGLDoomImageRenderer.js";
import { WebGLDoomSurfaceListRenderer } from "../../../render/webgl/doom/WebGLDoomSurfaceListRenderer.js";
import { WebSystem } from "../../WebSystem.js";
import { DoomMapSectorViewer } from "./DoomMapSectorViewer.js";

/**
The REJECT matrix of a map of the Doom engine (`DoomSectorReachRejectionTable`) in the scene of the map that
`DoomMapViewer` shows. The matrix itself is drawn by its host (a presenter of hexViewer draws it with
`DoomSectorReachRejectionTablePainter`), which chooses one of its cells: a pair of sectors (`DoomSectorReachPair`).

With a cell chosen it draws the map in two parts, as `DoomMapSectorViewer` does for one sector: the two sectors with their
surfaces (`DoomMapSurfaces.ofSectors`) with their images and without wires, whatever the configuration of the viewer says,
and the rest of the map (`DoomMapSurfaces.withoutSectors`) as the configuration says, which in its plan view is only its
wires. Over them the sight line from the center of the first sector to the center of the second one is a yellow line of
the map with the numbers of both sectors at its ends (`WebGLDoomMapLineRenderer`), and the HUD says which sectors they
are and what the bit of the pair says (`WebGLDoomSectorReachPairRenderer`). With the matrix selected and no cell chosen
it draws nothing, and the viewer draws its map as the configuration says.

The plan view (`DoomViewerPlanView`) frames both sectors with what is around them, or the whole map.
*/
export class DoomMapSectorReachViewer {
    /** The distance from the sectors to the side of the box that the view frames, in map units */
    public static readonly PAIR_MARGIN = 256.0;

    private readonly lineRenderer = new WebGLDoomMapLineRenderer({
        createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
            WebSystem.calculateLabelImage(text, color, fontSize),
    });
    private readonly pairRenderer = new WebGLDoomSectorReachPairRenderer({
        createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
            WebSystem.calculateLabelImage(text, color, fontSize),
    });
    private map: DoomMap | null = null;
    private media: DoomMapMedia | null = null;
    private images: WebGLDoomImageRenderer | null = null;
    /** Whether the matrix is selected */
    private selected = false;
    /** The chosen cell, or null */
    private pair: DoomSectorReachPair | null = null;
    /** The surfaces of the two sectors of the cell, and those of the rest of the map, or null */
    private sectors: WebGLDoomSurfaceListRenderer | null = null;
    private rest: WebGLDoomSurfaceListRenderer | null = null;
    /** The renderers of a selection before, whose GPU copies are released with the next frame */
    private stale: WebGLDoomSurfaceListRenderer[] = [];

    /**
    Takes the REJECT matrix of a map, not selected
    @param inImages the images of the map, as its renderer has them, which must outlive the selection
    */
    public setMap(inMap: DoomMap, inMedia: DoomMapMedia, inImages: WebGLDoomImageRenderer): void {
        this.unselectAll();
        this.map = inMap;
        this.media = inMedia;
        this.images = inImages;
    }

    /** Selects the matrix without a cell */
    public selectTable(): void {
        this.unselectAll();
        this.selected = this.map !== null;
    }

    /**
    Selects the matrix with one of its cells; a pair that is not a cell (DoomSectorReachPair.isValid) selects the matrix
    alone
    @param from the sector where the monster is, the row of the cell
    @param to the sector of its target, the column of the cell
    */
    public selectPair(from: number, to: number): void {
        this.selectTable();
        const map = this.map;
        if (
            map === null ||
            this.media === null ||
            this.images === null ||
            !DoomSectorReachPair.isValid(map, from, to)
        ) {
            return;
        }
        this.pair = new DoomSectorReachPair(map, from, to);
        const both = new ArrayList<number>();
        both.add(from);
        both.add(to);
        this.sectors = new WebGLDoomSurfaceListRenderer(DoomMapSurfaces.ofSectors(map, this.media, both), this.images);
        this.rest = new WebGLDoomSurfaceListRenderer(
            DoomMapSurfaces.withoutSectors(map, this.media, both),
            this.images,
        );
    }

    public unselectAll(): void {
        this.selected = false;
        this.pair = null;
        if (this.sectors !== null) {
            this.stale.push(this.sectors);
        }
        if (this.rest !== null) {
            this.stale.push(this.rest);
        }
        this.sectors = null;
        this.rest = null;
    }

    public hasSelection(): boolean {
        return this.selected;
    }

    /** Whether a cell is what is selected, or the matrix alone with -1 */
    public isSelected(from: number, to: number): boolean {
        if (!this.selected) {
            return false;
        }
        const pair = this.pair;
        if (pair === null) {
            return from < 0 || to < 0;
        }
        return pair.getFrom() === from && pair.getTo() === to;
    }

    /** Whether a cell is chosen, so that this viewer draws the map */
    public drawsTheMap(): boolean {
        return this.pair !== null;
    }

    /** The chosen cell, or null */
    public getPair(): DoomSectorReachPair | null {
        return this.pair;
    }

    /** Whether a wall of the two sectors scrolls */
    public hasScrollingSurfaces(): boolean {
        return this.sectors !== null && this.sectors.hasScrollingSurfaces();
    }

    /** Whether an image of the two sectors is animated */
    public hasAnimatedImages(): boolean {
        return this.sectors !== null && this.sectors.hasAnimatedImages();
    }

    /**
    Puts a camera over the two sectors of the chosen cell, or over the whole map, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public lookFromAbove(camera: Camera, minimum: Vector3Dd, maximum: Vector3Dd): void {
        const map = this.map;
        const pair = this.pair;
        if (map === null || pair === null) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        let lowX = Number.POSITIVE_INFINITY;
        let lowY = Number.POSITIVE_INFINITY;
        let highX = Number.NEGATIVE_INFINITY;
        let highY = Number.NEGATIVE_INFINITY;
        for (let i = 0; i < map.getLines().size(); i++) {
            const touches = (sector: number) =>
                map.getLineSector(i, 0) === sector || map.getLineSector(i, 1) === sector;
            if (!touches(pair.getFrom()) && !touches(pair.getTo())) {
                continue;
            }
            const line = map.getLines().get(i);
            for (const vertex of [line.getStartVertex(), line.getEndVertex()]) {
                const point = map.getVertices().get(vertex);
                lowX = Math.min(lowX, point.x());
                lowY = Math.min(lowY, point.y());
                highX = Math.max(highX, point.x());
                highY = Math.max(highY, point.y());
            }
        }
        if (lowX > highX) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        const margin = DoomMapSectorReachViewer.PAIR_MARGIN;
        DoomViewerPlanView.frame(
            camera,
            new Vector3Dd(lowX - margin, lowY - margin, minimum.z()),
            new Vector3Dd(highX + margin, highY + margin, maximum.z()),
        );
    }

    /**
    Draws the map with the two sectors of the chosen cell: first the sectors with their surfaces, so that the rest of
    the map, drawn as the configuration says, is hidden behind them and not over them
    @param quality the configuration of the rest of the map
    @param tic the tic of the animations of the images, from 0
    */
    public async drawMap(
        gl: WebGL2RenderingContext,
        camera: Camera,
        quality: RendererConfiguration,
        tic: number,
    ): Promise<void> {
        this.releaseStale(gl);
        if (this.sectors === null || this.rest === null) {
            return;
        }
        await this.sectors.draw(gl, camera, DoomMapSectorViewer.surfacesOf(quality), tic);
        await this.rest.draw(gl, camera, quality, tic);
    }

    /**
    Draws the sight line of the chosen cell over everything that was drawn before, with the numbers of its sectors
    */
    public async draw(gl: WebGL2RenderingContext, camera: Camera): Promise<void> {
        const pair = this.pair;
        if (pair === null) {
            return;
        }
        gl.clear(gl.DEPTH_BUFFER_BIT);
        await this.lineRenderer.drawOne(gl, camera, pair.getSightLine(), null, "");
    }

    /** Draws the rows of the chosen cell in the upper left corner of the view */
    public async drawHud(gl: WebGL2RenderingContext, viewportWidth: number, viewportHeight: number): Promise<void> {
        if (this.pair !== null) {
            await this.pairRenderer.draw(gl, this.pair, viewportWidth, viewportHeight);
        }
    }

    private releaseStale(gl: WebGL2RenderingContext): void {
        for (const renderer of this.stale) {
            renderer.release(gl);
        }
        this.stale = [];
    }

    /** Releases the GPU objects. PRE: the context that drew the matrix is the given one. */
    public dispose(gl: WebGL2RenderingContext): void {
        this.unselectAll();
        this.releaseStale(gl);
        this.lineRenderer.release(gl);
        this.pairRenderer.release(gl);
    }
}
