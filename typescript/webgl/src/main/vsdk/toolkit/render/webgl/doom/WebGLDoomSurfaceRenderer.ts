import {
    ArrayList,
    ColorRgb,
    DoomMap,
    DoomMapSurfaces,
    DoomSectorMeshGroups,
    GeometryTessellator,
    Matrix4x4d,
    SimpleMaterial,
    type Camera,
    type DoomBspLeafPolygons,
    type DoomMapDynamicState,
    type DoomMapMedia,
    type RendererConfiguration,
} from "@vitral/base";
import { WebGLChainedRenderer } from "../WebGLChainedRenderer.js";
import { WebGLMeshBuilder } from "../WebGLMeshBuilder.js";
import { WebGLMeshRenderer } from "../WebGLMeshRenderer.js";
import { _WebGLDoomSurfaceRendererBatch } from "./_WebGLDoomSurfaceRendererBatch.js";
import { _WebGLDoomSurfaceRendererPiece } from "./_WebGLDoomSurfaceRendererPiece.js";
import type { WebGLDoomImageRenderer } from "./WebGLDoomImageRenderer.js";

/**
Port of `cpp/opengl4` `OpenGL4DoomSurfaceRenderer`.

A link of the chain of renderers of a map of the Doom engine that draws the
surfaces of one kind (DoomSurface.FLOOR, CEILING or WALL) of the elements
of the map it is responsible for (sub sectors or segs), as a state of the
map (DoomMapDynamicState) says they are now. A concrete renderer says which are its
elements, the sectors each one depends on and how its surfaces are made.

Each mesh holds the surfaces of one image and one light level. With the
textures of the configuration on, its material is a gray of that level that
the image multiplies, with the textures repeated; with them off (or for a
surface whose image is missing), the tint of the renderer at that level.
Every surface faces the side the player sees it from, and its back is not
drawn.

The images that are frames of an animation, and the surfaces that scroll
(DoomSurface.isScrolling), are drawn as they are at a tic (setAnimationTic).

The elements are split in the groups of DoomSectorMeshGroups: an element
goes with the group of the first sector it depends on that has a group of
its own, or else with the static group 0. When a sector changes, the meshes
of the groups that depend on it are built again, and when a sector gets a
group of its own, every group is. The renderer keeps the GPU copies of its meshes: release them
with the context that drew them.

The nested classes `Batch` and `Piece` are `_WebGLDoomSurfaceRendererBatch`
and `_WebGLDoomSurfaceRendererPiece`. The constructors build the meshes
without a context, when no GPU copy exists yet: `buildAll` and `build` take
the context, or null there. C++ deletes the meshes in `deleteGroup` and in its
destructor; here the garbage collector does.
*/
export abstract class WebGLDoomSurfaceRenderer extends WebGLChainedRenderer {
    private readonly map: DoomMap;
    private readonly media: DoomMapMedia;
    private readonly state: DoomMapDynamicState;
    private readonly polygons: DoomBspLeafPolygons;
    private readonly images: WebGLDoomImageRenderer;
    private readonly kind: number;
    private readonly tint: ColorRgb;
    private readonly meshGroups: DoomSectorMeshGroups;
    // The pieces of each group
    private readonly groups: ArrayList<ArrayList<_WebGLDoomSurfaceRendererPiece>>;
    // The groups whose elements depend on each sector
    private readonly touching: ArrayList<ArrayList<number>>;
    private triangleCount: number;
    private animationTic: number;

    /**
    The renderer of the surfaces of a kind, drawn with a tint when they have no image, with a group for each
    sector that may move (the flags of movable, as the specials of a game say). The map, its media, its state,
    its polygons and the images must outlive it.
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
        super(inNext);
        this.map = inMap;
        this.media = inMedia;
        this.state = inState;
        this.polygons = inPolygons;
        this.images = inImages;
        this.kind = inKind;
        this.tint = inTint;
        this.meshGroups = new DoomSectorMeshGroups(inState, movable);
        this.groups = new ArrayList<ArrayList<_WebGLDoomSurfaceRendererPiece>>();
        this.touching = new ArrayList<ArrayList<number>>();
        this.triangleCount = 0;
        this.animationTic = 0;
    }

    protected getMap(): DoomMap {
        return this.map;
    }

    /**
    The tic, from 0, of the animations of the images
    */
    public setAnimationTic(tic: number): void {
        this.animationTic = tic;
    }

    /**
    Whether some surface scrolls
    */
    public hasScrollingSurfaces(): boolean {
        for (let i = 0; i < this.groups.size(); i++) {
            for (let j = 0; j < this.groups.get(i).size(); j++) {
                if (this.groups.get(i).get(j).isScrolling()) {
                    return true;
                }
            }
        }
        return false;
    }

    public getTriangleCount(): number {
        return this.triangleCount;
    }

