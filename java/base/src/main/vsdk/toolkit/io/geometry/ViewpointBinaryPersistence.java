package vsdk.toolkit.io.geometry;

import java.io.BufferedInputStream;
import java.io.DataInputStream;
import java.io.IOException;
import java.io.InputStream;

import vsdk.toolkit.environment.geometry.surface.QuadMesh;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;

/**
Reader of the binary polygon models of Viewpoint, which come in two
streams: the geometry and the colors.

<p>The geometry starts with five big endian 32-bit integers: the version 0,
the primitive type 7 (quadrilaterals), the number of quads, the number of
indexes (not used) and the number of vertices. Then come the position and
the normal of each vertex (three floats each) and the four vertex numbers of
each quad, from 1. The colors are four floats for each vertex: red, green,
blue and one that is not used.</p>
*/
public class ViewpointBinaryPersistence extends FilePersistenceElement
{
    private static final int VERSION = 0;
    private static final int QUADS = 0x07;

    /**
    Adds to the scene a body with the quad mesh of the two streams, which
    are left open.
    @throws IOException when the geometry is not a quad mesh of version 0,
    or a stream ends before its data
    */
    /// BORROW: `inoutSceneRef`: valid during the call.
    public static void
    importViewpointPolygonBinary(InputStream inGeometryFd,
        InputStream inColorFd, SimpleScene inoutSceneRef)
        throws Exception
    {
        DataInputStream geometry =
            new DataInputStream(new BufferedInputStream(inGeometryFd));
        DataInputStream colors =
            new DataInputStream(new BufferedInputStream(inColorFd));

        int version = geometry.readInt();
        if ( version != VERSION ) {
            throw new IOException("Viewpoint geometry of version " + version +
                " is not supported");
        }
        int primitiveType = geometry.readInt();
        if ( primitiveType != QUADS ) {
            throw new IOException("Viewpoint primitive type " +
                primitiveType + " is not supported");
        }
        int numQuads = geometry.readInt();
        geometry.readInt();
        int numVertices = geometry.readInt();

        /// OWN: handed to the new body.
        QuadMesh mesh = new QuadMesh();
        mesh.initVertexPositionsArray(numVertices);
        mesh.initVertexNormalsArray();
        mesh.initVertexColorsArray();
        mesh.initQuadArrays(numQuads);
        readFloats(geometry, mesh.getVertexPositions(), 3);
        readFloats(geometry, mesh.getVertexNormals(), 3);
        int[] quads = mesh.getQuadIndices();
        for ( int i = 0; i < quads.length; i++ ) {
            quads[i] = geometry.readInt() - 1;
        }
        readFloats(colors, mesh.getVertexColors(), 4);

        inoutSceneRef.getSimpleBodies().add(
            _ImportedBody.create(mesh, _ImportedBody.defaultMaterial(true)));
    }

    /**
    Fills the values with groups of three floats, each followed by the
    floats of the stride that are left.
    */
    private static void readFloats(DataInputStream in, double[] values,
        int stride) throws IOException
    {
        for ( int i = 0; i < values.length; i += 3 ) {
            values[i] = in.readFloat();
            values[i + 1] = in.readFloat();
            values[i + 2] = in.readFloat();
            in.skipNBytes(4L * (stride - 3));
        }
    }
}
