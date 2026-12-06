package vsdk.toolkit.io.geometry;

import java.io.EOFException;
import java.io.File;
import java.io.IOException;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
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

<p>The model is read from a `PersistenceElement`, so the same code reads a
local file, a memory buffer or any other source of bytes.</p>
*/
public class Md2Persistence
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
        try ( PersistenceElement source =
            new FilePersistenceElement(new File(inFileName)) ) {
            return read(source, loadImagefile(inTexture), outMd2Mesh);
        }
        catch ( EOFException e ) {
            throw new IOException("MD2 file \"" + inFileName +
                "\" ends before its data", e);
        }
    }

    /**
    Reads the model of the source, from its start, into the mesh.
    @param skin the only skin of the mesh, or null
    @return false when the data are not an MD2 file of version 8
    @throws java.io.EOFException when the data end before the model
    */
    public final boolean read(PersistenceElement source, Image skin,
        Md2Mesh outMd2Mesh) throws IOException
    {
        source.seek(0);
        if ( !readHeader(source, outMd2Mesh) ) {
            return false;
        }
        readSkinNames(source, outMd2Mesh);
        readTexCoords(source, outMd2Mesh);
        readTriangles(source, outMd2Mesh);
        readFrames(source, outMd2Mesh);
        readGlCommands(source, outMd2Mesh);
        outMd2Mesh.skins = new Image[Math.max(outMd2Mesh.numSkins, 1)];
        outMd2Mesh.skins[0] = skin;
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
    private static boolean readHeader(PersistenceElement data, Md2Mesh mesh)
        throws IOException
    {
        mesh.ident = data.readInt32LE();
        mesh.version = data.readInt32LE();
        if ( mesh.ident != MD2_IDENT || mesh.version != MD2_VERSION ) {
            return false;
        }
        mesh.skinWidth = data.readInt32LE();
        mesh.skinHeight = data.readInt32LE();
        mesh.frameSize = data.readInt32LE();
        mesh.numSkins = data.readInt32LE();
        mesh.numVertices = data.readInt32LE();
        mesh.numTexCoords = data.readInt32LE();
        mesh.numTriangles = data.readInt32LE();
        mesh.numGlCommands = data.readInt32LE();
        mesh.numFrames = data.readInt32LE();
        mesh.offsetSkins = data.readInt32LE();
        mesh.offsetTexCoords = data.readInt32LE();
        mesh.offsetTriangles = data.readInt32LE();
        mesh.offsetFrames = data.readInt32LE();
        mesh.offsetGlCommands = data.readInt32LE();
        mesh.offsetEnd = data.readInt32LE();
        return true;
    }

    /** A name padded with zeros, without the padding. */
    private static String readName(PersistenceElement data, int size)
        throws IOException
    {
        return data.readFixedSizeAsciiString(size).trim();
    }

    private static void readSkinNames(PersistenceElement data, Md2Mesh mesh)
        throws IOException
    {
        data.seek(mesh.offsetSkins);
        for ( int i = 0; i < mesh.numSkins; i++ ) {
            mesh.skinNames.add(readName(data, SKIN_NAME_SIZE));
        }
    }

    /** Pixel positions in the skin, as fractions of its size. */
    private static void readTexCoords(PersistenceElement data, Md2Mesh mesh)
        throws IOException
    {
        mesh.texCoords = new float[2 * mesh.numTexCoords];
        data.seek(mesh.offsetTexCoords);
        for ( int i = 0; i < mesh.numTexCoords; i++ ) {
            mesh.texCoords[2 * i] = data.readInt16LE() / (float)mesh.skinWidth;
            mesh.texCoords[2 * i + 1] =
                data.readInt16LE() / (float)mesh.skinHeight;
        }
    }

    /**
    Triangle i has its vertex indices in `triangles[2 * i]` and its texture
    coordinate indices in `triangles[2 * i + 1]`.
    */
    private static void readTriangles(PersistenceElement data, Md2Mesh mesh)
        throws IOException
    {
        mesh.triangles = new int[2 * mesh.numTriangles][3];
        data.seek(mesh.offsetTriangles);
        for ( int[] indices : mesh.triangles ) {
            for ( int j = 0; j < 3; j++ ) {
                indices[j] = data.readUInt16LE();
            }
        }
    }

    private static void readFrames(PersistenceElement data, Md2Mesh mesh)
        throws IOException
    {
        float[] scale = new float[3];
        float[] translate = new float[3];
        int k;

        data.seek(mesh.offsetFrames);
        for ( int i = 0; i < mesh.numFrames; i++ ) {
            float[] vertices = new float[3 * mesh.numVertices];
            short[] normalIndices = new short[mesh.numVertices];

            for ( k = 0; k < 3; k++ ) {
                scale[k] = data.readFloat32LE();
            }
            for ( k = 0; k < 3; k++ ) {
                translate[k] = data.readFloat32LE();
            }
            mesh.frameNames.add(readName(data, FRAME_NAME_SIZE));
            for ( int j = 0; j < mesh.numVertices; j++ ) {
                for ( k = 0; k < 3; k++ ) {
                    vertices[3 * j + k] =
                        data.readUInt8() * scale[k] +
                        translate[k];
                }
                normalIndices[j] = (short)data.readUInt8();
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
    private static void readGlCommands(PersistenceElement data, Md2Mesh mesh)
        throws IOException
    {
        data.seek(mesh.offsetGlCommands);
        for ( int count = data.readInt32LE(); count != 0; count = data.readInt32LE() ) {
            boolean strip = count > 0;
            int numVertices = Math.abs(count);
            float[] texCoords = new float[2 * numVertices];
            int[] vertIndices = new int[numVertices];

            for ( int i = 0; i < numVertices; i++ ) {
                texCoords[2 * i] = data.readFloat32LE();
                texCoords[2 * i + 1] = data.readFloat32LE();
                vertIndices[i] = data.readInt32LE();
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
