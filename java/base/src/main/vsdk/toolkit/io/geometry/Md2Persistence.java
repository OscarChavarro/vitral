package vsdk.toolkit.io.geometry;

import java.io.File;
import java.io.IOException;
import java.nio.BufferUnderflowException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.Image;
import vsdk.toolkit.media.RGBImageUncompressed;
import vsdk.toolkit.processing.ImageProcessing;

/**
Reader of the animated models of Quake II (.md2).

<p>The file starts with a header of 17 little endian 32-bit integers: the
identifier "IDP2", the version 8, the size of the skin, the counts of its
parts and their offsets. At those offsets are the names of the skins (64
bytes each), the texture coordinates (16-bit pixel positions), the triangles
(three vertex indices and three texture coordinate indices, 16 bits each),
the frames of the animation and the OpenGL commands, which draw the model
with triangle strips and fans. A frame has a scale and a translation, a name
of 16 bytes, and for each vertex its three coordinates and the index of its
normal in `Md2Mesh.anorms`, one byte each.</p>
*/
public class Md2Persistence extends FilePersistenceElement
{
    /** "IDP2" as a little endian integer. */
    private static final int MD2_IDENT = 844121161;
    private static final int MD2_VERSION = 8;
    private static final int SKIN_NAME_SIZE = 64;
    private static final int FRAME_NAME_SIZE = 16;

    public Md2Persistence()
    {
    }

    /**
    Reads the model of the file into the mesh, with the image of the texture
    file as its only skin.
    @param inTexture the image file of the skin; with no name, the skin is
    null, and an image that cannot be read becomes a test pattern
    @return false when the file is not an MD2 file of version 8
    @throws IOException when the file cannot be read or ends before its data
    */
    public final boolean read(String inFileName, String inTexture,
        Md2Mesh outMd2Mesh) throws IOException
    {
        ByteBuffer data = ByteBuffer.wrap(
            Files.readAllBytes(new File(inFileName).toPath()))
            .order(ByteOrder.LITTLE_ENDIAN);

        try {
            if ( !readHeader(data, outMd2Mesh) ) {
                return false;
            }
            readSkinNames(data, outMd2Mesh);
            readTexCoords(data, outMd2Mesh);
            readTriangles(data, outMd2Mesh);
            readFrames(data, outMd2Mesh);
            readGlCommands(data, outMd2Mesh);
        }
        catch ( BufferUnderflowException | IllegalArgumentException e ) {
            throw new IOException("MD2 file \"" + inFileName +
                "\" ends before its data", e);
        }
        outMd2Mesh.skins = new Image[Math.max(outMd2Mesh.numSkins, 1)];
        outMd2Mesh.skins[0] = loadImagefile(inTexture);
        return true;
    }

    /**
    Reads the model as `read(String, String, Md2Mesh)` does, and corrects
    the gamma of its skin.
    */
    public final boolean read(String inFileName, String inTexture,
        Md2Mesh outMd2Mesh, double gammaCorrection) throws IOException
    {
        if ( !read(inFileName, inTexture, outMd2Mesh) ) {
            return false;
        }
        if ( outMd2Mesh.skins[0] instanceof RGBImageUncompressed ) {
            ImageProcessing.gammaCorrection(
                (RGBImageUncompressed)outMd2Mesh.skins[0], gammaCorrection);
        }
        return true;
    }

    /** False when the data are not an MD2 file of version 8. */
    private static boolean readHeader(ByteBuffer data, Md2Mesh mesh)
    {
        mesh.ident = data.getInt();
        mesh.version = data.getInt();
        if ( mesh.ident != MD2_IDENT || mesh.version != MD2_VERSION ) {
            return false;
        }
        mesh.skinWidth = data.getInt();
        mesh.skinHeight = data.getInt();
        mesh.frameSize = data.getInt();
        mesh.numSkins = data.getInt();
        mesh.numVertices = data.getInt();
        mesh.numTexCoords = data.getInt();
        mesh.numTriangles = data.getInt();
        mesh.numGlCommands = data.getInt();
        mesh.numFrames = data.getInt();
        mesh.offsetSkins = data.getInt();
        mesh.offsetTexCoords = data.getInt();
        mesh.offsetTriangles = data.getInt();
        mesh.offsetFrames = data.getInt();
        mesh.offsetGlCommands = data.getInt();
        mesh.offsetEnd = data.getInt();
        return true;
    }