    /**
    The number of the elements of the map that this renderer draws
    */
    protected abstract getElementCount(): number;

    /**
    Adds the sectors whose changes move the surfaces of an element, the one that decides its group first
    */
    protected abstract addSectorsOf(element: number, sectors: ArrayList<number>): void;

    /**
    The surfaces of some elements
    */
    protected abstract surfacesOf(elements: ArrayList<number>): DoomMapSurfaces;

    /**
    Builds the meshes of every group: the constructor of each concrete renderer calls it, with no context
    */
    protected buildAll(gl: WebGL2RenderingContext | null): void {
        for (let i = 0; i < this.groups.size(); i++) {
            this.releaseGroup(gl, i);
            this.deleteGroup(i);
        }
        this.groups.clear();
        this.triangleCount = 0;
        for (let i = 0; i < this.meshGroups.getGroupCount(); i++) {
            this.groups.add(new ArrayList<_WebGLDoomSurfaceRendererPiece>());
        }
        this.findTouching();
        for (let i = 0; i < this.groups.size(); i++) {
            this.build(gl, i);
        }
    }

    /**
    The surfaces of some sub sectors and segs, as the state says they are now
    */
    protected buildSurfaces(subSectors: ArrayList<number>, segs: ArrayList<number>): DoomMapSurfaces {
        return new DoomMapSurfaces(this.map, this.media, this.state, this.polygons, subSectors, segs);
    }

    private groupOf(element: number): number {
        const sectors = new ArrayList<number>();
        this.addSectorsOf(element, sectors);
        for (let i = 0; i < sectors.size(); i++) {
            if (sectors.get(i) !== DoomMap.NO_SECTOR && this.meshGroups.getGroupOf(sectors.get(i)) !== 0) {
                return this.meshGroups.getGroupOf(sectors.get(i));
            }
        }
        return 0;
    }

    private findTouching(): void {
        this.touching.clear();
        for (let i = 0; i < this.state.getSectorCount(); i++) {
            this.touching.add(new ArrayList<number>());
        }
        for (let element = 0; element < this.getElementCount(); element++) {
            const group = this.groupOf(element);
            if (group === 0) {
                continue;
            }
            const sectors = new ArrayList<number>();
            this.addSectorsOf(element, sectors);
            for (let k = 0; k < sectors.size(); k++) {
                if (sectors.get(k) === DoomMap.NO_SECTOR) {
                    continue;
                }
                const along = this.touching.get(sectors.get(k));
                let known = false;
                for (let j = 0; j < along.size() && !known; j++) {
                    known = along.get(j) === group;
                }
                if (!known) {
                    along.add(group);
                }
            }
        }
    }

    /**
    Releases the GPU copies of a group; with no context there are none
    */
    private releaseGroup(gl: WebGL2RenderingContext | null, group: number): void {
        const pieces = this.groups.get(group);
        for (let i = 0; i < pieces.size(); i++) {
            if (pieces.get(i).getGpuMesh() !== null) {
                if (gl !== null) {
                    WebGLMeshRenderer.release(gl, pieces.get(i).getGpuMesh());
                }
                pieces.get(i).setGpuMesh(null);
            }
        }
    }

    private deleteGroup(group: number): void {
        const pieces = this.groups.get(group);
        for (let i = 0; i < pieces.size(); i++) {
            this.triangleCount -= pieces.get(i).getGeometry()!.getNumTriangles();
        }
        pieces.clear();
    }

    /**
    Builds the meshes of a group again, releasing its GPU copies
    */
    private build(gl: WebGL2RenderingContext | null, group: number): void {
        this.releaseGroup(gl, group);
        this.deleteGroup(group);
        const elements = new ArrayList<number>();
        for (let i = 0; i < this.getElementCount(); i++) {
            if (this.groupOf(i) === group) {
                elements.add(i);
            }
        }
        const surfaces = this.surfacesOf(elements);
        // The batch of each image (the first one for no image), light level and scroll, or -1
        const levels = DoomMapSurfaces.LIGHT_LEVELS;
        const batchOf = new ArrayList<number>();
        for (let i = 0; i < 2 * (this.images.getImageCount() + 1) * levels; i++) {
            batchOf.add(-1);
        }
        const batches = new ArrayList<_WebGLDoomSurfaceRendererBatch>();
        for (let i = 0; i < surfaces.getSurfaceCount(); i++) {
            const surface = surfaces.getSurface(i);
            if (surface.getKind() !== this.kind) {
                continue;
            }
            const image = this.images.imageOf(surface);
            const slot = 2 * ((image + 1) * levels + surface.getLightLevel()) + (surface.isScrolling() ? 1 : 0);
            if (batchOf.get(slot) < 0) {
                batchOf.set(slot, batches.size());
                batches.add(new _WebGLDoomSurfaceRendererBatch(image, surface.getLightLevel(), surface.isScrolling()));
            }
            const picture = this.images.getImage(image);
            batches
                .get(batchOf.get(slot))
                .addSurface(
                    surface,
                    picture === null ? 0 : picture.getXSize(),
                    picture === null ? 0 : picture.getYSize(),
                );
        }
        const pieces = this.groups.get(group);
        for (let i = 0; i < batches.size(); i++) {
            const mesh = batches.get(i).toMesh();
            const picture = this.images.getImage(batches.get(i).getImage());
            this.triangleCount += mesh.getNumTriangles();
            pieces.add(
                new _WebGLDoomSurfaceRendererPiece(
                    mesh,
                    batches.get(i).getImage(),
                    WebGLDoomSurfaceRenderer.texturedMaterialOf(batches.get(i).getLightLevel()),
                    this.plainMaterialOf(batches.get(i).getLightLevel()),
                    batches.get(i).isScrolling() && picture !== null ? picture.getXSize() : 0,
                ),
            );
        }
    }

