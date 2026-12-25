package vsdk.toolkit.io.geometry;

import java.io.IOException;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.media.image.Image;

/**
Reader of a part of a car in a Need for Speed geometry file: its name, its
textures and its mesh. Most chunks are not understood, so the reader looks
for the keys of the ones it knows and skips the words between them.
*/
final class _ReaderBinNeedForSpeedPart
{
    private static final long MAGIC_ZEROES = 0x00000000;
    private static final long MAGIC_PART_START = 0x0012F800;
    private static final long MAGIC_TEXTURES = 0x00134012;
    private static final long MAGIC_MESH_SIZES = 0x00134900;
    private static final long MAGIC_VERTICES = 0x00134B01;
    private static final long MAGIC_BIT_MASKS = 0x00134B02;
    private static final long MAGIC_TRIANGLES = 0x00134B03;
    private static final long MAGIC_UNKNOWN_4 = 0x00134017;
    private static final long MAGIC_UNKNOWN_5 = 0x00134018;
    private static final long MAGIC_UNKNOWN_6 = 0x00134019;

    private static final int NAME_SIZE = 28;
    private static final int WORDS_PER_TEXTURE_MASK = 15;

    /** Name of the part where three textures share the triangles. */
    private static final String HEADLIGHT = "PEUGOT_KIT00_HEADLIGHT_A";
    private static final int HEADLIGHT_TRIANGLES_PER_TEXTURE = 142;

    private final _ReaderBinNeedForSpeedStream input;
    private String name = "";

    private _ReaderBinNeedForSpeedPart(_ReaderBinNeedForSpeedStream input)
    {
        this.input = input;
    }

    /** Light grey, two sided. */
    /// OWN (return): new object; the caller holds it.
    private static SimpleMaterial material()
    {
        return _ImportedBody.defaultMaterial(true)
            .withDiffuse(new ColorRgb(0.9, 0.9, 0.9));
    }

    /** Reads the part that starts after the key of its chunk. */
    /// OWN (return): new object; the caller holds it.
    static SimpleBody read(_ReaderBinNeedForSpeedStream input) throws IOException
    {
        return new _ReaderBinNeedForSpeedPart(input).read();
    }

    /// OWN (return): new object; the caller holds it.
    private SimpleBody read() throws IOException
    {
        if ( !input.skipUntil(MAGIC_PART_START) ||
             !input.skipUntil(MAGIC_PART_START) ||
             !input.skipUntil(MAGIC_ZEROES) ) {
            throw new IOException("Need for Speed part without start");
        }
        name = input.readName(NAME_SIZE);
        Image[] textures = readTextures();

        find(MAGIC_MESH_SIZES, "mesh");
        input.readChunkSize();
        input.skipWords(9);
        int numTriangles = (int)input.readWord();
        input.skipWords(3);
        int numVertices = (int)input.readWord();
        input.skipWords(2);

        /// OWN: handed to the new body.
        TriangleMesh mesh = new TriangleMesh();
        find(MAGIC_VERTICES, "vertices");
        readVertices(mesh, numVertices);
        if ( input.readWord() != MAGIC_BIT_MASKS ) {
            throw error("misses its bit masks after the vertices");
        }
        input.readChunkSize();
        input.skipWords(Math.max(WORDS_PER_TEXTURE_MASK * textures.length, 1));
        find(MAGIC_TRIANGLES, "triangles");
        readTriangles(mesh, numTriangles);
        if ( textures.length > 0 ) {
            setTextures(mesh, textures);
        }
        skipUnknownChunks();

        /// OWN: returned to the caller.
        SimpleBody body = _ImportedBody.create(mesh, material());
        body.setName(name);
        return body;
    }

    private IOException error(String problem)
    {
        return new IOException("Need for Speed part " + name + " " + problem);
    }

    private void find(long key, String what) throws IOException
    {
        if ( !input.skipUntil(key) ) {
            throw error("has no " + what);
        }
    }

    /** Pairs of texture identifier and zero. */
    private Image[] readTextures() throws IOException
    {
        if ( input.readWord() != MAGIC_TEXTURES ) {
            throw error("misses its texture list");
        }
        Image[] textures = new Image[(int)(input.readWord() / 8)];
        int i;

        for ( i = 0; i < textures.length; i++ ) {
            long id = input.readWord();
            if ( input.readWord() != 0 ) {
                throw error("has a bad texture entry");
            }
            textures[i] = ReaderBinNeedForSpeed.texture(id);
        }
        return textures;
    }

    /** Position, normal, flags (ignored) and texture coordinates. */
    /// BORROW: `meshRef`: valid during the call.
    private void readVertices(TriangleMesh meshRef, int numVertices)
        throws IOException
    {
        if ( numVertices <= 0 ) {
            throw error("has no vertices");
        }
        meshRef.initVertexPositionsArray(numVertices);
        meshRef.initVertexNormalsArray();
        meshRef.initVertexUvsArray();
        double[] positions = meshRef.getVertexPositions();
        double[] normals = meshRef.getVertexNormals();
        double[] uvs = meshRef.getVertexUvs();
        int i;
        int axis;

        input.readChunkSize();
        for ( i = 0; i < numVertices; i++ ) {
            for ( axis = 0; axis < 3; axis++ ) {
                positions[3 * i + axis] = input.readFloat();
            }
            for ( axis = 0; axis < 3; axis++ ) {
                normals[3 * i + axis] = input.readFloat();
            }
            input.skipWords(1);
            uvs[2 * i] = input.readFloat();
            uvs[2 * i + 1] = 1 - input.readFloat();
        }
    }

    /** 16-bit vertex indexes, padded to a whole word. */
    /// BORROW: `meshRef`: valid during the call.
    private void readTriangles(TriangleMesh meshRef, int numTriangles)
        throws IOException
    {
        if ( numTriangles <= 0 ) {
            throw error("has no triangles");
        }
        meshRef.initTriangleArrays(numTriangles);
        int[] indexes = meshRef.getTriangleIndexes();
        int i;

        input.readChunkSize();
        for ( i = 0; i < indexes.length; i++ ) {
            indexes[i] = input.readShort();
        }
        if ( indexes.length % 2 != 0 ) {
            input.readShort();
        }
    }

    /// BORROW: `meshRef`: valid during the call.
    private void setTextures(TriangleMesh meshRef, Image[] textures)
    {
        int n = meshRef.getNumTriangles();
        int[][] textureRanges;

        if ( name.contains(HEADLIGHT) ) {
            int last = HEADLIGHT_TRIANGLES_PER_TEXTURE;
            textureRanges = new int[][] {
                {n - 2 * last, 2}, {n - last, 1}, {n, 3}};
        }
        else {
            textureRanges = new int[][] {{n, 1}};
        }
        meshRef.setTextures(textures);
        meshRef.setTextureRanges(textureRanges);
        meshRef.setMaterials(new SimpleMaterial[] {material()});
        meshRef.setMaterialRanges(new int[][] {{n, 0}});
    }

    /** The chunks after the triangles, up to a key that is not theirs. */
    private void skipUnknownChunks() throws IOException
    {
        while ( input.hasMore() ) {
            long key = input.readWord();
            if ( key != MAGIC_UNKNOWN_4 && key != MAGIC_UNKNOWN_5 &&
                 key != MAGIC_UNKNOWN_6 ) {
                return;
            }
            input.skipWords(Math.max(input.readChunkSize() / 4, 1));
        }
    }
}
