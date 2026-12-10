import {
    ColorRgb,
    DoomSurface,
    type ArrayList,
    type DoomBspLeafPolygons,
    type DoomMap,
    type DoomMapDynamicState,
    type DoomMapMedia,
} from "@vitral/base";
import type { WebGLChainedRenderer } from "../WebGLChainedRenderer.js";
import { WebGLDoomFlatRenderer } from "./WebGLDoomFlatRenderer.js";
import type { WebGLDoomImageRenderer } from "./WebGLDoomImageRenderer.js";

/**
Port of `cpp/opengl4` `OpenGL4DoomFloorRenderer`.

A link of the chain of renderers of a map of the Doom engine that draws its
floors, brown when they have no image
*/
export class WebGLDoomFloorRenderer extends WebGLDoomFlatRenderer {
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
            DoomSurface.FLOOR,
            new ColorRgb(1.0, 0.85, 0.7),
            inNext,
        );
    }
}