    /**
    Builds again what changed in the state
    */
    private update(gl: WebGL2RenderingContext): void {
        const changed = new ArrayList<number>();
        if (this.meshGroups.update(this.state, changed)) {
            this.buildAll(gl);
            return;
        }
        const dirty = new ArrayList<boolean>();
        for (let i = 0; i < this.groups.size(); i++) {
            dirty.add(false);
        }
        for (let i = 0; i < changed.size(); i++) {
            const along = this.touching.get(changed.get(i));
            for (let j = 0; j < along.size(); j++) {
                dirty.set(along.get(j), true);
            }
        }
        for (let i = 0; i < dirty.size(); i++) {
            if (dirty.get(i)) {
                this.build(gl, i);
            }
        }
    }

    /**
    A light level of 0 still shows the surface a little
    */
    private plainMaterialOf(light: number): SimpleMaterial {
        const level = 0.1 + (0.9 * light) / (DoomMapSurfaces.LIGHT_LEVELS - 1.0);
        const color = new ColorRgb(this.tint.r() * level, this.tint.g() * level, this.tint.b() * level);
        return new SimpleMaterial(
            "doom",
            new ColorRgb(0.4 * color.r(), 0.4 * color.g(), 0.4 * color.b()),
            new ColorRgb(0.7 * color.r(), 0.7 * color.g(), 0.7 * color.b()),
            new ColorRgb(0.0, 0.0, 0.0),
            false,
            0.0,
            0.0,
            1.0,
            1.0,
        );
    }

    private static texturedMaterialOf(light: number): SimpleMaterial {
        const level = 0.1 + (0.9 * light) / (DoomMapSurfaces.LIGHT_LEVELS - 1.0);
        return new SimpleMaterial(
            "doom",
            new ColorRgb(0.4 * level, 0.4 * level, 0.4 * level),
            new ColorRgb(level, level, level),
            new ColorRgb(0.0, 0.0, 0.0),
            false,
            0.0,
            0.0,
            1.0,
            1.0,
        );
    }

    protected async drawElements(
        gl: WebGL2RenderingContext,
        camera: Camera | null,
        quality: RendererConfiguration | null,
    ): Promise<void> {
        if (camera === null || quality === null) {
            return;
        }
        this.update(gl);
        const identity = Matrix4x4d.identityMatrix();
        for (let g = 0; g < this.groups.size(); g++) {
            const pieces = this.groups.get(g);
            for (let i = 0; i < pieces.size(); i++) {
                const piece = pieces.get(i);
                if (quality.isTextureSet() && piece.scrollTo(this.animationTic) && piece.getGpuMesh() !== null) {
                    WebGLMeshRenderer.release(gl, piece.getGpuMesh());
                    piece.setGpuMesh(null);
                }
                if (piece.getGpuMesh() === null) {
                    const arrays = GeometryTessellator.tessellate(piece.getGeometry(), true);
                    piece.setGpuMesh(WebGLMeshBuilder.toMesh(arrays));
                    if (piece.getGpuMesh() === null) {
                        continue;
                    }
                }
                const texture = quality.isTextureSet()
                    ? this.images.activate(gl, this.images.frameAt(piece.getImage(), this.animationTic))
                    : null;
                await WebGLMeshRenderer.draw(
                    gl,
                    piece.getGpuMesh(),
                    piece.getGeometry(),
                    camera,
                    null,
                    texture !== null ? piece.getTexturedMaterial() : piece.getPlainMaterial(),
                    quality,
                    texture,
                    null,
                    identity,
                );
            }
        }
    }

    protected releaseElements(gl: WebGL2RenderingContext): void {
        for (let i = 0; i < this.groups.size(); i++) {
            this.releaseGroup(gl, i);
        }
    }
}
