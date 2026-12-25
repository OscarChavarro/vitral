package vsdk.toolkit.io.geometry.max3ds;

import java.io.IOException;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;

/**
The triangles of a 3DS mesh that use a material, as a
`_Reader3dsChunk.ID_MATERIAL_MAPPING_TABLE` chunk lists them.
*/
final class _Reader3dsMaterialMapping
{
    /**
    The type of the label of a mapping: the name the class had in the
    vsdk.toolkit.io.geometry package, the one that all the ports give
    */
    private static final String MAPPING_TYPE =
        "vsdk.toolkit.io.geometry._Reader3dsMaterialMapping";

    private final String materialName;
    private final int[] triangles;

    private _Reader3dsMaterialMapping(String materialName, int[] triangles)
    {
        this.materialName = materialName;
        this.triangles = triangles;
    }

    static _Reader3dsMaterialMapping read(_Reader3dsChunk chunk)
        throws IOException
    {
        /// BORROW: result of `_Reader3dsChunk.getData`; valid in this method.
        PersistenceElement dataRef = chunk.getData();
        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(
            MAPPING_TYPE, "materialMapping") ) {
            String materialName = dataRef.readAsciiString();
            int count = dataRef.readUInt16LE();
            int[] triangles = new int[count];
            int i;
            for ( i = 0; i < count; i++ ) {
                triangles[i] = dataRef.readUInt16LE();
            }
            return new _Reader3dsMaterialMapping(materialName, triangles);
        }
    }

    public String getMaterialName()
    {
        return materialName;
    }

    public int[] getTriangles()
    {
        return triangles;
    }
}
