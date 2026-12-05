import type { _Reader3dsChunk } from "./_Reader3dsChunk.js";

/**
Port of `vsdk.toolkit.io.geometry._Reader3dsMaterialMapping`: the triangles
of a 3DS mesh that use a material, as a
`_Reader3dsChunk.ID_MATERIAL_MAPPING_TABLE` chunk lists them.
*/
export class _Reader3dsMaterialMapping {
    private constructor(
        public readonly materialName: string,
        public readonly triangles: Int32Array,
    ) {}

    public static read(chunk: _Reader3dsChunk): _Reader3dsMaterialMapping {
        const materialName = chunk.readString();
        const triangles = new Int32Array(chunk.readWord());

        for (let i = 0; i < triangles.length; i++) {
            triangles[i] = chunk.readWord();
        }
        return new _Reader3dsMaterialMapping(materialName, triangles);
    }
}
