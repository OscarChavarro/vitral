package vsdk.toolkit.io.geometry;

import java.io.EOFException;
import java.io.File;
import java.io.IOException;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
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
normal in `QuantizedVertexNormals`, one byte each.</p>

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
    /// BORROW: `outMd2MeshRef`: valid during the call.
    public final boolean read(String inFileName, String inTexture,
        Md2Mesh outMd2MeshRef) throws IOException
    {
        /// OWN: `source`: used only in this method; released at its end.
        try ( PersistenceElement source =
            new FilePersistenceElement(new File(inFileName)) ) {
            return read(source, loadImagefile(inTexture), outMd2MeshRef);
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
    /// BORROW: `sourceRef`, `outMd2MeshRef`: valid during the call.
    /// OWN: `skin`: kept as first skin of the mesh, which holds it, only when the result is true;
    /// else it stays with the caller.
    public final boolean read(PersistenceElement sourceRef, Image skin,
        Md2Mesh outMd2MeshRef) throws IOException
    {
        sourceRef.seek(0);
        if ( !readHeader(sourceRef, outMd2MeshRef) ) {
            return false;
        }
        readSkinNames(sourceRef, outMd2MeshRef);
        readTexCoords(sourceRef, outMd2MeshRef);
        readTriangles(sourceRef, outMd2MeshRef);
        readFrames(sourceRef, outMd2MeshRef);
        readGlCommands(sourceRef, outMd2MeshRef);
        outMd2MeshRef.setSkins(new Image[Math.max(outMd2MeshRef.getNumSkins(), 1)]);
        outMd2MeshRef.getSkins()[0] = skin;
        return true;
    }

    /**
    Reads the model as `read(String, String, Md2Mesh)` does, and corrects
    the gamma of its skin.
    */
    /// BORROW: `outMd2MeshRef`: valid during the call.
    public final boolean read(String inFileName, String inTexture,
        Md2Mesh outMd2MeshRef, double gammaCorrection) throws IOException
    {
        if ( !read(inFileName, inTexture, outMd2MeshRef) ) {
            return false;
        }
        if ( outMd2MeshRef.getSkins()[0] instanceof RGBImageUncompressed ) {
            ImageProcessing.gammaCorrection(
                (RGBImageUncompressed)outMd2MeshRef.getSkins()[0], gammaCorrection);
        }
        return true;
    }

    /** False when the data are not an MD2 file of version 8. */
    /// BORROW: `dataRef`, `meshRef`: valid during the call.
    private static boolean readHeader(PersistenceElement dataRef, Md2Mesh meshRef)
        throws IOException
    {
        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(Md2Mesh.class,
            "header") ) {
            return readHeaderFields(dataRef, meshRef);
        }
    }

    /// BORROW: `dataRef`, `meshRef`: valid during the call.
    private static boolean readHeaderFields(PersistenceElement dataRef,
        Md2Mesh meshRef) throws IOException
    {
        meshRef.setIdent(dataRef.readInt32LE());
        meshRef.setVersion(dataRef.readInt32LE());
        if ( meshRef.getIdent() != MD2_IDENT || meshRef.getVersion() != MD2_VERSION ) {
            return false;
        }
        meshRef.setSkinWidth(dataRef.readInt32LE());
        meshRef.setSkinHeight(dataRef.readInt32LE());
        meshRef.setFrameSize(dataRef.readInt32LE());
        meshRef.setNumSkins(dataRef.readInt32LE());
        meshRef.setNumVertices(dataRef.readInt32LE());
        meshRef.setNumTexCoords(dataRef.readInt32LE());
        meshRef.setNumTriangles(dataRef.readInt32LE());
        meshRef.setNumGlCommands(dataRef.readInt32LE());
        meshRef.setNumFrames(dataRef.readInt32LE());
        meshRef.setOffsetSkins(dataRef.readInt32LE());
        meshRef.setOffsetTexCoords(dataRef.readInt32LE());
        meshRef.setOffsetTriangles(dataRef.readInt32LE());
        meshRef.setOffsetFrames(dataRef.readInt32LE());
        meshRef.setOffsetGlCommands(dataRef.readInt32LE());
        meshRef.setOffsetEnd(dataRef.readInt32LE());
        return true;
    }

    /** A name padded with zeros, without the padding. */
    /// BORROW: `dataRef`: valid during the call.
    private static String readName(PersistenceElement dataRef, int size,
        String label) throws IOException
    {
        /// BORROW: `lRef`: label of the persistence element; valid until `endLabel`, which releases
        /// it.
        try ( PersistenceLabel lRef = dataRef.startLabel(String.class, label) ) {
            return dataRef.readFixedSizeAsciiString(size).trim();
        }
    }

    /// BORROW: `dataRef`, `meshRef`: valid during the call.
    private static void readSkinNames(PersistenceElement dataRef, Md2Mesh meshRef)
        throws IOException
    {
        dataRef.seek(meshRef.getOffsetSkins());
        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(String[].class,
            "skinNames") ) {
            for ( int i = 0; i < meshRef.getNumSkins(); i++ ) {
                meshRef.getSkinNames().add(readName(dataRef, SKIN_NAME_SIZE,
                    "skinName"));
            }
        }
    }

    /** Pixel positions in the skin, as fractions of its size. */
    /// BORROW: `dataRef`, `meshRef`: valid during the call.
    private static void readTexCoords(PersistenceElement dataRef, Md2Mesh meshRef)
        throws IOException
    {
        meshRef.setTexCoords(new float[2 * meshRef.getNumTexCoords()]);
        dataRef.seek(meshRef.getOffsetTexCoords());
        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(Vector2Dd[].class,
            "texCoords") ) {
            for ( int i = 0; i < meshRef.getNumTexCoords(); i++ ) {
                /// BORROW: `lRef`: label of the persistence element; valid until `endLabel`, which
                /// releases it.
                try ( PersistenceLabel lRef = dataRef.startLabel(Vector2Dd.class,
                    "texCoord") ) {
                    meshRef.getTexCoords()[2 * i] =
                        dataRef.readInt16LE() / (float)meshRef.getSkinWidth();
                    meshRef.getTexCoords()[2 * i + 1] =
                        dataRef.readInt16LE() / (float)meshRef.getSkinHeight();
                }
            }
        }
    }

    /**
    Triangle i has its vertex indices in `triangles[2 * i]` and its texture
    coordinate indices in `triangles[2 * i + 1]`.
    */
    /// BORROW: `dataRef`, `meshRef`: valid during the call.
    private static void readTriangles(PersistenceElement dataRef, Md2Mesh meshRef)
        throws IOException
    {
        meshRef.setTriangles(new int[2 * meshRef.getNumTriangles()][3]);
        dataRef.seek(meshRef.getOffsetTriangles());
        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(int[][].class,
            "triangles") ) {
            for ( int i = 0; i < meshRef.getNumTriangles(); i++ ) {
                /// BORROW: `lRef`: label of the persistence element; valid until `endLabel`, which
                /// releases it.
                try ( PersistenceLabel lRef = dataRef.startLabel(int[][].class,
                    "triangle") ) {
                    readIndices(dataRef, meshRef.getTriangles()[2 * i],
                        "vertexIndices");
                    readIndices(dataRef, meshRef.getTriangles()[2 * i + 1],
                        "texCoordIndices");
                }
            }
        }
    }

    /// BORROW: `dataRef`: valid during the call.
    private static void readIndices(PersistenceElement dataRef, int[] indices,
        String label) throws IOException
    {
        /// BORROW: `lRef`: label of the persistence element; valid until `endLabel`, which releases
        /// it.
        try ( PersistenceLabel lRef = dataRef.startLabel(int[].class, label) ) {
            for ( int j = 0; j < 3; j++ ) {
                indices[j] = dataRef.readUInt16LE();
            }
        }
    }

    /// BORROW: `dataRef`, `meshRef`: valid during the call.
    private static void readFrames(PersistenceElement dataRef, Md2Mesh meshRef)
        throws IOException
    {
        float[] scale = new float[3];
        float[] translate = new float[3];

        dataRef.seek(meshRef.getOffsetFrames());
        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(FRAME_TYPE + "[]",
            "frames") ) {
            for ( int i = 0; i < meshRef.getNumFrames(); i++ ) {
                /// BORROW: `lRef`: label of the persistence element; valid until `endLabel`, which
                /// releases it.
                try ( PersistenceLabel lRef = dataRef.startLabel(FRAME_TYPE,
                    "frame") ) {
                    readFrame(dataRef, meshRef, scale, translate);
                }
            }
        }
    }

    /// BORROW: `dataRef`, `vectorRef`: valid during the call.
    private static void readVector(PersistenceElement dataRef, float[] vectorRef,
        String label) throws IOException
    {
        /// BORROW: `lRef`: label of the persistence element; valid until `endLabel`, which releases
        /// it.
        try ( PersistenceLabel lRef = dataRef.startLabel(Vector3Dd.class, label) ) {
            for ( int k = 0; k < 3; k++ ) {
                vectorRef[k] = dataRef.readFloat32LE();
            }
        }
    }

    /// BORROW: `dataRef`, `meshRef`, `scaleRef`, `translateRef`: valid during the call.
    private static void readFrame(PersistenceElement dataRef, Md2Mesh meshRef,
        float[] scaleRef, float[] translateRef) throws IOException
    {
        float[] vertices = new float[3 * meshRef.getNumVertices()];
        short[] normalIndices = new short[meshRef.getNumVertices()];

        readVector(dataRef, scaleRef, "scale");
        readVector(dataRef, translateRef, "translate");
        meshRef.getFrameNames().add(readName(dataRef, FRAME_NAME_SIZE, "name"));
        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(Vector3Dd[].class,
            "vertices") ) {
            for ( int j = 0; j < meshRef.getNumVertices(); j++ ) {
                /// BORROW: `lRef`: label of the persistence element; valid until `endLabel`, which
                /// releases it.
                try ( PersistenceLabel lRef = dataRef.startLabel(Vector3Dd.class,
                    "vertex") ) {
                    for ( int k = 0; k < 3; k++ ) {
                        vertices[3 * j + k] =
                            dataRef.readUInt8() * scaleRef[k] + translateRef[k];
                    }
                    normalIndices[j] = (short)dataRef.readUInt8();
                }
            }
        }
        meshRef.getFrameVertices().add(vertices);
        meshRef.getFrameNormalIndices().add(normalIndices);
    }

    /**
    Each command is a count of vertices, positive for a triangle strip and
    negative for a fan, followed by the texture coordinates and the index of
    each vertex. A count of zero ends the list.
    */
    /// BORROW: `dataRef`, `meshRef`: valid during the call.
    private static void readGlCommands(PersistenceElement dataRef, Md2Mesh meshRef)
        throws IOException
    {
        dataRef.seek(meshRef.getOffsetGlCommands());
        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(GL_COMMAND_TYPE + "[]",
            "glCommands") ) {
            while ( readGlCommand(dataRef, meshRef) ) {
                // Each call reads one command
            }
        }
    }

    /**
    The count of vertices is read inside the label of its command, so its
    sign tells whether the command is a strip or a fan.
    @return false for the count of zero that ends the list
    */
    /// BORROW: `dataRef`, `meshRef`: valid during the call.
    private static boolean readGlCommand(PersistenceElement dataRef,
        Md2Mesh meshRef) throws IOException
    {
        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(GL_COMMAND_TYPE,
            "glCommand") ) {
            int count = dataRef.readInt32LE();
            if ( count == 0 ) {
                return false;
            }
            boolean strip = count > 0;
            int numVertices = Math.abs(count);
            float[] texCoords = new float[2 * numVertices];
            int[] vertIndices = new int[numVertices];

            for ( int i = 0; i < numVertices; i++ ) {
                texCoords[2 * i] = dataRef.readFloat32LE();
                texCoords[2 * i + 1] = dataRef.readFloat32LE();
                vertIndices[i] = dataRef.readInt32LE();
            }
            (strip ? meshRef.getGlCmdTexCoordsStrip() : meshRef.getGlCmdTexCoordsFan())
                .add(texCoords);
            (strip ? meshRef.getGlCmdVertIndexStrip() : meshRef.getGlCmdVertIndexFan())
                .add(vertIndices);
            meshRef.getGlCmdIsStrip().add(strip);
            return true;
        }
    }

    /** The image of the file, a test pattern when it cannot be read. */
    /// OWN (return): new image, or null for an empty name; the caller holds it.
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
            /// OWN: returned to the caller.
            RGBImageUncompressed pattern = new RGBImageUncompressed();
            pattern.init(64, 64);
            pattern.createTestPattern();
            return pattern;
        }
    }
}
