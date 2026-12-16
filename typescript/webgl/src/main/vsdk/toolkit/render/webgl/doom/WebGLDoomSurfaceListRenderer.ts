import {
    ArrayList,
    ColorRgb,
    DoomMapSurfaces,
    DoomPictureAnimationRange,
    DoomSurface,
    GeometryTessellator,
    Matrix4x4d,
    SimpleMaterial,
    type Camera,
    type RendererConfiguration,
} from "@vitral/base";
import { WebGLMeshBuilder } from "../WebGLMeshBuilder.js";
import { WebGLMeshRenderer } from "../WebGLMeshRenderer.js";
import { _WebGLDoomSurfaceRendererBatch } from "./_WebGLDoomSurfaceRendererBatch.js";
import { _WebGLDoomSurfaceRendererPiece } from "./_WebGLDoomSurfaceRendererPiece.js";
import type { WebGLDoomImageRenderer } from "./WebGLDoomImageRenderer.js";

/**
Draws some surfaces of a map of the Doom engine (a DoomMapSurfaces, such as the
ones of a sector, `DoomMapSurfaces.ofSector`) with the images of the map, as
the chain of WebGLDoomRenderer draws all of them: one mesh for each kind,
image, light level and scroll, tinted as the floors, the ceilings and the
walls of that chain when the textures are off or the image is missing, with
the animated images and the walls that scroll as they are at a tic. It is not
a link of a chain: its owner draws it with the configuration it wants, so
that a part of a map may be drawn in another way than the rest.

It keeps the GPU copies of its meshes: release them with the context that
drew them.
*/
export class WebGLDoomSurfaceListRenderer {
    /** The tints of the floors, the ceilings and the walls, as their renderers have them */
    private static readonly FLOOR_TINT = new ColorRgb(1.0, 0.85, 0.7);
    private static readonly CEILING_TINT = new ColorRgb(0.75, 0.8, 1.0);
    private static readonly WALL_TINT = new ColorRgb(0.9, 0.9, 0.9);

    private readonly images: WebGLDoomImageRenderer;
    private readonly pieces: ArrayList<_WebGLDoomSurfaceRendererPiece>;
    private triangleCount: number;

    /**
    @param surfaces the surfaces to draw, as they are now
    @param inImages the images of the map, which must outlive the renderer
    */
    public constructor(surfaces: DoomMapSurfaces, inImages: WebGLDoomImageRenderer) {
        this.images = inImages;
        this.pieces = new ArrayList<_WebGLDoomSurfaceRendererPiece>();
        this.triangleCount = 0;
        const kinds = [DoomSurface.FLOOR, DoomSurface.CEILING, DoomSurface.WALL];
        for (const kind of kinds) {
            this.build(surfaces, kind);
        }
    }

    public getTriangleCount(): number {
        return this.triangleCount;
    }

    /**
    Whether some surface scrolls
    */
    public hasScrollingSurfaces(): boolean {
        for (let i = 0; i < this.pieces.size(); i++) {
            if (this.pieces.get(i).isScrolling()) {
                return true;
            }
        }
        return false;
    }

    /**
    Whether some image is a frame of an animation, which changes every DoomPictureAnimationRange.TICS_PER_FRAME tics
    */
    public hasAnimatedImages(): boolean {
        for (let i = 0; i < this.pieces.size(); i++) {
            const image = this.pieces.get(i).getImage();
            if (
                this.images.frameAt(image, DoomPictureAnimationRange.TICS_PER_FRAME) !== this.images.frameAt(image, 0)
            ) {
                return true;
            }
        }
        return false;
    }

    /**
    The meshes of the surfaces of a kind, one for each image, light level and scroll
    */
    private build(surfaces: DoomMapSurfaces, kind: number): void {
        const levels = DoomMapSurfaces.LIGHT_LEVELS;
        // The batch of each image (the first one for no image), light level and scroll, or -1
        const batchOf = new ArrayList<number>();
        for (let i = 0; i < 2 * (this.images.getImageCount() + 1) * levels; i++) {
            batchOf.add(-1);
        }
        const batches = new ArrayList<_WebGLDoomSurfaceRendererBatch>();
        for (let i = 0; i < surfaces.getSurfaceCount(); i++) {
            const surface = surfaces.getSurface(i);
            if (surface.getKind() !== kind) {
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
        const tint =
            kind === DoomSurface.FLOOR
                ? WebGLDoomSurfaceListRenderer.FLOOR_TINT
                : kind === DoomSurface.CEILING
                  ? WebGLDoomSurfaceListRenderer.CEILING_TINT
                  : WebGLDoomSurfaceListRenderer.WALL_TINT;
        for (let i = 0; i < batches.size(); i++) {
            const batch = batches.get(i);
            const mesh = batch.toMesh();
            const picture = this.images.getImage(batch.getImage());
            this.triangleCount += mesh.getNumTriangles();
            this.pieces.add(
                new _WebGLDoomSurfaceRendererPiece(
                    mesh,
                    batch.getImage(),
                    WebGLDoomSurfaceListRenderer.texturedMaterialOf(batch.getLightLevel()),
                    WebGLDoomSurfaceListRenderer.plainMaterialOf(tint, batch.getLightLevel()),
                    batch.isScrolling() && picture !== null ? picture.getXSize() : 0,
                ),
            );
        }
    }

    /**
    A light level of 0 still shows the surface a little
    */
    private static levelOf(light: number): number {
        return 0.1 + (0.9 * light) / (DoomMapSurfaces.LIGHT_LEVELS - 1.0);
    }

    private static plainMaterialOf(tint: ColorRgb, light: number): SimpleMaterial {
        const level = WebGLDoomSurfaceListRenderer.levelOf(light);
        const color = new ColorRgb(tint.r() * level, tint.g() * level, tint.b() * level);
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
        const level = WebGLDoomSurfaceListRenderer.levelOf(light);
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

    /**
    Draws the surfaces with a configuration, with the images as they are at a tic, from 0
    */
    public async draw(
        gl: WebGL2RenderingContext,
        camera: Camera,
        quality: RendererConfiguration,
        tic: number,
    ): Promise<void> {
        const identity = Matrix4x4d.identityMatrix();
        for (let i = 0; i < this.pieces.size(); i++) {
            const piece = this.pieces.get(i);
            if (quality.isTextureSet() && piece.scrollTo(tic) && piece.getGpuMesh() !== null) {
                WebGLMeshRenderer.release(gl, piece.getGpuMesh());
                piece.setGpuMesh(null);
            }
            if (piece.getGpuMesh() === null) {
                piece.setGpuMesh(WebGLMeshBuilder.toMesh(GeometryTessellator.tessellate(piece.getGeometry(), true)));
                if (piece.getGpuMesh() === null) {
                    continue;
                }
            }
            const texture = quality.isTextureSet()
                ? this.images.activate(gl, this.images.frameAt(piece.getImage(), tic))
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

    /** Releases the GPU copies of the meshes. PRE: the context that drew them is the given one. */
    public release(gl: WebGL2RenderingContext): void {
        for (let i = 0; i < this.pieces.size(); i++) {
            const piece = this.pieces.get(i);
            if (piece.getGpuMesh() !== null) {
                WebGLMeshRenderer.release(gl, piece.getGpuMesh());
                piece.setGpuMesh(null);
            }
        }
    }
}
