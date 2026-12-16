import {
    ArrayList,
    CubemapBackground,
    DoomMapDynamicState,
    DoomMapSurfaces,
    DoomSkyFaces,
    type Camera,
    type DoomMap,
    type DoomMapMedia,
    type DoomMapThing,
    type RendererConfiguration,
} from "@vitral/base";
import { WebGLCubemapBackgroundRenderer } from "../../../render/webgl/WebGLCubemapBackgroundRenderer.js";
import { WebGLDoomRenderer } from "../../../render/webgl/doom/WebGLDoomRenderer.js";

/**
 * Port of `cpp/testsuite/OpenGL4Examples/DoomExample` `DoomMapScene`.
 *
 * A map that the viewer shows: the map and its things, its state, which does
 * not change (the doors stay closed and the lifts up: there is no game), and
 * what is drawn of it, as a chain of renderers: its sky, a `CubemapBackground`
 * made from the sky texture (`DoomSkyFaces`), and then its surfaces with their
 * images (`WebGLDoomRenderer`, a chain of the walls, the floors and the
 * ceilings, none of them movable nor outlined).
 */
export class DoomMapScene {
    /** The size of each face of the sky, in texels: a quarter of a turn of the sky texture */
    static readonly SKY_FACE_SIZE = 256;

    private readonly map: DoomMap;
    private readonly things: ArrayList<DoomMapThing>;
    private readonly media: DoomMapMedia;
    private readonly state: DoomMapDynamicState;
    private readonly renderer: WebGLDoomRenderer;
    private readonly skyFaces: DoomSkyFaces;
    private readonly background: CubemapBackground;
    private readonly backgroundRenderer: WebGLCubemapBackgroundRenderer;

    /**
     * @param media the images of the map, taken by the scene
     * @param camera the camera of the background, not owned
     */
    constructor(map: DoomMap, things: ArrayList<DoomMapThing>, media: DoomMapMedia, camera: Camera) {
        this.map = map;
        this.things = new ArrayList<DoomMapThing>(things);
        this.media = media;
        this.state = new DoomMapDynamicState(this.map);
        this.renderer = new WebGLDoomRenderer(
            this.map,
            this.media,
            this.state,
            DoomMapScene.noneOf(map.getSectors().size()),
            DoomMapScene.noneOf(map.getLines().size()),
            null,
        );
        this.skyFaces = new DoomSkyFaces(media.getSky(), media.getPalette(), DoomMapScene.SKY_FACE_SIZE);
        this.background = new CubemapBackground(
            camera,
            this.skyFaces.getFace(DoomSkyFaces.FRONT),
            this.skyFaces.getFace(DoomSkyFaces.RIGHT),
            this.skyFaces.getFace(DoomSkyFaces.BACK),
            this.skyFaces.getFace(DoomSkyFaces.LEFT),
            this.skyFaces.getFace(DoomSkyFaces.DOWN),
            this.skyFaces.getFace(DoomSkyFaces.UP),
        );
        this.backgroundRenderer = new WebGLCubemapBackgroundRenderer(this.background, this.renderer);
    }

    /** A list of flags, all of them false */
    private static noneOf(count: number): ArrayList<boolean> {
        const flags = new ArrayList<boolean>();
        for (let i = 0; i < count; i++) {
            flags.add(false);
        }
        return flags;
    }

    getMap(): DoomMap {
        return this.map;
    }

    getThings(): ArrayList<DoomMapThing> {
        return this.things;
    }

    getMedia(): DoomMapMedia {
        return this.media;
    }

    getRenderer(): WebGLDoomRenderer {
        return this.renderer;
    }

    /** The surfaces that the renderer draws, made again each time */
    createSurfaces(): DoomMapSurfaces {
        return new DoomMapSurfaces(this.map, this.media);
    }

    /** The sky is the first link of the chain of renderers, and the map the next one */
    async draw(gl: WebGL2RenderingContext, camera: Camera, quality: RendererConfiguration): Promise<void> {
        await this.backgroundRenderer.draw(gl, camera, quality);
    }

    /** Draws the map alone, over what is behind it */
    async drawWithoutSky(gl: WebGL2RenderingContext, camera: Camera, quality: RendererConfiguration): Promise<void> {
        await this.renderer.draw(gl, camera, quality);
    }

    /** Releases the GPU copies of what was drawn. PRE: the context that drew it is the given one. */
    dispose(gl: WebGL2RenderingContext): void {
        this.backgroundRenderer.release(gl);
        WebGLDoomRenderer.dispose(gl);
    }
}
