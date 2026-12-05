import { IOException } from "@vitral/base/java/io/IOException";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import type { SimpleMaterial } from "@vitral/base/vsdk/toolkit/environment/material/SimpleMaterial";
import type { Image } from "@vitral/base/vsdk/toolkit/media/Image";
import { _Reader3dsChunk } from "./_Reader3dsChunk.js";
import type { _Reader3dsMaterialLibrary } from "./_Reader3dsMaterialLibrary.js";
import { _Reader3dsMaterialMapping } from "./_Reader3dsMaterialMapping.js";

/**
Port of `vsdk.toolkit.io.geometry._Reader3dsMeshBuilder`: builds the
triangle mesh of a `_Reader3dsChunk.ID_TRIANGLE_MESH` chunk: its vertices,
texture coordinates, triangles and the materials of its triangles.
*/
export class _Reader3dsMeshBuilder {
    private positions: Float64Array = new Float64Array(0);
    private uvs: Float64Array = new Float64Array(0);
    private triangles: Int32Array = new Int32Array(0);
    private readonly mappings: _Reader3dsMaterialMapping[] = [];

    private constructor() {}

    public static read(meshChunk: _Reader3dsChunk, materials: _Reader3dsMaterialLibrary): TriangleMesh {
        const builder = new _Reader3dsMeshBuilder();

        while (meshChunk.hasSubChunk()) {
            const chunk = meshChunk.nextSubChunk();
            switch (chunk.id) {
                case _Reader3dsChunk.ID_VERTEX_LIST:
                    builder.positions = _Reader3dsMeshBuilder.readFloats(chunk, 3);
                    break;
                case _Reader3dsChunk.ID_MAP_LIST:
                    builder.uvs = _Reader3dsMeshBuilder.readFloats(chunk, 2);
                    break;
                case _Reader3dsChunk.ID_TRIANGLE_LIST:
                    builder.readTriangleList(chunk);
                    break;
                default:
                    break;
            }
        }
        return builder.build(materials);
    }

    /** A count, and that many tuples of the given size. */
    private static readFloats(chunk: _Reader3dsChunk, size: number): Float64Array {
        const values = new Float64Array(size * chunk.readWord());

        for (let i = 0; i < values.length; i++) {
            values[i] = chunk.readFloat();
        }
        return values;
    }

    /**
    A count, that many faces (three vertex indices and a word of flags,
    which is ignored) and the sub-chunks that give the material of the faces.
    */
    private readTriangleList(chunk: _Reader3dsChunk): void {
        this.triangles = new Int32Array(3 * chunk.readWord());
        for (let i = 0; i < this.triangles.length; i += 3) {
            this.triangles[i] = chunk.readWord();
            this.triangles[i + 1] = chunk.readWord();
            this.triangles[i + 2] = chunk.readWord();
            chunk.readWord();
        }
        while (chunk.hasSubChunk()) {
            const subChunk = chunk.nextSubChunk();
            if (subChunk.id === _Reader3dsChunk.ID_MATERIAL_MAPPING_TABLE) {
                this.mappings.push(_Reader3dsMaterialMapping.read(subChunk));
            }
        }
    }

    private build(materials: _Reader3dsMaterialLibrary): TriangleMesh {
        const mesh = new TriangleMesh();
        const numVertices = Math.trunc(this.positions.length / 3);

        mesh.initVertexPositionsArray(numVertices);
        mesh.initVertexNormalsArray();
        mesh.initVertexUvsArray();
        mesh.getVertexPositions()!.set(this.positions);
        mesh.getVertexUvs()!.set(this.uvs.subarray(0, Math.min(this.uvs.length, 2 * numVertices)));

        if (this.mappedTriangles() === 0) {
            _Reader3dsMeshBuilder.setTriangles(mesh, this.triangles);
        } else {
            this.setTrianglesByMaterial(mesh, materials);
        }
        mesh.calculateNormals();
        return mesh;
    }

    private mappedTriangles(): number {
        let count = 0;

        for (const mapping of this.mappings) {
            count += mapping.triangles.length;
        }
        return count;
    }

    private static setTriangles(mesh: TriangleMesh, indexes: Int32Array): void {
        mesh.initTriangleArrays(Math.trunc(indexes.length / 3));
        mesh.getTriangleIndexes()!.set(indexes);
    }

    /**
    Orders the triangles by material, as the mappings list them, with a
    material and texture range for each mapping. Triangles that no mapping
    lists are left out.
    */
    private setTrianglesByMaterial(mesh: TriangleMesh, materials: _Reader3dsMaterialLibrary): void {
        const numMappings = this.mappings.length;
        const ordered = new Int32Array(3 * this.mappedTriangles());
        const meshMaterials: SimpleMaterial[] = [];
        const textures: (Image | null)[] = [];
        const materialRanges: number[][] = [];
        const textureRanges: number[][] = [];
        const numTriangles = Math.trunc(this.triangles.length / 3);
        let end = 0;

        for (let i = 0; i < numMappings; i++) {
            const mapping = this.mappings[i]!;
            meshMaterials.push(materials.material(mapping.materialName));
            textures.push(materials.texture(mapping.materialName));
            for (const triangle of mapping.triangles) {
                if (triangle >= numTriangles) {
                    throw new IOException(
                        '3DS material "' +
                            mapping.materialName +
                            '" uses triangle ' +
                            triangle +
                            " of a mesh with " +
                            numTriangles,
                    );
                }
                ordered.set(this.triangles.subarray(3 * triangle, 3 * triangle + 3), 3 * end);
                end++;
            }
            materialRanges.push([end, i]);
            textureRanges.push([end, textures[i] === null ? 0 : i + 1]);
        }
        _Reader3dsMeshBuilder.setTriangles(mesh, ordered);
        mesh.setMaterials(meshMaterials);
        mesh.setTextures(textures as Image[]);
        mesh.setMaterialRanges(materialRanges);
        mesh.setTextureRanges(textureRanges);
    }
}
