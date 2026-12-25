import { IOException } from "../../../../../java/io/IOException.js";
import { TriangleMesh } from "../../../environment/geometry/surface/TriangleMesh.js";
import type { SimpleMaterial } from "../../../environment/material/SimpleMaterial.js";
import type { Image } from "../../../media/image/Image.js";
import { _Reader3dsChunk } from "./_Reader3dsChunk.js";
import type { _Reader3dsMaterialLibrary } from "./_Reader3dsMaterialLibrary.js";
import { _Reader3dsMaterialMapping } from "./_Reader3dsMaterialMapping.js";

/**
Port of `vsdk.toolkit.io.geometry._Reader3dsMeshBuilder`: builds the
triangle mesh of a `_Reader3dsChunk.ID_TRIANGLE_MESH` chunk: its vertices,
texture coordinates, triangles and the materials of its triangles.
*/
export class _Reader3dsMeshBuilder {
    private static readonly TRIANGLE_MESH = "vsdk.toolkit.environment.geometry.surface.TriangleMesh";
    private static readonly VECTOR_3D = "vsdk.toolkit.common.linealAlgebra.Vector3Dd";
    private static readonly VECTOR_2D = "vsdk.toolkit.common.linealAlgebra.Vector2Dd";

    private positions: Float64Array = new Float64Array(0);
    private uvs: Float64Array = new Float64Array(0);
    private triangles: Int32Array = new Int32Array(0);
    private readonly mappings: _Reader3dsMaterialMapping[] = [];

    private constructor() {}

    public static read(meshChunk: _Reader3dsChunk, materials: _Reader3dsMaterialLibrary): TriangleMesh {
        const builder = new _Reader3dsMeshBuilder();

        _Reader3dsChunk.labeled(meshChunk.getData(), _Reader3dsMeshBuilder.TRIANGLE_MESH, "triangleMesh", () =>
            meshChunk.readSubChunks((chunk) => {
                switch (chunk.getId()) {
                    case _Reader3dsChunk.ID_VERTEX_LIST:
                        builder.positions = _Reader3dsMeshBuilder.readVertices(chunk);
                        break;
                    case _Reader3dsChunk.ID_MAP_LIST:
                        builder.uvs = _Reader3dsMeshBuilder.readTexCoords(chunk);
                        break;
                    case _Reader3dsChunk.ID_TRIANGLE_LIST:
                        builder.readTriangleList(chunk);
                        break;
                    default:
                        break;
                }
            }),
        );
        return builder.build(materials);
    }

    /** A count, and that many vertices of three coordinates. */
    private static readVertices(chunk: _Reader3dsChunk): Float64Array {
        const data = chunk.getData();
        return _Reader3dsChunk.labeled(data, _Reader3dsMeshBuilder.VECTOR_3D + "[]", "vertices", () => {
            const count = data.readUInt16LE();
            const positions = new Float64Array(3 * count);
            for (let i = 0; i < count; i++) {
                _Reader3dsChunk.labeled(data, _Reader3dsMeshBuilder.VECTOR_3D, "vertex", () => {
                    positions[3 * i] = data.readFloat32LE();
                    positions[3 * i + 1] = data.readFloat32LE();
                    positions[3 * i + 2] = data.readFloat32LE();
                });
            }
            return positions;
        });
    }

    /** A count, and that many texture coordinates (u, v). */
    private static readTexCoords(chunk: _Reader3dsChunk): Float64Array {
        const data = chunk.getData();
        return _Reader3dsChunk.labeled(data, _Reader3dsMeshBuilder.VECTOR_2D + "[]", "texCoords", () => {
            const count = data.readUInt16LE();
            const uvs = new Float64Array(2 * count);
            for (let i = 0; i < count; i++) {
                _Reader3dsChunk.labeled(data, _Reader3dsMeshBuilder.VECTOR_2D, "texCoord", () => {
                    uvs[2 * i] = data.readFloat32LE();
                    uvs[2 * i + 1] = data.readFloat32LE();
                });
            }
            return uvs;
        });
    }

    /**
    A count, that many faces (three vertex indices and a word of flags,
    which is ignored) and the sub-chunks that give the material of the faces.
    */
    private readTriangleList(chunk: _Reader3dsChunk): void {
        const data = chunk.getData();
        _Reader3dsChunk.labeled(data, "int[][]", "faces", () => {
            const count = data.readUInt16LE();
            this.triangles = new Int32Array(3 * count);
            for (let i = 0; i < count; i++) {
                _Reader3dsChunk.labeled(data, "int[]", "face", () => {
                    this.triangles[3 * i] = data.readUInt16LE();
                    this.triangles[3 * i + 1] = data.readUInt16LE();
                    this.triangles[3 * i + 2] = data.readUInt16LE();
                    data.readUInt16LE();
                });
            }
            chunk.readSubChunks((subChunk) => {
                if (subChunk.getId() === _Reader3dsChunk.ID_MATERIAL_MAPPING_TABLE) {
                    this.mappings.push(_Reader3dsMaterialMapping.read(subChunk));
                }
            });
        });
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
            count += mapping.getTriangles().length;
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
            meshMaterials.push(materials.material(mapping.getMaterialName()));
            textures.push(materials.texture(mapping.getMaterialName()));
            for (const triangle of mapping.getTriangles()) {
                if (triangle >= numTriangles) {
                    throw new IOException(
                        '3DS material "' +
                            mapping.getMaterialName() +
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
