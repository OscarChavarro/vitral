import { _Reader3dsChunk } from "./_Reader3dsChunk.js";

/**
Port of `vsdk.toolkit.io.geometry._Reader3dsMaterialMapping`: the triangles
of a 3DS mesh that use a material, as a
`_Reader3dsChunk.ID_MATERIAL_MAPPING_TABLE` chunk lists them.
*/
export class _Reader3dsMaterialMapping {
    private static readonly TYPE = "vsdk.toolkit.io.geometry._Reader3dsMaterialMapping";

    private constructor(
        private readonly materialName: string,
        private readonly triangles: Int32Array,
    ) {}

    public static read(chunk: _Reader3dsChunk): _Reader3dsMaterialMapping {
        /// BORROW: result of `_Reader3dsChunk.getData`; valid in this function
        const dataRef = chunk.getData();
        return _Reader3dsChunk.labeled(dataRef, _Reader3dsMaterialMapping.TYPE, "materialMapping", () => {
            const materialName = dataRef.readAsciiString();
            const count = dataRef.readUInt16LE();
            const triangles = new Int32Array(count);
            for (let i = 0; i < count; i++) {
                triangles[i] = dataRef.readUInt16LE();
            }
            return new _Reader3dsMaterialMapping(materialName, triangles);
        });
    }

    public getMaterialName(): string {
        return this.materialName;
    }

    public getTriangles(): Int32Array {
        return this.triangles;
    }
}
