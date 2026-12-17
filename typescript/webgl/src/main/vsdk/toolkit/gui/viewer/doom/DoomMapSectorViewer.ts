import {
    DoomMapSurfaces,
    DoomMapWallPicker,
    DoomViewerPlanView,
    Vector3Dd,
    type Camera,
    type DoomMap,
    type DoomSector,
    type DoomMapMedia,
    type RendererConfiguration,
} from "@vitral/base";
import type { WebGLDoomImageRenderer } from "../../../render/webgl/doom/WebGLDoomImageRenderer.js";
import { WebGLDoomSurfaceListRenderer } from "../../../render/webgl/doom/WebGLDoomSurfaceListRenderer.js";

/**
The sectors of a map of the Doom engine in the scene of the map that `DoomMapViewer` shows. With one sector selected it
draws the map itself, in two parts: the sector with its surfaces (its floor, its ceiling and the walls that face it,
`DoomMapSurfaces.ofSector`) with their images and without wires, whatever the configuration of the viewer says, and the
rest of the map (`DoomMapSurfaces.withoutSector`) as the configuration says, which in the plan view of the sectors is
only its wires. With all of them selected it draws nothing, and the viewer draws its map as the configuration says.

It puts a camera over the selection in a plan view (`DoomViewerPlanView`) that frames the whole map or the selected
sector with what is around it, and `pick` finds the sector of the surface under the pointer (`DoomMapWallPicker`), in the
plan view and at the eyes of the player.
*/
export class DoomMapSectorViewer {
    /** The distance from a sector to the side of the box that the view frames, in map units */
    public static readonly SECTOR_MARGIN = 256.0;
    private static readonly NONE = -2;
    private static readonly ALL = -1;

    private map: DoomMap | null = null;
    private media: DoomMapMedia | null = null;
    private images: WebGLDoomImageRenderer | null = null;
    private selected = DoomMapSectorViewer.NONE;
    /** The surfaces of the selected sector, and those of the rest of the map, or null */
    private sector: WebGLDoomSurfaceListRenderer | null = null;
    private rest: WebGLDoomSurfaceListRenderer | null = null;
    /** The renderers of a selection before, whose GPU copies are released with the next frame */
    private stale: WebGLDoomSurfaceListRenderer[] = [];

    /**
    Takes the sectors of a map, none of them selected
    @param inImages the images of the map, as its renderer has them, which must outlive the selection
    */
    public setMap(inMap: DoomMap, inMedia: DoomMapMedia, inImages: WebGLDoomImageRenderer): void {
        this.unselectAll();
        this.map = inMap;
        this.media = inMedia;
        this.images = inImages;
    }

    public selectAllSectors(): void {
        this.unselectAll();
        this.selected = DoomMapSectorViewer.ALL;
    }

    /** Selects only a sector, by its index among the sectors of the map; an index out of them selects none */
    public selectSector(index: number): void {
        this.unselectAll();
        const map = this.map;
        if (map === null || this.media === null || this.images === null || index < 0) {
            return;
        }
        if (index >= map.getSectors().size()) {
            return;
        }
        this.selected = index;
        this.sector = new WebGLDoomSurfaceListRenderer(DoomMapSurfaces.ofSector(map, this.media, index), this.images);
        this.rest = new WebGLDoomSurfaceListRenderer(
            DoomMapSurfaces.withoutSector(map, this.media, index),
            this.images,
        );
    }

    public unselectAll(): void {
        this.selected = DoomMapSectorViewer.NONE;
        if (this.sector !== null) {
            this.stale.push(this.sector);
        }
        if (this.rest !== null) {
            this.stale.push(this.rest);
        }
        this.sector = null;
        this.rest = null;
    }

    public hasSelection(): boolean {
        return this.selected !== DoomMapSectorViewer.NONE;
    }

    /** Whether one sector is selected, so that this viewer draws the map */
    public drawsTheMap(): boolean {
        return this.selected >= 0;
    }

    /** The selected sector, when there is only one, or null */
    public getSelectedSector(): DoomSector | null {
        return this.map === null || this.selected < 0 ? null : this.map.getSectors().get(this.selected);
    }

    /** Whether a sector, or all of them with -1, is what is selected */
    public isSelected(sector: number): boolean {
        return this.hasSelection() && this.selected === (sector < 0 ? DoomMapSectorViewer.ALL : sector);
    }

    /** Whether a wall of the selected sector scrolls */
    public hasScrollingSurfaces(): boolean {
        return this.sector !== null && this.sector.hasScrollingSurfaces();
    }

    /** Whether an image of the selected sector is animated */
    public hasAnimatedImages(): boolean {
        return this.sector !== null && this.sector.hasAnimatedImages();
    }

    /**
    The sector of the surface under the pointer, in any view of the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the sector among the sectors of the map, or -1 when there is none
    */
    public pick(camera: Camera, x: number, y: number): number {
        if (this.map === null || this.media === null) {
            return -1;
        }
        return new DoomMapWallPicker(this.map, this.media).pickSector(camera, x, y);
    }

    /**
    Puts a camera over the selected sectors, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public lookFromAbove(camera: Camera, minimum: Vector3Dd, maximum: Vector3Dd): void {
        const map = this.map;
        if (this.selected < 0 || map === null) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        let low: Vector3Dd | null = null;
        let high: Vector3Dd | null = null;
        for (let i = 0; i < map.getLines().size(); i++) {
            const line = map.getLines().get(i);
            if (map.getLineSector(i, 0) !== this.selected && map.getLineSector(i, 1) !== this.selected) {
                continue;
            }
            for (const vertex of [line.getStartVertex(), line.getEndVertex()]) {
                const point = map.getVertices().get(vertex);
                low = new Vector3Dd(
                    Math.min(low === null ? point.x() : low.x(), point.x()),
                    Math.min(low === null ? point.y() : low.y(), point.y()),
                    minimum.z(),
                );
                high = new Vector3Dd(
                    Math.max(high === null ? point.x() : high.x(), point.x()),
                    Math.max(high === null ? point.y() : high.y(), point.y()),
                    maximum.z(),
                );
            }
        }
        if (low === null || high === null) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        const margin = DoomMapSectorViewer.SECTOR_MARGIN;
        DoomViewerPlanView.frame(
            camera,
            new Vector3Dd(low.x() - margin, low.y() - margin, low.z()),
            new Vector3Dd(high.x() + margin, high.y() + margin, high.z()),
        );
    }

    /**
    Draws the map with its selected sector: first the sector with its surfaces, so that the rest of the map, drawn as
    the configuration says, is hidden behind it and not over it
    @param quality the configuration of the rest of the map
    @param tic the tic of the animations of the images, from 0
    */
    public async draw(
        gl: WebGL2RenderingContext,
        camera: Camera,
        quality: RendererConfiguration,
        tic: number,
    ): Promise<void> {
        this.releaseStale(gl);
        if (this.sector === null || this.rest === null) {
            return;
        }
        await this.sector.draw(gl, camera, DoomMapSectorViewer.surfacesOf(quality), tic);
        await this.rest.draw(gl, camera, quality, tic);
    }

    /**
    The configuration of a sector alone: the one of the viewer, with its surfaces and nothing else, which the viewer of
    the REJECT matrix also gives to its two sectors
    */
    public static surfacesOf(quality: RendererConfiguration): RendererConfiguration {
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

    /** Releases the GPU objects. PRE: the context that drew the sectors is the given one. */
    public dispose(gl: WebGL2RenderingContext): void {
        this.unselectAll();
        this.releaseStale(gl);
    }
}
