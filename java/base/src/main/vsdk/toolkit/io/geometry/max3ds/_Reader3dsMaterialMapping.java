package vsdk.toolkit.io.geometry;

import java.io.IOException;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;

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
        throws IOException
    {
        PersistenceElement data = chunk.data;
        try ( PersistenceLabel label = data.startLabel(
            _Reader3dsMaterialMapping.class, "materialMapping") ) {
            String materialName = data.readAsciiString();
            int count = data.readUInt16LE();
            int[] triangles = new int[count];
            int i;
            for ( i = 0; i < count; i++ ) {
                triangles[i] = data.readUInt16LE();
            }
            return new _Reader3dsMaterialMapping(materialName, triangles);
        }
    }
}
