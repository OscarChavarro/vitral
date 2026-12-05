package vsdk.toolkit.io.geometry;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.Image;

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
        _Reader3dsMaterialLibrary materials) throws Exception
    {
        _Reader3dsMeshBuilder builder = new _Reader3dsMeshBuilder();

        while ( meshChunk.hasSubChunk() ) {
            _Reader3dsChunk chunk = meshChunk.nextSubChunk();
            switch ( chunk.id ) {
              case _Reader3dsChunk.ID_VERTEX_LIST:
                builder.positions = readFloats(chunk, 3);
                break;
              case _Reader3dsChunk.ID_MAP_LIST:
                builder.uvs = readFloats(chunk, 2);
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
    private static double[] readFloats(_Reader3dsChunk chunk, int size)
        throws Exception
    {
        double[] values = new double[size * chunk.readWord()];
        int i;

        for ( i = 0; i < values.length; i++ ) {
            values[i] = chunk.readFloat();
        }
        return values;
    }

    /**
    A count, that many faces (three vertex indices and a word of flags,
    which is ignored) and the sub-chunks that give the material of the faces.
    */
    private void readTriangleList(_Reader3dsChunk chunk) throws Exception
    {
        int i;

        triangles = new int[3 * chunk.readWord()];
        for ( i = 0; i < triangles.length; i += 3 ) {
            triangles[i] = chunk.readWord();
            triangles[i + 1] = chunk.readWord();
            triangles[i + 2] = chunk.readWord();
            chunk.readWord();
        }
        while ( chunk.hasSubChunk() ) {
            _Reader3dsChunk subChunk = chunk.nextSubChunk();
            if ( subChunk.id == _Reader3dsChunk.ID_MATERIAL_MAPPING_TABLE ) {
                mappings.add(_Reader3dsMaterialMapping.read(subChunk));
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
            count += mapping.triangles.length;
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
            meshMaterials[i] = materials.material(mapping.materialName);
            textures[i] = materials.texture(mapping.materialName);
            for ( int triangle : mapping.triangles ) {
                if ( triangle >= numTriangles ) {
                    throw new IOException("3DS material \"" +
                        mapping.materialName + "\" uses triangle " +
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
