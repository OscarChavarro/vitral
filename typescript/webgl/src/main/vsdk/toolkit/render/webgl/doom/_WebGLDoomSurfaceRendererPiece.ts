import { SimpleMaterial, type TriangleMesh } from "@vitral/base";
import type { WebGLMesh } from "../WebGLMeshRenderer.js";

/**
The C++ nested class `OpenGL4DoomSurfaceRenderer::Piece`.

A built mesh, with its GPU copy (null until it is drawn) and its materials
*/
export class _WebGLDoomSurfaceRendererPiece {
    private readonly geometry: TriangleMesh | null;
    private gpuMesh: WebGLMesh | null;
    private readonly image: number;
    private readonly texturedMaterial: SimpleMaterial;
    private readonly plainMaterial: SimpleMaterial;

    public constructor(
        inGeometry: TriangleMesh | null = null,
        inImage = -1,
        inTextured: SimpleMaterial = new SimpleMaterial(),
        inPlain: SimpleMaterial = new SimpleMaterial(),
    ) {
        this.geometry = inGeometry;
        this.gpuMesh = null;
        this.image = inImage;
        this.texturedMaterial = inTextured;
        this.plainMaterial = inPlain;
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
