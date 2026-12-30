package vsdk.toolkit.io.geometry.max3ds;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.media.image.Image;

/**
Builds the triangle mesh of a `_Reader3dsChunk.ID_TRIANGLE_MESH` chunk: its
vertices, texture coordinates, triangles and the materials of its triangles.
*/
final class _Reader3dsMeshBuilder
{
    private double[] positions = new double[0];
    private double[] uvs = new double[0];
    private int[] triangles = new int[0];
    private final ArrayList<_Reader3dsMaterialMapping> mappings =
        new ArrayList<_Reader3dsMaterialMapping>();

    private _Reader3dsMeshBuilder()
    {
    }

    /// BORROW: `materialsRef`: valid during the call.
    static TriangleMesh read(_Reader3dsChunk meshChunk,
        _Reader3dsMaterialLibrary materialsRef) throws IOException
    {
        _Reader3dsMeshBuilder builder = new _Reader3dsMeshBuilder();
        /// BORROW: result of `_Reader3dsChunk.getData`; valid in this method.
        PersistenceElement dataRef = meshChunk.getData();

        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(TriangleMesh.class,
            "triangleMesh") ) {
            while ( meshChunk.hasSubChunk() ) {
                /// BORROW: `lRef`: label of the persistence element; valid until `endLabel`, which
                /// releases it.
                try ( PersistenceLabel lRef = dataRef.startLabel(
                    _Reader3dsChunk.TYPE, "chunk") ) {
                    _Reader3dsChunk chunk = meshChunk.nextSubChunk();
                    switch ( chunk.getId() ) {
                      case _Reader3dsChunk.ID_VERTEX_LIST:
                        builder.positions = readVertices(chunk);
                        break;
                      case _Reader3dsChunk.ID_MAP_LIST:
                        builder.uvs = readTexCoords(chunk);
                        break;
                      case _Reader3dsChunk.ID_TRIANGLE_LIST:
                        builder.readTriangleList(chunk);
                        break;
                      default:
                        break;
                    }
                    long rest = chunk.remaining();
                    if ( rest > 0 ) {
                        dataRef.skip(rest);
                    }
                }
            }
        }
        return builder.build(materialsRef);
    }

    /** A count, and that many vertices of three coordinates. */
    private static double[] readVertices(_Reader3dsChunk chunk)
        throws IOException
    {
        /// BORROW: result of `_Reader3dsChunk.getData`; valid in this method.
        PersistenceElement dataRef = chunk.getData();
        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(Vector3Dd[].class,
            "vertices") ) {
            int count = dataRef.readUInt16LE();
            double[] positions = new double[3 * count];
            int i;
            for ( i = 0; i < count; i++ ) {
                /// BORROW: `lRef`: label of the persistence element; valid until `endLabel`, which
                /// releases it.
                try ( PersistenceLabel lRef = dataRef.startLabel(Vector3Dd.class,
                    "vertex") ) {
                    positions[3 * i] = dataRef.readFloat32LE();
                    positions[3 * i + 1] = dataRef.readFloat32LE();
                    positions[3 * i + 2] = dataRef.readFloat32LE();
                }
            }
            return positions;
        }
    }

    /** A count, and that many texture coordinates (u, v). */
    private static double[] readTexCoords(_Reader3dsChunk chunk)
        throws IOException
    {
        /// BORROW: result of `_Reader3dsChunk.getData`; valid in this method.
        PersistenceElement dataRef = chunk.getData();
        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(Vector2Dd[].class,
            "texCoords") ) {
            int count = dataRef.readUInt16LE();
            double[] uvs = new double[2 * count];
            int i;
            for ( i = 0; i < count; i++ ) {
                /// BORROW: `lRef`: label of the persistence element; valid until `endLabel`, which
                /// releases it.
                try ( PersistenceLabel lRef = dataRef.startLabel(Vector2Dd.class,
                    "texCoord") ) {
                    uvs[2 * i] = dataRef.readFloat32LE();
                    uvs[2 * i + 1] = dataRef.readFloat32LE();
                }
            }
            return uvs;
        }
    }

    /**
    A count, that many faces (three vertex indices and a word of flags,
    which is ignored) and the sub-chunks that give the material of the faces.
    */
    private void readTriangleList(_Reader3dsChunk chunk) throws IOException
    {
        /// BORROW: result of `_Reader3dsChunk.getData`; valid in this method.
        PersistenceElement dataRef = chunk.getData();
        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(int[][].class,
            "faces") ) {
            int count = dataRef.readUInt16LE();
            int i;
            triangles = new int[3 * count];
            for ( i = 0; i < count; i++ ) {
                /// BORROW: `lRef`: label of the persistence element; valid until `endLabel`, which
                /// releases it.
                try ( PersistenceLabel lRef = dataRef.startLabel(int[].class,
                    "face") ) {
                    triangles[3 * i] = dataRef.readUInt16LE();
                    triangles[3 * i + 1] = dataRef.readUInt16LE();
                    triangles[3 * i + 2] = dataRef.readUInt16LE();
                    int flags = dataRef.readUInt16LE();
                }
            }
            while ( chunk.hasSubChunk() ) {
                /// BORROW: `lRef`: label of the persistence element; valid until `endLabel`, which
                /// releases it.
                try ( PersistenceLabel lRef = dataRef.startLabel(
                    _Reader3dsChunk.TYPE, "chunk") ) {
                    _Reader3dsChunk subChunk = chunk.nextSubChunk();
                    if ( subChunk.getId() ==
                         _Reader3dsChunk.ID_MATERIAL_MAPPING_TABLE ) {
                        mappings.add(_Reader3dsMaterialMapping.read(subChunk));
                    }
                    long rest = subChunk.remaining();
                    if ( rest > 0 ) {
                        dataRef.skip(rest);
                    }
                }
            }
        }
    }

    /// BORROW: `materialsRef`: valid during the call.
    private TriangleMesh build(_Reader3dsMaterialLibrary materialsRef)
        throws IOException
    {
        /// OWN: returned to the caller.
        TriangleMesh mesh = new TriangleMesh();
        int numVertices = positions.length / 3;

        mesh.initVertexPositionsArray(numVertices);
        mesh.initVertexNormalsArray();
        mesh.initVertexUvsArray();
        System.arraycopy(positions, 0, mesh.getVertexPositions(), 0,
            positions.length);
        System.arraycopy(uvs, 0, mesh.getVertexUvs(), 0,
            Math.min(uvs.length, 2 * numVertices));
        if ( mappedTriangles() == 0 ) {
            setTriangles(mesh, triangles);
        }
        else {
            setTrianglesByMaterial(mesh, materialsRef);
        }
        mesh.calculateNormals();
        return mesh;
    }

    private int mappedTriangles()
    {
        int count = 0;
        /// BORROW: element of `mappings`; valid in this loop.
        for ( _Reader3dsMaterialMapping mappingRef : mappings ) {
            count += mappingRef.getTriangles().length;
        }
        return count;
    }

    /// BORROW: `meshRef`: valid during the call.
    private static void setTriangles(TriangleMesh meshRef, int[] indexes)
    {
        meshRef.initTriangleArrays(indexes.length / 3);
        System.arraycopy(indexes, 0, meshRef.getTriangleIndexes(), 0,
            indexes.length);
    }

    /**
    Orders the triangles by material, as the mappings list them, with a
    material and texture range for each mapping. Triangles that no mapping
    lists are left out.
    */
    /// BORROW: `meshRef`, `materialsRef`: valid during the call.
    private void setTrianglesByMaterial(TriangleMesh meshRef,
        _Reader3dsMaterialLibrary materialsRef) throws IOException
    {
        int numMappings = mappings.size();
        int[] ordered = new int[3 * mappedTriangles()];
        SimpleMaterial[] meshMaterials = new SimpleMaterial[numMappings];
        Image[] textures = new Image[numMappings];
        int[][] materialRanges = new int[numMappings][2];
        int[][] textureRanges = new int[numMappings][2];
        int numTriangles = triangles.length / 3;
        int end = 0;
        int i;

        for ( i = 0; i < numMappings; i++ ) {
            _Reader3dsMaterialMapping mapping = mappings.get(i);
            meshMaterials[i] = materialsRef.material(mapping.getMaterialName());
            textures[i] = materialsRef.texture(mapping.getMaterialName());
            for ( int triangle : mapping.getTriangles() ) {
                if ( triangle >= numTriangles ) {
                    throw new IOException("3DS material \"" +
                        mapping.getMaterialName() + "\" uses triangle " +
                        triangle + " of a mesh with " + numTriangles);
                }
                System.arraycopy(triangles, 3 * triangle, ordered, 3 * end, 3);
                end++;
            }
            materialRanges[i][0] = end;
            materialRanges[i][1] = i;
            textureRanges[i][0] = end;
            textureRanges[i][1] = textures[i] == null ? 0 : i + 1;
        }
        setTriangles(meshRef, ordered);
        meshRef.setMaterials(meshMaterials);
        meshRef.setTextures(textures);
        meshRef.setMaterialRanges(materialRanges);
        meshRef.setTextureRanges(textureRanges);
    }
}
