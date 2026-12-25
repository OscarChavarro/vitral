package vsdk.toolkit.io.geometry;

import java.io.EOFException;
import java.io.File;
import java.io.IOException;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBImageUncompressed;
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
local file, a memory buffer or any other source of bytes. The reader labels
each part of the file (`header`, `texCoords`, `triangles`, `frames`,
`glCommands`...) and each element of those parts, for elements that report
them, such as `MonitoredPersistenceElement`.</p>
*/
public class Md2Persistence
{
    /** "IDP2" as a little endian integer. */
    private static final int MD2_IDENT = 844121161;
    private static final int MD2_VERSION = 8;
    private static final int SKIN_NAME_SIZE = 64;
    private static final int FRAME_NAME_SIZE = 16;
    /** The label type of the frames and commands, which have no class. */
    private static final String FRAME_TYPE = "Md2Frame";
    private static final String GL_COMMAND_TYPE = "Md2GlCommand";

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
        outMd2Mesh.setSkins(new Image[Math.max(outMd2Mesh.getNumSkins(), 1)]);
        outMd2Mesh.getSkins()[0] = skin;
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
        if ( outMd2Mesh.getSkins()[0] instanceof RGBImageUncompressed ) {
            ImageProcessing.gammaCorrection(
                (RGBImageUncompressed)outMd2Mesh.getSkins()[0], gammaCorrection);
        }
        return true;
    }

    /** False when the data are not an MD2 file of version 8. */
    private static boolean readHeader(PersistenceElement data, Md2Mesh mesh)
        throws IOException
    {
        try ( PersistenceLabel label = data.startLabel(Md2Mesh.class,
            "header") ) {
            return readHeaderFields(data, mesh);
        }
    }

    private static boolean readHeaderFields(PersistenceElement data,
        Md2Mesh mesh) throws IOException
    {
        mesh.setIdent(data.readInt32LE());
        mesh.setVersion(data.readInt32LE());
        if ( mesh.getIdent() != MD2_IDENT || mesh.getVersion() != MD2_VERSION ) {
            return false;
        }
        mesh.setSkinWidth(data.readInt32LE());
        mesh.setSkinHeight(data.readInt32LE());
        mesh.setFrameSize(data.readInt32LE());
        mesh.setNumSkins(data.readInt32LE());
        mesh.setNumVertices(data.readInt32LE());
        mesh.setNumTexCoords(data.readInt32LE());
        mesh.setNumTriangles(data.readInt32LE());
        mesh.setNumGlCommands(data.readInt32LE());
        mesh.setNumFrames(data.readInt32LE());
        mesh.setOffsetSkins(data.readInt32LE());
        mesh.setOffsetTexCoords(data.readInt32LE());
        mesh.setOffsetTriangles(data.readInt32LE());
        mesh.setOffsetFrames(data.readInt32LE());
        mesh.setOffsetGlCommands(data.readInt32LE());
        mesh.setOffsetEnd(data.readInt32LE());
        return true;
    }

    /** A name padded with zeros, without the padding. */
    private static String readName(PersistenceElement data, int size,
        String label) throws IOException
    {
        try ( PersistenceLabel l = data.startLabel(String.class, label) ) {
            return data.readFixedSizeAsciiString(size).trim();
        }
    }

    private static void readSkinNames(PersistenceElement data, Md2Mesh mesh)
        throws IOException
    {
        data.seek(mesh.getOffsetSkins());
        try ( PersistenceLabel label = data.startLabel(String[].class,
            "skinNames") ) {
            for ( int i = 0; i < mesh.getNumSkins(); i++ ) {
                mesh.getSkinNames().add(readName(data, SKIN_NAME_SIZE,
                    "skinName"));
            }
        }
    }

    /** Pixel positions in the skin, as fractions of its size. */
    private static void readTexCoords(PersistenceElement data, Md2Mesh mesh)
        throws IOException
    {
        mesh.setTexCoords(new float[2 * mesh.getNumTexCoords()]);
        data.seek(mesh.getOffsetTexCoords());
        try ( PersistenceLabel label = data.startLabel(Vector2Dd[].class,
            "texCoords") ) {
            for ( int i = 0; i < mesh.getNumTexCoords(); i++ ) {
                try ( PersistenceLabel l = data.startLabel(Vector2Dd.class,
                    "texCoord") ) {
                    mesh.getTexCoords()[2 * i] =
                        data.readInt16LE() / (float)mesh.getSkinWidth();
                    mesh.getTexCoords()[2 * i + 1] =
                        data.readInt16LE() / (float)mesh.getSkinHeight();
                }
            }
        }
    }

    /**
    Triangle i has its vertex indices in `triangles[2 * i]` and its texture
    coordinate indices in `triangles[2 * i + 1]`.
    */
    private static void readTriangles(PersistenceElement data, Md2Mesh mesh)
        throws IOException
    {
        mesh.setTriangles(new int[2 * mesh.getNumTriangles()][3]);
        data.seek(mesh.getOffsetTriangles());
        try ( PersistenceLabel label = data.startLabel(int[][].class,
            "triangles") ) {
            for ( int i = 0; i < mesh.getNumTriangles(); i++ ) {
                try ( PersistenceLabel l = data.startLabel(int[][].class,
                    "triangle") ) {
                    readIndices(data, mesh.getTriangles()[2 * i],
                        "vertexIndices");
                    readIndices(data, mesh.getTriangles()[2 * i + 1],
                        "texCoordIndices");
                }
            }
        }
    }

    private static void readIndices(PersistenceElement data, int[] indices,
        String label) throws IOException
    {
        try ( PersistenceLabel l = data.startLabel(int[].class, label) ) {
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

        data.seek(mesh.getOffsetFrames());
        try ( PersistenceLabel label = data.startLabel(FRAME_TYPE + "[]",
            "frames") ) {
            for ( int i = 0; i < mesh.getNumFrames(); i++ ) {
                try ( PersistenceLabel l = data.startLabel(FRAME_TYPE,
                    "frame") ) {
                    readFrame(data, mesh, scale, translate);
                }
            }
        }
    }

    private static void readVector(PersistenceElement data, float[] vector,
        String label) throws IOException
    {
        try ( PersistenceLabel l = data.startLabel(Vector3Dd.class, label) ) {
            for ( int k = 0; k < 3; k++ ) {
                vector[k] = data.readFloat32LE();
            }
        }
    }

    private static void readFrame(PersistenceElement data, Md2Mesh mesh,
        float[] scale, float[] translate) throws IOException
    {
        float[] vertices = new float[3 * mesh.getNumVertices()];
        short[] normalIndices = new short[mesh.getNumVertices()];

        readVector(data, scale, "scale");
        readVector(data, translate, "translate");
        mesh.getFrameNames().add(readName(data, FRAME_NAME_SIZE, "name"));
        try ( PersistenceLabel label = data.startLabel(Vector3Dd[].class,
            "vertices") ) {
            for ( int j = 0; j < mesh.getNumVertices(); j++ ) {
                try ( PersistenceLabel l = data.startLabel(Vector3Dd.class,
                    "vertex") ) {
                    for ( int k = 0; k < 3; k++ ) {
                        vertices[3 * j + k] =
                            data.readUInt8() * scale[k] + translate[k];
                    }
                    normalIndices[j] = (short)data.readUInt8();
                }
            }
        }
        mesh.getFrameVertices().add(vertices);
        mesh.getFrameNormalIndices().add(normalIndices);
    }

    /**
    Each command is a count of vertices, positive for a triangle strip and
    negative for a fan, followed by the texture coordinates and the index of
    each vertex. A count of zero ends the list.
    */
    private static void readGlCommands(PersistenceElement data, Md2Mesh mesh)
        throws IOException
    {
        data.seek(mesh.getOffsetGlCommands());
        try ( PersistenceLabel label = data.startLabel(GL_COMMAND_TYPE + "[]",
            "glCommands") ) {
            while ( readGlCommand(data, mesh) ) {
                // Each call reads one command
            }
        }
    }

    /**
    The count of vertices is read inside the label of its command, so its
    sign tells whether the command is a strip or a fan.
    @return false for the count of zero that ends the list
    */
    private static boolean readGlCommand(PersistenceElement data,
        Md2Mesh mesh) throws IOException
    {
        try ( PersistenceLabel label = data.startLabel(GL_COMMAND_TYPE,
            "glCommand") ) {
            int count = data.readInt32LE();
            if ( count == 0 ) {
                return false;
            }
            boolean strip = count > 0;
            int numVertices = Math.abs(count);
            float[] texCoords = new float[2 * numVertices];
            int[] vertIndices = new int[numVertices];

            for ( int i = 0; i < numVertices; i++ ) {
                texCoords[2 * i] = data.readFloat32LE();
                texCoords[2 * i + 1] = data.readFloat32LE();
                vertIndices[i] = data.readInt32LE();
            }
            (strip ? mesh.getGlCmdTexCoordsStrip() : mesh.getGlCmdTexCoordsFan())
                .add(texCoords);
            (strip ? mesh.getGlCmdVertIndexStrip() : mesh.getGlCmdVertIndexFan())
                .add(vertIndices);
            mesh.getGlCmdIsStrip().add(strip);
            return true;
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
