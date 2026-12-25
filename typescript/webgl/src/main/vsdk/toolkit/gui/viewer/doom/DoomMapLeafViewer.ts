import {
    ArrayList,
    DoomBspLeafBoundary,
    DoomBspLeafPolygons,
    DoomBspTree,
    DoomMapSurfaces,
    DoomMapWallPicker,
    DoomViewerPlanView,
    Vector3Dd,
    type Camera,
    type ColorRgb,
    type DoomMap,
    type DoomMapMedia,
    type RendererConfiguration,
} from "@vitral/base";
import { WebGLDoomBspLeafRenderer } from "../../../render/webgl/WebGLDoomBspLeafRenderer.js";
import type { WebGLDoomImageRenderer } from "../../../render/webgl/doom/WebGLDoomImageRenderer.js";
import { WebGLDoomSurfaceListRenderer } from "../../../render/webgl/doom/WebGLDoomSurfaceListRenderer.js";
import { WebSystem } from "../../WebSystem.js";

/**
The leaves of the BSP of a map of the Doom engine (its sub sectors) in the scene of the map that `DoomMapViewer` shows.
It keeps the boundary of each leaf (`DoomBspLeafBoundary`: the walls, on its line segments, and the openings, on the
partition lines of the nodes above it), made from their convex polygons (`DoomBspLeafPolygons`) the first time they are
selected.

With one leaf selected it draws the map itself, in two parts: the leaf (`DoomMapSurfaces.ofLeaves`) with its surfaces
and images and without wires, whatever the configuration of the viewer says, and the rest of the map
(`DoomMapSurfaces.withoutLeaves`) as the configuration says, which in the plan view of the leaves is only its wires.
Over them it draws the figure of the leaf (`DoomBspLeafPainter`, with `WebGLDoomBspLeafRenderer`): its walls in yellow
with a mark into the leaf, its openings in dashed cyan with the node of each one, its name at its center, and its table
in the upper left corner. With all of them selected it draws the whole map with its surfaces and every leaf over it,
thin, with the names of those that are wide enough on the screen.

It puts a camera over the selection in a plan view (`DoomViewerPlanView`) that frames the whole map, or the selected
leaf with what is around it, and `pick` finds the leaf of the surface under the pointer (`DoomMapWallPicker`), in the
plan view and at the eyes of the player.
*/
export class DoomMapLeafViewer {
    /** The distance from a leaf to the side of the box that the view frames, in map units */
    public static readonly LEAF_MARGIN = 256.0;
    private static readonly NONE = -2;
    private static readonly ALL = -1;

    private readonly renderer = new WebGLDoomBspLeafRenderer({
        createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
            WebSystem.calculateLabelImage(text, color, fontSize),
    });
    private map: DoomMap | null = null;
    private media: DoomMapMedia | null = null;
    private images: WebGLDoomImageRenderer | null = null;
    private tree: DoomBspTree | null = null;
    /** The boundaries of the leaves, made the first time a leaf is selected, or null before */
    private boundaries: DoomBspLeafBoundary[] | null = null;
    private selected = DoomMapLeafViewer.NONE;
    /** The surfaces of the selected leaves, and those of the rest of the map, or null */
    private leaves: WebGLDoomSurfaceListRenderer | null = null;
    private rest: WebGLDoomSurfaceListRenderer | null = null;
    /** The renderers of a selection before, whose GPU copies are released with the next frame */
    private stale: WebGLDoomSurfaceListRenderer[] = [];

    /**
    Takes the leaves of a map, none of them selected
    @param inImages the images of the map, as its renderer has them, which must outlive the selection
    */
    public setMap(inMap: DoomMap, inMedia: DoomMapMedia, inImages: WebGLDoomImageRenderer): void {
        this.unselectAll();
        this.map = inMap;
        this.media = inMedia;
        this.images = inImages;
        this.tree = new DoomBspTree(inMap.getNodes());
        this.boundaries = null;
    }

    public selectAllLeaves(): void {
        this.unselectAll();
        this.selected = DoomMapLeafViewer.ALL;
        this.prepareTheSurfaces();
    }

    /** Selects only a leaf, by its index among the leaves of the map; an index out of them selects none */
    public selectLeaf(index: number): void {
        this.unselectAll();
        const map = this.map;
        if (map === null || index < 0 || index >= map.getLeaves().size()) {
            return;
        }
        this.selected = index;
        this.prepareTheSurfaces();
    }

    /** The boundaries of the leaves, and the surfaces of the selected ones and of the rest of the map */
    private prepareTheSurfaces(): void {
        const map = this.map;
        if (map === null || this.media === null || this.images === null) {
            return;
        }
        this.ensureBoundaries();
        const leaves = new ArrayList<number>();
        if (this.selected === DoomMapLeafViewer.ALL) {
            for (let i = 0; i < map.getLeaves().size(); i++) {
                leaves.add(i);
            }
        } else {
            leaves.add(this.selected);
        }
        this.leaves = new WebGLDoomSurfaceListRenderer(DoomMapSurfaces.ofLeaves(map, this.media, leaves), this.images);
        this.rest = new WebGLDoomSurfaceListRenderer(
            DoomMapSurfaces.withoutLeaves(map, this.media, leaves),
            this.images,
        );
    }

