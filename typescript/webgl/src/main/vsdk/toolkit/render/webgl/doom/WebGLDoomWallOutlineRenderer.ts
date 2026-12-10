import {
    ArrayList,
    DoomMapSurfaces,
    type Camera,
    type ColorRgb,
    type DoomBspLeafPolygons,
    type DoomMap,
    type DoomMapDynamicState,
    type DoomMapMedia,
    type RendererConfiguration,
} from "@vitral/base";
import { WebGLChainedRenderer } from "../WebGLChainedRenderer.js";
import { WebGLLineRenderer } from "../WebGLLineRenderer.js";

/**
Port of `cpp/opengl4` `OpenGL4DoomWallOutlineRenderer`.

A link of the chain of renderers of a map of the Doom engine that draws, in
a color, the outlines of the walls of some lines (the edges of the parts that
DoomMapSurfaces makes of their segs), over the walls and whatever the
configuration says: with or without the textures, the wires or the surfaces.
The outlines follow the state of the map (DoomMapDynamicState): they are made again
when a sector on a side of the lines changes, as a door that opens.

The C++ `java::ArrayList<float>` of the ends and the colors are the
`Float32Array`s that WebGLLineRenderer takes, made from the ArrayLists.
*/
export class WebGLDoomWallOutlineRenderer extends WebGLChainedRenderer {
    // The width of the outlines, in pixels
    public static readonly LINE_WIDTH = 2.0;
    // How much nearer than the walls the outlines are drawn, in normalized device coordinates
    public static readonly DEPTH_BIAS = Math.fround(-1.0e-4);

    private readonly map: DoomMap;
    private readonly media: DoomMapMedia;
    private readonly state: DoomMapDynamicState;
    private readonly polygons: DoomBspLeafPolygons;
    private readonly color: ColorRgb;
    // The segs of the lines, and the sectors on their sides with their versions when the outlines were made
    private readonly segs: ArrayList<number>;
    private readonly sectors: ArrayList<number>;
    private readonly versions: ArrayList<number>;
    private built: boolean;
    // x, y and z of the ends of each edge, and r, g and b of each end
    private readonly positions: ArrayList<number>;
    private readonly colors: ArrayList<number>;

    /**
    The outlines of the lines whose flag is true (an element for each line of the map). The map, its media,
    its state and its polygons must outlive it.
    */
    public constructor(
        inMap: DoomMap,
        inMedia: DoomMapMedia,
        inState: DoomMapDynamicState,
        inPolygons: DoomBspLeafPolygons,
        outlined: ArrayList<boolean>,
        inColor: ColorRgb,
        inNext: WebGLChainedRenderer | null,
    ) {
        super(inNext);
        this.map = inMap;
        this.media = inMedia;
        this.state = inState;
        this.polygons = inPolygons;
        this.color = inColor;
        this.segs = new ArrayList<number>();
        this.sectors = new ArrayList<number>();
        this.versions = new ArrayList<number>();
        this.built = false;
        this.positions = new ArrayList<number>();
        this.colors = new ArrayList<number>();
        const all = this.map.getLineSegments();
        for (let seg = 0; seg < all.size(); seg++) {
            const line = all.get(seg).getLine();
            if (line < 0 || line >= outlined.size() || !outlined.get(line)) {
                continue;
            }
            this.segs.add(seg);
            this.addSector(this.map.getLineSegmentFrontSector(seg));
            this.addSector(this.map.getLineSegmentBackSector(seg));
        }
    }

    private addSector(sector: number): void {
        if (sector < 0) {
            return;
        }
        for (let i = 0; i < this.sectors.size(); i++) {
            if (this.sectors.get(i) === sector) {
                return;
            }
        }
        this.sectors.add(sector);
        this.versions.add(-1);
    }

    private changed(): boolean {
        for (let i = 0; i < this.sectors.size(); i++) {
            if (this.state.getVersion(this.sectors.get(i)) !== this.versions.get(i)) {
                return true;
            }
        }
        return false;
    }

    /**
    Makes the outlines of the walls as the state says they are now
    */
    private build(): void {
        for (let i = 0; i < this.sectors.size(); i++) {
            this.versions.set(i, this.state.getVersion(this.sectors.get(i)));
        }
        this.positions.clear();
        this.colors.clear();
        const surfaces = new DoomMapSurfaces(
            this.map,
            this.media,
            this.state,
            this.polygons,
            new ArrayList<number>(),
            this.segs,
        );
        for (let i = 0; i < surfaces.getSurfaceCount(); i++) {
            const vertices = surfaces.getSurface(i).getVertices();
            for (let j = 0; j < vertices.size(); j++) {
                const ends = [vertices.get(j), vertices.get((j + 1) % vertices.size())];
                for (let k = 0; k < 2; k++) {
                    this.positions.add(Math.fround(ends[k]!.x()));
                    this.positions.add(Math.fround(ends[k]!.y()));
                    this.positions.add(Math.fround(ends[k]!.z()));
                    this.colors.add(Math.fround(this.color.r()));
                    this.colors.add(Math.fround(this.color.g()));
                    this.colors.add(Math.fround(this.color.b()));
                }
            }
        }
        this.built = true;
    }

    protected async drawElements(
        gl: WebGL2RenderingContext,
        camera: Camera | null,
        _quality: RendererConfiguration | null,
    ): Promise<void> {
        if (camera === null || this.segs.size() === 0) {
            return;
        }
        if (!this.built || this.changed()) {
            this.build();
        }
        if (this.positions.size() > 0) {
            await WebGLLineRenderer.drawLines(
                gl,
                camera.calculateProjectionMatrix(),
                Float32Array.from(this.positions),
                Float32Array.from(this.colors),
                WebGLDoomWallOutlineRenderer.LINE_WIDTH,
                WebGLDoomWallOutlineRenderer.DEPTH_BIAS,
            );
        }
    }

    /**
    Nothing: WebGLLineRenderer keeps no copy of the outlines, and its buffers go with
    WebGLDoomRenderer.dispose
    */
    protected releaseElements(_gl: WebGL2RenderingContext): void {}
}
