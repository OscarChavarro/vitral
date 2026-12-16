import { SimpleMaterial, type TriangleMesh } from "@vitral/base";
import type { WebGLMesh } from "../WebGLMeshRenderer.js";

/**
The C++ nested class `OpenGL4DoomSurfaceRenderer::Piece`.

A built mesh, with its GPU copy (null until it is drawn) and its materials.
The texture coordinates of a scrolling piece move with the tics (scrollTo)
*/
export class _WebGLDoomSurfaceRendererPiece {
    private readonly geometry: TriangleMesh | null;
    private gpuMesh: WebGLMesh | null;
    private readonly image: number;
    private readonly texturedMaterial: SimpleMaterial;
    private readonly plainMaterial: SimpleMaterial;
    // The width of the image of a scrolling piece, or 0
    private readonly scrollWidth: number;
    private scroll: number;

    public constructor(
        inGeometry: TriangleMesh | null = null,
        inImage = -1,
        inTextured: SimpleMaterial = new SimpleMaterial(),
        inPlain: SimpleMaterial = new SimpleMaterial(),
        inScrollWidth = 0,
    ) {
        this.geometry = inGeometry;
        this.gpuMesh = null;
        this.image = inImage;
        this.texturedMaterial = inTextured;
        this.plainMaterial = inPlain;
        this.scrollWidth = inScrollWidth;
        this.scroll = 0;
    }

    public getGeometry(): TriangleMesh | null {
        return this.geometry;
    }

    public getGpuMesh(): WebGLMesh | null {
        return this.gpuMesh;
    }

    public setGpuMesh(mesh: WebGLMesh | null): void {
        this.gpuMesh = mesh;
    }

    public isScrolling(): boolean {
        return this.scrollWidth > 0;
    }

    /**
    Moves the image of a scrolling piece to its place at a tic, one column further for each one
    @return whether the mesh changed, and then its GPU copy is old
    */
    public scrollTo(tic: number): boolean {
        const uvs = this.geometry === null ? null : this.geometry.getVertexUvs();
        if (this.scrollWidth <= 0 || uvs === null) {
            return false;
        }
        const next = tic % this.scrollWidth;
        if (next === this.scroll) {
            return false;
        }
        const step = (next - this.scroll) / this.scrollWidth;
        for (let i = 0; i < uvs.length; i += 2) {
            uvs[i] = uvs[i]! + step;
        }
        this.scroll = next;
        return true;
    }

    public getImage(): number {
        return this.image;
    }

    public getTexturedMaterial(): SimpleMaterial {
        return this.texturedMaterial;
    }

    public getPlainMaterial(): SimpleMaterial {
        return this.plainMaterial;
    }
}
