import {
    ArrayList,
    type ColorRgb,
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
Port of `cpp/opengl4` `OpenGL4DoomFlatRenderer`.

A link of the chain of renderers of a map of the Doom engine that draws the
flats of one kind (floors or ceilings) of its sub sectors: the convex
polygon of each sub sector (DoomBspLeafPolygons) at the height of its
sector. A sub sector depends on its sector only.
*/
export abstract class WebGLDoomFlatRenderer extends WebGLDoomSurfaceRenderer {
    /**
    The renderer of the flats of a kind (DoomSurface.FLOOR or CEILING), as WebGLDoomSurfaceRenderer
    */
    protected constructor(
        inMap: DoomMap,
        inMedia: DoomMapMedia,
        inState: DoomMapDynamicState,
        inPolygons: DoomBspLeafPolygons,
        inImages: WebGLDoomImageRenderer,
        movable: ArrayList<boolean>,
        inKind: number,
        inTint: ColorRgb,
        inNext: WebGLChainedRenderer | null,
    ) {
        super(inMap, inMedia, inState, inPolygons, inImages, movable, inKind, inTint, inNext);
        this.buildAll(null);
    }

    protected getElementCount(): number {
        return this.getMap().getLeaves().size();
    }

    protected addSectorsOf(element: number, sectors: ArrayList<number>): void {
        sectors.add(this.getMap().getLeafSector(element));
    }

    protected surfacesOf(elements: ArrayList<number>): DoomMapSurfaces {
        return this.buildSurfaces(elements, new ArrayList<number>());
    }
}
