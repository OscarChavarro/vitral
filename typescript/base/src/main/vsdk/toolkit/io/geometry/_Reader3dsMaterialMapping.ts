import { _Reader3dsChunk } from "./_Reader3dsChunk.js";

/**
Port of `vsdk.toolkit.io.geometry._Reader3dsMaterialMapping`: the triangles
of a 3DS mesh that use a material, as a
`_Reader3dsChunk.ID_MATERIAL_MAPPING_TABLE` chunk lists them.
*/
export class _Reader3dsMaterialMapping {
    private static readonly TYPE = "vsdk.toolkit.io.geometry._Reader3dsMaterialMapping";

    private constructor(
        public readonly materialName: string,
        public readonly triangles: Int32Array,
    ) {}

    public static read(chunk: _Reader3dsChunk): _Reader3dsMaterialMapping {
        const data = chunk.data;
        return _Reader3dsChunk.labeled(data, _Reader3dsMaterialMapping.TYPE, "materialMapping", () => {
            const materialName = data.readAsciiString();
            const count = data.readUInt16LE();
            const triangles = new Int32Array(count);
            for (let i = 0; i < count; i++) {
                triangles[i] = data.readUInt16LE();
            }
            return new _Reader3dsMaterialMapping(materialName, triangles);
        });
    }
}
