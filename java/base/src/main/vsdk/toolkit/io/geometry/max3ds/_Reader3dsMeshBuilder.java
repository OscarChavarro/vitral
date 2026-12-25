package vsdk.toolkit.io.geometry.max3ds;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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

    static TriangleMesh read(_Reader3dsChunk meshChunk,
        _Reader3dsMaterialLibrary materials) throws IOException
    {
        _Reader3dsMeshBuilder builder = new _Reader3dsMeshBuilder();
        PersistenceElement data = meshChunk.getData();

        try ( PersistenceLabel label = data.startLabel(TriangleMesh.class,
            "triangleMesh") ) {
            while ( meshChunk.hasSubChunk() ) {
                try ( PersistenceLabel l = data.startLabel(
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
                        data.skip(rest);
                    }
                }
            }
        }
        return builder.build(materials);
    }

    /** A count, and that many vertices of three coordinates. */
    private static double[] readVertices(_Reader3dsChunk chunk)
        throws IOException
    {
        PersistenceElement data = chunk.getData();
        try ( PersistenceLabel label = data.startLabel(Vector3Dd[].class,
            "vertices") ) {
            int count = data.readUInt16LE();
            double[] positions = new double[3 * count];
            int i;
            for ( i = 0; i < count; i++ ) {
                try ( PersistenceLabel l = data.startLabel(Vector3Dd.class,
                    "vertex") ) {
                    positions[3 * i] = data.readFloat32LE();
                    positions[3 * i + 1] = data.readFloat32LE();
                    positions[3 * i + 2] = data.readFloat32LE();
                }
            }
            return positions;
        }
    }

    /** A count, and that many texture coordinates (u, v). */
    private static double[] readTexCoords(_Reader3dsChunk chunk)
        throws IOException
    {
        PersistenceElement data = chunk.getData();
        try ( PersistenceLabel label = data.startLabel(Vector2Dd[].class,
            "texCoords") ) {
            int count = data.readUInt16LE();
            double[] uvs = new double[2 * count];
            int i;
            for ( i = 0; i < count; i++ ) {
                try ( PersistenceLabel l = data.startLabel(Vector2Dd.class,
                    "texCoord") ) {
                    uvs[2 * i] = data.readFloat32LE();
                    uvs[2 * i + 1] = data.readFloat32LE();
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
        PersistenceElement data = chunk.getData();
        try ( PersistenceLabel label = data.startLabel(int[][].class,
            "faces") ) {
            int count = data.readUInt16LE();
            int i;
            triangles = new int[3 * count];
            for ( i = 0; i < count; i++ ) {
                try ( PersistenceLabel l = data.startLabel(int[].class,
                    "face") ) {
                    triangles[3 * i] = data.readUInt16LE();
                    triangles[3 * i + 1] = data.readUInt16LE();
                    triangles[3 * i + 2] = data.readUInt16LE();
                    int flags = data.readUInt16LE();
                }
            }
            while ( chunk.hasSubChunk() ) {
                try ( PersistenceLabel l = data.startLabel(
                    _Reader3dsChunk.TYPE, "chunk") ) {
                    _Reader3dsChunk subChunk = chunk.nextSubChunk();
                    if ( subChunk.getId() ==
                         _Reader3dsChunk.ID_MATERIAL_MAPPING_TABLE ) {
                        mappings.add(_Reader3dsMaterialMapping.read(subChunk));
                    }
                    long rest = subChunk.remaining();
                    if ( rest > 0 ) {
                        data.skip(rest);
                    }
                }
            }
        }
    }

    private TriangleMesh build(_Reader3dsMaterialLibrary materials)
        throws IOException
    {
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
            setTrianglesByMaterial(mesh, materials);
        }
        mesh.calculateNormals();
        return mesh;
    }

    private int mappedTriangles()
    {
        int count = 0;
        for ( _Reader3dsMaterialMapping mapping : mappings ) {
            count += mapping.getTriangles().length;
        }
        return count;
    }

    private static void setTriangles(TriangleMesh mesh, int[] indexes)
    {
        mesh.initTriangleArrays(indexes.length / 3);
        System.arraycopy(indexes, 0, mesh.getTriangleIndexes(), 0,
            indexes.length);
    }

    /**
    Orders the triangles by material, as the mappings list them, with a
    material and texture range for each mapping. Triangles that no mapping
    lists are left out.
    */
    private void setTrianglesByMaterial(TriangleMesh mesh,
        _Reader3dsMaterialLibrary materials) throws IOException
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
            meshMaterials[i] = materials.material(mapping.getMaterialName());
            textures[i] = materials.texture(mapping.getMaterialName());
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
        setTriangles(mesh, ordered);
        mesh.setMaterials(meshMaterials);
        mesh.setTextures(textures);
        mesh.setMaterialRanges(materialRanges);
        mesh.setTextureRanges(textureRanges);
    }
}
