import {
    ColorRgb,
    DoomBspLeafPolygons,
    Vector3Dd,
    type ArrayList,
    type Camera,
    type DoomMap,
    type DoomMapDynamicState,
    type DoomMapMedia,
    type RendererConfiguration,
} from "@vitral/base";
import { WebGLChainedRenderer } from "../WebGLChainedRenderer.js";
import { WebGLGeometryRenderer } from "../WebGLGeometryRenderer.js";
import { WebGLImageRenderer } from "../WebGLImageRenderer.js";
import { WebGLLineRenderer } from "../WebGLLineRenderer.js";
import { WebGLDoomCeilingRenderer } from "./WebGLDoomCeilingRenderer.js";
import { WebGLDoomFloorRenderer } from "./WebGLDoomFloorRenderer.js";
import { WebGLDoomImageRenderer } from "./WebGLDoomImageRenderer.js";
import { WebGLDoomWallOutlineRenderer } from "./WebGLDoomWallOutlineRenderer.js";
import { WebGLDoomWallRenderer } from "./WebGLDoomWallRenderer.js";

/**
Port of `cpp/opengl4` `OpenGL4DoomRenderer`.

Draws a map of the Doom engine with the WebGL renderers of VITRAL: the
surfaces of DoomMapSurfaces (floors, ceilings and the parts of the walls,
with the images placed as the engine places them), as a state of the map
(DoomMapDynamicState) says they are now. The x and y of the map are those of the
world and its heights are z, in map units.

It is a link of a chain of renderers (WebGLChainedRenderer) that is a
chain itself: the walls (WebGLDoomWallRenderer), then the floors
(WebGLDoomFloorRenderer), the ceilings (WebGLDoomCeilingRenderer), which
share the images of the map (WebGLDoomImageRenderer), and last the outlines
of the walls of some lines (WebGLDoomWallOutlineRenderer), always drawn. From above, the
floors show through the ceilings, as the backs of the surfaces are not drawn.
Release its GPU copies (release, through the chain) with the context that drew them.
*/
export class WebGLDoomRenderer extends WebGLChainedRenderer {
    // The color of the outlines of the walls
    public static readonly OUTLINE_COLOR = new ColorRgb(1.0, 0.8, 0.0);

    private readonly polygons: DoomBspLeafPolygons;
    private readonly images: WebGLDoomImageRenderer;
    // The links, from the last one
    private readonly outlines: WebGLDoomWallOutlineRenderer;
    private readonly ceilings: WebGLDoomCeilingRenderer;
    private readonly floors: WebGLDoomFloorRenderer;
    private readonly walls: WebGLDoomWallRenderer;
    private minimum: Vector3Dd;
    private maximum: Vector3Dd;

    /**
    The renderer of a map, its media and a state of it, which must outlive
    it, with a mesh group of its own for each sector that may move
    (the flags of movable, as the specials of a game say) and the outlines of
    the walls of the lines whose flag is true (as the secret doors of a game), followed by
    a next link (or null)
    */
    public constructor(
        inMap: DoomMap,
        inMedia: DoomMapMedia,
        inState: DoomMapDynamicState,
        movable: ArrayList<boolean>,
        outlined: ArrayList<boolean>,
        inNext: WebGLChainedRenderer | null,
    ) {
        super(inNext);
        this.polygons = new DoomBspLeafPolygons(inMap);
        this.images = new WebGLDoomImageRenderer(inMedia);
        this.outlines = new WebGLDoomWallOutlineRenderer(
            inMap,
            inMedia,
            inState,
            this.polygons,
            outlined,
            WebGLDoomRenderer.OUTLINE_COLOR,
            null,
        );
        this.ceilings = new WebGLDoomCeilingRenderer(
            inMap,
            inMedia,
            inState,
            this.polygons,
            this.images,
            movable,
            this.outlines,
        );
        this.floors = new WebGLDoomFloorRenderer(
            inMap,
            inMedia,
            inState,
            this.polygons,
            this.images,
            movable,
            this.ceilings,
        );
        this.walls = new WebGLDoomWallRenderer(
            inMap,
            inMedia,
            inState,
            this.polygons,
            this.images,
            movable,
            this.floors,
        );
        this.minimum = new Vector3Dd();
        this.maximum = new Vector3Dd();
        this.measure(inMap);
    }

    private measure(map: DoomMap): void {
        const vertices = map.getVertices();
        const sectors = map.getSectors();
        if (vertices.size() === 0 || sectors.size() === 0) {
            return;
        }
        let low = sectors.get(0).getFloorHeight();
        let high = sectors.get(0).getCeilingHeight();
        for (let i = 1; i < sectors.size(); i++) {
            low = sectors.get(i).getFloorHeight() < low ? sectors.get(i).getFloorHeight() : low;
            high = sectors.get(i).getCeilingHeight() > high ? sectors.get(i).getCeilingHeight() : high;
        }
        this.minimum = new Vector3Dd(vertices.get(0).x(), vertices.get(0).y(), low);
        this.maximum = new Vector3Dd(vertices.get(0).x(), vertices.get(0).y(), high);
        for (let i = 1; i < vertices.size(); i++) {
            const vertex = vertices.get(i);
            this.minimum = new Vector3Dd(
                vertex.x() < this.minimum.x() ? vertex.x() : this.minimum.x(),
                vertex.y() < this.minimum.y() ? vertex.y() : this.minimum.y(),
                low,
            );
            this.maximum = new Vector3Dd(
                vertex.x() > this.maximum.x() ? vertex.x() : this.maximum.x(),
                vertex.y() > this.maximum.y() ? vertex.y() : this.maximum.y(),
                high,
            );
        }
    }

    /**
    The corners of the box of the vertices of the map, from the lowest floor to the highest ceiling, as it started
    */
    public getMinimum(): Vector3Dd {
        return this.minimum;
    }

    public getMaximum(): Vector3Dd {
        return this.maximum;
    }

    /**
    Draws the animated images and the walls that scroll as they are at a tic, from 0
    */
    public setAnimationTic(tic: number): void {
        this.walls.setAnimationTic(tic);
        this.floors.setAnimationTic(tic);
        this.ceilings.setAnimationTic(tic);
    }

    /**
    Whether some wall scrolls, so that each tic is drawn in another way
    */
    public hasScrollingWalls(): boolean {
        return this.walls.hasScrollingSurfaces();
    }

    public getImages(): WebGLDoomImageRenderer {
        return this.images;
    }

    public getTriangleCount(): number {
        return this.walls.getTriangleCount() + this.floors.getTriangleCount() + this.ceilings.getTriangleCount();
    }

    /**
    The walls pass the request to the floors, these to the ceilings, and these to the outlines
    */
    protected async drawElements(
        gl: WebGL2RenderingContext,
        camera: Camera | null,
        quality: RendererConfiguration | null,
    ): Promise<void> {
        await this.walls.draw(gl, camera, quality);
    }

    protected releaseElements(gl: WebGL2RenderingContext): void {
        this.walls.release(gl);
    }

    /**
    Releases the meshes kept by VITRAL (as the ones of the sky) and the programs shared by all the renderers.
    PRE: the context that drew them is the given one.

    The C++ image renderer also releases the textures of every image; the
    WebGL textures go with their images (a WeakMap of each context). The
    buffers of the outlines are released here, with WebGLLineRenderer.
    */
    public static dispose(gl: WebGL2RenderingContext): void {
        // The meshes of the sky and the programs shared with them
        WebGLGeometryRenderer.dispose(gl);
        WebGLImageRenderer.dispose(gl);
        WebGLLineRenderer.release(gl);
    }
}