    /** A name padded with zeros, without the padding. */
    private static String readName(ByteBuffer data, int size)
    {
        byte[] name = new byte[size];

        data.get(name);
        return new String(name, StandardCharsets.US_ASCII).trim();
    }

    private static void readSkinNames(ByteBuffer data, Md2Mesh mesh)
    {
        data.position(mesh.offsetSkins);
        for ( int i = 0; i < mesh.numSkins; i++ ) {
            mesh.skinNames.add(readName(data, SKIN_NAME_SIZE));
        }
    }

    /** Pixel positions in the skin, as fractions of its size. */
    private static void readTexCoords(ByteBuffer data, Md2Mesh mesh)
    {
        mesh.texCoords = new float[2 * mesh.numTexCoords];
        data.position(mesh.offsetTexCoords);
        for ( int i = 0; i < mesh.numTexCoords; i++ ) {
            mesh.texCoords[2 * i] = data.getShort() / (float)mesh.skinWidth;
            mesh.texCoords[2 * i + 1] =
                data.getShort() / (float)mesh.skinHeight;
        }
    }

    /**
    Triangle i has its vertex indices in `triangles[2 * i]` and its texture
    coordinate indices in `triangles[2 * i + 1]`.
    */
    private static void readTriangles(ByteBuffer data, Md2Mesh mesh)
    {
        mesh.triangles = new int[2 * mesh.numTriangles][3];
        data.position(mesh.offsetTriangles);
        for ( int[] indices : mesh.triangles ) {
            for ( int j = 0; j < 3; j++ ) {
                indices[j] = Short.toUnsignedInt(data.getShort());
            }
        }
    }

    private static void readFrames(ByteBuffer data, Md2Mesh mesh)
    {
        float[] scale = new float[3];
        float[] translate = new float[3];
        int k;

        data.position(mesh.offsetFrames);
        for ( int i = 0; i < mesh.numFrames; i++ ) {
            float[] vertices = new float[3 * mesh.numVertices];
            short[] normalIndices = new short[mesh.numVertices];

            for ( k = 0; k < 3; k++ ) {
                scale[k] = data.getFloat();
            }
            for ( k = 0; k < 3; k++ ) {
                translate[k] = data.getFloat();
            }
            mesh.frameNames.add(readName(data, FRAME_NAME_SIZE));
            for ( int j = 0; j < mesh.numVertices; j++ ) {
                for ( k = 0; k < 3; k++ ) {
                    vertices[3 * j + k] =
                        Byte.toUnsignedInt(data.get()) * scale[k] +
                        translate[k];
                }
                normalIndices[j] = (short)Byte.toUnsignedInt(data.get());
            }
            mesh.frameVertices.add(vertices);
            mesh.frameNormalIndices.add(normalIndices);
        }
    }

    /**
    Each command is a count of vertices, positive for a triangle strip and
    negative for a fan, followed by the texture coordinates and the index of
    each vertex. A count of zero ends the list.
    */
    private static void readGlCommands(ByteBuffer data, Md2Mesh mesh)
    {
        data.position(mesh.offsetGlCommands);
        for ( int count = data.getInt(); count != 0; count = data.getInt() ) {
            boolean strip = count > 0;
            int numVertices = Math.abs(count);
            float[] texCoords = new float[2 * numVertices];
            int[] vertIndices = new int[numVertices];

            for ( int i = 0; i < numVertices; i++ ) {
                texCoords[2 * i] = data.getFloat();
                texCoords[2 * i + 1] = data.getFloat();
                vertIndices[i] = data.getInt();
            }
            (strip ? mesh.glCmdTexCoordsStrip : mesh.glCmdTexCoordsFan)
                .add(texCoords);
            (strip ? mesh.glCmdVertIndexStrip : mesh.glCmdVertIndexFan)
                .add(vertIndices);
        }
    }

    /** The image of the file, a test pattern when it cannot be read. */
    private static Image loadImagefile(String imageFilename)
    {
        if ( imageFilename == null || imageFilename.isEmpty() ) {
            return null;
        }
        try {
            return ImagePersistence.importRGB(new File(imageFilename));
        }
        catch ( Exception e ) {
            Logger.reportMessage(null, VSDK.WARNING,
                "Md2Persistence.loadImagefile", "Cannot read the image \"" +
                imageFilename + "\", using a test pattern: " + e);
            RGBImageUncompressed pattern = new RGBImageUncompressed();
            pattern.init(64, 64);
            pattern.createTestPattern();
            return pattern;
        }
    }
}
