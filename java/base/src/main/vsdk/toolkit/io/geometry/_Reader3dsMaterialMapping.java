package vsdk.toolkit.io.geometry;

/**
The triangles of a 3DS mesh that use a material, as a
`_Reader3dsChunk.ID_MATERIAL_MAPPING_TABLE` chunk lists them.
*/
final class _Reader3dsMaterialMapping
{
    final String materialName;
    final int[] triangles;

    private _Reader3dsMaterialMapping(String materialName, int[] triangles)
    {
        this.materialName = materialName;
        this.triangles = triangles;
    }

    static _Reader3dsMaterialMapping read(_Reader3dsChunk chunk)
        throws Exception
    {
        String materialName = chunk.readString();
        int[] triangles = new int[chunk.readWord()];
        int i;

        for ( i = 0; i < triangles.length; i++ ) {
            triangles[i] = chunk.readWord();
        }
        return new _Reader3dsMaterialMapping(materialName, triangles);
    }
}
