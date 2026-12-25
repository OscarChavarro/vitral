package vsdk.toolkit.io.geometry.obj;

// Java basic classes
import java.io.OutputStream;

// VSDK Classes
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;

/**
Writer of the triangle meshes of a scene as a Wavefront OBJ file: an object
(`o NewObject`) for each body whose geometry is a TriangleMesh or a
FunctionalExplicitSurface (its internal mesh), in the coordinates of the
geometry (the placement of the bodies is not written). Other geometries are
skipped.

<p>OBJ files are Y up, so the positions and the normals are rotated -90
degrees about X, the inverse of what ReaderObj does: (x, y, z) is written as
(x, z, -y), exactly. The file has a single
list of vertices, so the vertex numbers of the faces of an object continue
from the vertices of the objects before it. A corner of a face refers to the
texture coordinates and the normal of the same number as its vertex, when
the mesh has them.</p>
*/
public class WriterObj extends FilePersistenceElement
{
    /// BORROW: `inSceneRef`: valid during the call.
    public static void
    exportEnvironment(OutputStream inOutputStream, SimpleScene inSceneRef)
        throws Exception
    {
        writeAsciiLine(inOutputStream, "# OBJ File generated with VitralSDK.");
        writeAsciiLine(inOutputStream,
            "# http://sophia.javeriana.edu.co/~ochavarr");

        long verticesBefore = 0;
        /// BORROW: element of the list of `inScene.getSimpleBodies`; valid in this loop.
        for ( SimpleBody bodyRef : inSceneRef.getSimpleBodies() ) {
            /// BORROW: result of `WriterObj.meshOf`; valid in this method.
            TriangleMesh meshRef = meshOf(bodyRef.getGeometry());
            if ( meshRef != null ) {
                exportMesh(inOutputStream, meshRef, verticesBefore);
                verticesBefore += meshRef.getNumVertices();
            }
        }
    }

    /** The triangle mesh that a geometry is or has, or null. */
    /// BORROW: `geometryRef`: valid during the call.
    /// BORROW (return): result of `FunctionalExplicitSurface.getInternalTriangleMesh`, or
    /// `geometryRef` with its type.
    private static TriangleMesh meshOf(Geometry geometryRef)
    {
        /// BORROW: `surfaceRef`: `geometryRef` with its type; valid in this method.
        if ( geometryRef instanceof FunctionalExplicitSurface surfaceRef ) {
            return surfaceRef.getInternalTriangleMesh();
        }
        /// BORROW: `meshRef`: `geometryRef` with its type; valid in this method.
        if ( geometryRef instanceof TriangleMesh meshRef ) {
            return meshRef;
        }
        return null;
    }

    /**
    Writes the vertices of the mesh and its object, whose vertex numbers
    start after `verticesBefore`.
    */
    /// BORROW: `meshRef`: valid during the call.
    private static void
    exportMesh(OutputStream out, TriangleMesh meshRef, long verticesBefore)
        throws Exception
    {
        int numVertices = meshRef.getNumVertices();
        int numTriangles = meshRef.getNumTriangles();
        double[] positions = meshRef.getVertexPositions();
        double[] normals = meshRef.getVertexNormals();
        double[] uvs = meshRef.getVertexUvs();
        int[] triangles = meshRef.getTriangleIndexes();
        int i;

        writeAsciiLine(out, "# " + numVertices + " vertex positions");
        for ( i = 0; i < numVertices; i++ ) {
            writeAsciiLine(out, "v " + yUp(positions, i));
        }

        writeAsciiLine(out, "# " + numVertices + " vertex texture coordinates");
        for ( i = 0; i < numVertices && uvs != null; i++ ) {
            writeAsciiLine(out, "vt " + uvs[2*i] + " " + uvs[2*i+1]);
        }

        writeAsciiLine(out, "# " + numVertices + " vertex normals");
        for ( i = 0; i < numVertices && normals != null; i++ ) {
            writeAsciiLine(out, "vn " + yUp(normals, i));
        }

        writeAsciiLine(out, "# " + numTriangles + " triangles");
        writeAsciiLine(out, "o NewObject");
        for ( i = 0; i < numTriangles; i++ ) {
            writeAsciiLine(out, "f " +
                corner(triangles[3*i] + verticesBefore + 1, uvs, normals) +
                " " +
                corner(triangles[3*i+1] + verticesBefore + 1, uvs, normals) +
                " " +
                corner(triangles[3*i+2] + verticesBefore + 1, uvs, normals));
        }
    }

    /**
    The coordinates of the i-th vector of the array, rotated to Y up (0 - y
    writes a 0 as 0.0, not -0.0).
    */
    private static String yUp(double[] vectors, int i)
    {
        return vectors[3*i] + " " + vectors[3*i+2] + " " + (0.0 - vectors[3*i+1]);
    }

    /**
    A corner of a face: the number of its vertex, followed by the same number
    for its texture coordinates (`n/n`), its normal (`n//n`) or both
    (`n/n/n`), as the mesh has them.
    */
    private static String corner(long number, double[] uvs, double[] normals)
    {
        String n = Long.toString(number);
        if ( normals != null ) {
            return n + "/" + (uvs != null ? n : "") + "/" + n;
        }
        return uvs != null ? n + "/" + n : n;
    }
}
