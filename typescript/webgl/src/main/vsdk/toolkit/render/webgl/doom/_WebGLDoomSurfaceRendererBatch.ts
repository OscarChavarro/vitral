import { ArrayList, TriangleMesh, type DoomSurface } from "@vitral/base";

/**
The C++ nested class `OpenGL4DoomSurfaceRenderer::Batch`.

The surfaces of one image and one light level, all of them scrolling or none, while their mesh is built
*/
export class _WebGLDoomSurfaceRendererBatch {
    private readonly image: number;
    private readonly lightLevel: number;
    private readonly scrolling: boolean;
    private readonly positions: ArrayList<number>;
    private readonly uvs: ArrayList<number>;
    private readonly triangles: ArrayList<number>;

    public constructor(inImage = -1, inLightLevel = 0, inScrolling = false) {
        this.image = inImage;
        this.lightLevel = inLightLevel;
        this.scrolling = inScrolling;
        this.positions = new ArrayList<number>();
        this.uvs = new ArrayList<number>();
        this.triangles = new ArrayList<number>();
    }

    public getImage(): number {
        return this.image;
    }

    public getLightLevel(): number {
        return this.lightLevel;
    }

    public isScrolling(): boolean {
        return this.scrolling;
    }

    /**
    A convex polygon, as a fan of triangles from its first vertex, its texels divided by the size of its image
    */
    public addSurface(surface: DoomSurface, width: number, height: number): void {
        const polygon = surface.getVertices();
        const texels = surface.getTexels();
        const first = Math.trunc(this.positions.size() / 3);
        for (let i = 0; i < polygon.size(); i++) {
            this.positions.add(polygon.get(i).x());
            this.positions.add(polygon.get(i).y());
            this.positions.add(polygon.get(i).z());
            this.uvs.add(width > 0 ? texels.get(i).x() / width : 0.0);
            // The rows of the images of VITRAL go up from t = 0
            this.uvs.add(height > 0 ? 1.0 - texels.get(i).y() / height : 0.0);
        }
        for (let i = 1; i + 1 < polygon.size(); i++) {
            this.triangles.add(first);
            this.triangles.add(first + i);
            this.triangles.add(first + i + 1);
        }
    }

    public toMesh(): TriangleMesh {
        const mesh = new TriangleMesh();
        mesh.initVertexPositionsArray(Math.trunc(this.positions.size() / 3));
        const meshPositions = mesh.getVertexPositions()!;
        for (let i = 0; i < this.positions.size(); i++) {
            meshPositions[i] = this.positions.get(i);
        }
        mesh.initVertexUvsArray();
        const meshUvs = mesh.getVertexUvs()!;
        for (let i = 0; i < this.uvs.size(); i++) {
            meshUvs[i] = this.uvs.get(i);
        }
        mesh.initTriangleArrays(Math.trunc(this.triangles.size() / 3));
        const meshTriangles = mesh.getTriangleIndexes()!;
        for (let i = 0; i < this.triangles.size(); i++) {
            meshTriangles[i] = this.triangles.get(i);
        }
        mesh.calculateNormals();
        return mesh;
    }
}
