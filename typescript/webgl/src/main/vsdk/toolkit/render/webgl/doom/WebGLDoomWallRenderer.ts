import {
    ArrayList,
    ColorRgb,
    DoomSurface,
    type DoomBspLeafPolygons,
    type DoomMap,
    type DoomMapDynamicState,
    type DoomMapMedia,
    type DoomMapSurfaces,
} from "@vitral/base";
import type { WebGLChainedRenderer } from "../WebGLChainedRenderer.js";
import type { WebGLDoomImageRenderer } from "./WebGLDoomImageRenderer.js";
import { WebGLDoomSurfaceRenderer } from "./WebGLDoomSurfaceRenderer.js";

/**
Port of `cpp/opengl4` `OpenGL4DoomWallRenderer`.

A link of the chain of renderers of a map of the Doom engine that draws the
walls of its segs (the upper, middle and lower parts that DoomMapSurfaces
makes of them), gray when they have no image. A seg depends on its front
sector and on its back one, and goes with the group of its front sector
when it has one of its own, or else with the group of its back sector.
*/
export class WebGLDoomWallRenderer extends WebGLDoomSurfaceRenderer {
    /**
    As WebGLDoomSurfaceRenderer
    */
    public constructor(
        inMap: DoomMap,
        inMedia: DoomMapMedia,
        inState: DoomMapDynamicState,
        inPolygons: DoomBspLeafPolygons,
        inImages: WebGLDoomImageRenderer,
        movable: ArrayList<boolean>,
        inNext: WebGLChainedRenderer | null,
    ) {
        super(
            inMap,
            inMedia,
            inState,
            inPolygons,
            inImages,
            movable,
            DoomSurface.WALL,
            new ColorRgb(0.9, 0.9, 0.9),
            inNext,
        );
        this.buildAll(null);
    }

    protected getElementCount(): number {
        return this.getMap().getLineSegments().size();
    }

    protected addSectorsOf(element: number, sectors: ArrayList<number>): void {
        sectors.add(this.getMap().getLineSegmentFrontSector(element));
        sectors.add(this.getMap().getLineSegmentBackSector(element));
    }

    protected surfacesOf(elements: ArrayList<number>): DoomMapSurfaces {
        return this.buildSurfaces(new ArrayList<number>(), elements);
    }
}