    private ensureBoundaries(): void {
        const map = this.map;
        if (this.boundaries !== null || map === null) {
            return;
        }
        const polygons = new DoomBspLeafPolygons(map);
        const boundaries: DoomBspLeafBoundary[] = [];
        for (let i = 0; i < map.getLeaves().size(); i++) {
            boundaries.push(new DoomBspLeafBoundary(map, this.tree!, polygons.getPolygon(i), i));
        }
        this.boundaries = boundaries;
    }

    public unselectAll(): void {
        this.selected = DoomMapLeafViewer.NONE;
        if (this.leaves !== null) {
            this.stale.push(this.leaves);
        }
        if (this.rest !== null) {
            this.stale.push(this.rest);
        }
        this.leaves = null;
        this.rest = null;
    }

    public hasSelection(): boolean {
        return this.selected !== DoomMapLeafViewer.NONE;
    }

    /** Whether leaves are drawn, so that this viewer draws the map */
    public drawsTheMap(): boolean {
        return this.leaves !== null && this.rest !== null;
    }

    /** Whether a leaf, or all of them with -1, is what is selected */
    public isSelected(leaf: number): boolean {
        return this.hasSelection() && this.selected === (leaf < 0 ? DoomMapLeafViewer.ALL : leaf);
    }

    /** The boundary of the selected leaf, when there is only one, or null */
    public getSelectedBoundary(): DoomBspLeafBoundary | null {
        return this.boundaries === null || this.selected < 0 ? null : this.boundaries[this.selected]!;
    }

    /** Whether a wall of the selected leaves scrolls */
    public hasScrollingSurfaces(): boolean {
        return this.leaves !== null && this.leaves.hasScrollingSurfaces();
    }

    /** Whether an image of the selected leaves is animated */
    public hasAnimatedImages(): boolean {
        return this.leaves !== null && this.leaves.hasAnimatedImages();
    }

    /**
    The leaf of the surface under a pixel, in the plan view and at the eyes of the player
    @return the index of the leaf among the leaves of the map, or -1 for none
    */
    public pick(camera: Camera, x: number, y: number): number {
        if (this.map === null || this.media === null) {
            return -1;
        }
        return new DoomMapWallPicker(this.map, this.media).pickLeaf(camera, x, y);
    }

    /**
    Puts a camera over the selected leaves, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public lookFromAbove(camera: Camera, minimum: Vector3Dd, maximum: Vector3Dd): void {
        const boundary = this.getSelectedBoundary();
        if (boundary === null || boundary.getEdgeCount() === 0) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        let lowX = Number.MAX_VALUE;
        let lowY = Number.MAX_VALUE;
        let highX = -Number.MAX_VALUE;
        let highY = -Number.MAX_VALUE;
        for (let i = 0; i < boundary.getEdgeCount(); i++) {
            const corner = boundary.getEdgeStart(i);
            lowX = Math.min(lowX, corner.x());
            lowY = Math.min(lowY, corner.y());
            highX = Math.max(highX, corner.x());
            highY = Math.max(highY, corner.y());
        }
        const margin = DoomMapLeafViewer.LEAF_MARGIN;
        DoomViewerPlanView.frame(
            camera,
            new Vector3Dd(lowX - margin, lowY - margin, minimum.z()),
            new Vector3Dd(highX + margin, highY + margin, maximum.z()),
        );
    }

    /**
    Draws the map with the selected leaves: first the leaves with their surfaces, so that the rest of the map, drawn as
    the configuration says, is hidden behind them and not over them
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
        if (this.leaves === null || this.rest === null) {
            return;
        }
        await this.leaves.draw(gl, camera, DoomMapLeafViewer.surfacesOf(quality), tic);
        await this.rest.draw(gl, camera, quality, tic);
    }

    /**
    Draws the figures of the selected leaves over what was drawn before, or nothing
    @param selectedLineSegment a line segment of the selected leaf whose row of its table is white, or -1 for none
    */
    public async draw(gl: WebGL2RenderingContext, camera: Camera, selectedLineSegment = -1): Promise<void> {
        const map = this.map;
        const boundaries = this.boundaries;
        if (map === null || boundaries === null || this.selected === DoomMapLeafViewer.NONE) {
            return;
        }
        if (this.selected === DoomMapLeafViewer.ALL) {
            await this.renderer.draw(gl, camera, map, boundaries, false);
        } else {
            await this.renderer.draw(gl, camera, map, [boundaries[this.selected]!], true, selectedLineSegment);
        }
    }

    /** The configuration of the selected leaves: the one of the viewer, with its surfaces and nothing else */
    private static surfacesOf(quality: RendererConfiguration): RendererConfiguration {
        const surfaces = quality.clone();
        surfaces.setSurfaces(true);
        surfaces.setWires(false);
        surfaces.setPoints(false);
        surfaces.setBoundingVolume(false);
        surfaces.setNormals(false);
        surfaces.setTrianglesNormals(false);
        surfaces.setSelectionCorners(false);
        return surfaces;
    }

    private releaseStale(gl: WebGL2RenderingContext): void {
        for (const renderer of this.stale) {
            renderer.release(gl);
        }
        this.stale = [];
    }

    /** Releases the GPU objects. PRE: the context that drew the leaves is the given one. */
    public dispose(gl: WebGL2RenderingContext): void {
        this.unselectAll();
        this.releaseStale(gl);
        this.renderer.release(gl);
    }
}
