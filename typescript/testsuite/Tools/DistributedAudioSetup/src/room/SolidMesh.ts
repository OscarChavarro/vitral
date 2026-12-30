import { PolyhedralBoundedSolidShading, Vector3Dd, type PolyhedralBoundedSolid } from "@vitral/base";
import { WebGLPolyhedralBoundedSolidRenderer } from "@vitral/webgl";

/** The triangles of a solid: x, y, z of each vertex and of its normal, three vertices for each triangle */
export interface SolidMeshArrays {
    readonly positions: Float64Array;
    readonly normals: Float64Array;
}

/**
Triangulates a solid once, as `WebGLPolyhedralBoundedSolidRenderer` does for each frame because the solids of an
editor change. The normals of neighbor faces are joined when their angle is small, so that a circle of many sides
looks round and an edge looks sharp.
*/
export class SolidMesh {
    private static readonly SMOOTHING_THRESHOLD_DEGREES = 30.0;

    private constructor() {}

    public static triangulate(solid: PolyhedralBoundedSolid): SolidMeshArrays {
        const vertexNormals = PolyhedralBoundedSolidShading.buildSmoothedVertexNormals(solid);
        const positions: number[] = [];
        const normals: number[] = [];
        for (let face = 0; face < solid.getPolygonsList().size(); face++) {
            const mesh = WebGLPolyhedralBoundedSolidRenderer.buildFaceMesh(solid, face);
            const facePositions = mesh.getPositions();
            const faceNormals = mesh.getNormals();
            for (let i = 0; i < mesh.getVertexCount(); i++) {
                const x = facePositions[4 * i];
                const y = facePositions[4 * i + 1];
                const z = facePositions[4 * i + 2];
                const normal = PolyhedralBoundedSolidShading.resolveVertexNormal(
                    vertexNormals,
                    x,
                    y,
                    z,
                    new Vector3Dd(faceNormals[3 * i], faceNormals[3 * i + 1], faceNormals[3 * i + 2]),
                    SolidMesh.SMOOTHING_THRESHOLD_DEGREES,
                );
                positions.push(x, y, z);
                normals.push(normal.x(), normal.y(), normal.z());
            }
        }
        return { positions: Float64Array.from(positions), normals: Float64Array.from(normals) };
    }
}
